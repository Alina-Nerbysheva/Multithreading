package main

import (
	"fmt"
	"runtime"
	"sync"
	"sync/atomic"
	"time"
)

type SyncMode string

const (
	ModeUnsafe    SyncMode = "unsafe"
	ModeSpinLock  SyncMode = "spinlock"
	ModeSpinWait  SyncMode = "spinwait"
	ModeMonitor   SyncMode = "monitor"
	ModeMutex     SyncMode = "mutex"
	ModeSemaphore SyncMode = "semaphore"
	ModeBarrier   SyncMode = "barrier"
)

type RaceResult struct {
	Mode     SyncMode
	Expected int
	Actual   int
	Elapsed  time.Duration
}

type spinLock struct {
	locked atomic.Bool
}

func (s *spinLock) Lock() {
	for !s.locked.CompareAndSwap(false, true) {
		runtime.Gosched()
	}
}

func (s *spinLock) Unlock() {
	s.locked.Store(false)
}

func runRace(workers, steps int, mode SyncMode, draw bool) RaceResult {
	start := time.Now()
	expected := workers * steps
	counter := 0
	positions := make([]int, workers)

	var mu sync.Mutex
	cond := sync.NewCond(&mu)
	var spin spinLock
	sem := make(chan struct{}, 1)

	var wg sync.WaitGroup
	wg.Add(workers)

	for id := 0; id < workers; id++ {
		go func(workerID int) {
			defer wg.Done()
			for step := 1; step <= steps; step++ {
				switch mode {
				case ModeUnsafe:
					cur := counter
					runtime.Gosched()
					counter = cur + 1
					positions[workerID] = step

				case ModeSpinLock:
					spin.Lock()
					counter++
					positions[workerID] = step
					spin.Unlock()

				case ModeSpinWait:
					spins := 0
					for !spin.locked.CompareAndSwap(false, true) {
						spins++
						if spins%8 == 0 {
							time.Sleep(time.Microsecond)
						} else {
							runtime.Gosched()
						}
					}
					counter++
					positions[workerID] = step
					spin.Unlock()

				case ModeMonitor:
					mu.Lock()
					counter++
					positions[workerID] = step
					cond.Broadcast()
					mu.Unlock()

				case ModeMutex:
					mu.Lock()
					counter++
					positions[workerID] = step
					mu.Unlock()

				case ModeSemaphore:
					sem <- struct{}{}
					counter++
					positions[workerID] = step
					<-sem

				case ModeBarrier:
					mu.Lock()
					counter++
					positions[workerID] = step
					mu.Unlock()
				}

				if draw && (step == steps || step%max(1, steps/5) == 0) {
					renderTrack(workerID, step, steps, mode)
				}
			}
		}(id)
	}

	wg.Wait()

	return RaceResult{
		Mode:     mode,
		Expected: expected,
		Actual:   counter,
		Elapsed:  time.Since(start),
	}
}

func renderTrack(id, pos, total int, mode SyncMode) {
	width := 20
	filled := (pos * width) / max(1, total)
	bar := make([]byte, width)
	for i := range bar {
		if i < filled {
			bar[i] = '#'
		} else {
			bar[i] = '-'
		}
	}
	fmt.Printf("[%s] P%d |%s| %d/%d\n", mode, id+1, string(bar), pos, total)
}

func runTask1() {
	fmt.Println("\n	Гонка")
	fmt.Println()
	modes := []SyncMode{
		ModeUnsafe,
		ModeSpinLock,
		ModeSpinWait,
		ModeMonitor,
		ModeMutex,
		ModeSemaphore,
		ModeBarrier,
	}
	for _, m := range modes {
		res := runRace(4, 2500, m, false)
		fmt.Printf("Режим %-10s | %d/%d | %v\n", res.Mode, res.Actual, res.Expected, res.Elapsed)

	}
	fmt.Println()
}
