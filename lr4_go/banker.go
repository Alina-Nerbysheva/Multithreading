package main

import (
	"fmt"
	"sync"
	"time"
)

type BankerState struct {
	ProcessCount  int
	ResourceCount int
	Available     []int
	MaxDemand     [][]int
	Allocation    [][]int
	mu            sync.Mutex
}

type SafetyResult struct {
	IsSafe              bool
	SafeSequence        []int
	UnfinishedProcesses []int
	Elapsed             time.Duration
}

type RequestResult struct {
	Granted      bool
	SafeSequence []int
	Elapsed      time.Duration
}

func buildArticleSampleState() *BankerState {
	return &BankerState{
		ProcessCount:  5,
		ResourceCount: 3,
		Available:     []int{3, 3, 2},
		MaxDemand: [][]int{
			{7, 5, 3},
			{3, 2, 2},
			{9, 0, 2},
			{2, 2, 2},
			{4, 3, 3},
		},
		Allocation: [][]int{
			{0, 1, 0},
			{2, 0, 0},
			{3, 0, 2},
			{2, 1, 1},
			{0, 0, 2},
		},
	}
}

func (s *BankerState) cloneMatrices() (avail []int, alloc [][]int, need [][]int) {
	avail = append([]int(nil), s.Available...)
	alloc = make([][]int, s.ProcessCount)
	need = make([][]int, s.ProcessCount)
	for i := 0; i < s.ProcessCount; i++ {
		alloc[i] = append([]int(nil), s.Allocation[i]...)
		need[i] = make([]int, s.ResourceCount)
		for j := 0; j < s.ResourceCount; j++ {
			need[i][j] = s.MaxDemand[i][j] - s.Allocation[i][j]
		}
	}
	return avail, alloc, need
}

func (s *BankerState) checkSafeLocked() (bool, []int, []int) {
	work, _, need := s.cloneMatrices()
	finish := make([]bool, s.ProcessCount)
	seq := make([]int, 0, s.ProcessCount)

	for len(seq) < s.ProcessCount {
		progressed := false
		for p := 0; p < s.ProcessCount; p++ {
			if finish[p] {
				continue
			}
			fits := true
			for r := 0; r < s.ResourceCount; r++ {
				if need[p][r] > work[r] {
					fits = false
					break
				}
			}
			if fits {
				for r := 0; r < s.ResourceCount; r++ {
					work[r] += s.Allocation[p][r]
				}
				finish[p] = true
				seq = append(seq, p)
				progressed = true
			}
		}
		if !progressed {
			break
		}
	}

	if len(seq) == s.ProcessCount {
		return true, seq, nil
	}
	var unfinished []int
	for p := 0; p < s.ProcessCount; p++ {
		if !finish[p] {
			unfinished = append(unfinished, p)
		}
	}
	return false, nil, unfinished
}

func checkSafeState(s *BankerState) SafetyResult {
	start := time.Now()
	s.mu.Lock()
	defer s.mu.Unlock()

	ok, seq, unfinished := s.checkSafeLocked()
	return SafetyResult{
		IsSafe:              ok,
		SafeSequence:        seq,
		UnfinishedProcesses: unfinished,
		Elapsed:             time.Since(start),
	}
}

func requestResources(s *BankerState, processID int, req []int) RequestResult {
	start := time.Now()
	s.mu.Lock()
	defer s.mu.Unlock()

	if processID < 0 || processID >= s.ProcessCount || len(req) != s.ResourceCount {
		return RequestResult{Granted: false, Elapsed: time.Since(start)}
	}

	for r := 0; r < s.ResourceCount; r++ {
		need := s.MaxDemand[processID][r] - s.Allocation[processID][r]
		if req[r] < 0 || req[r] > need || req[r] > s.Available[r] {
			return RequestResult{Granted: false, Elapsed: time.Since(start)}
		}
	}

	backupAvail := append([]int(nil), s.Available...)
	backupAlloc := make([][]int, s.ProcessCount)
	for i := range s.Allocation {
		backupAlloc[i] = append([]int(nil), s.Allocation[i]...)
	}

	for r := 0; r < s.ResourceCount; r++ {
		s.Available[r] -= req[r]
		s.Allocation[processID][r] += req[r]
	}

	ok, seq, _ := s.checkSafeLocked()
	if !ok {
		s.Available = backupAvail
		s.Allocation = backupAlloc
		return RequestResult{Granted: false, Elapsed: time.Since(start)}
	}
	return RequestResult{Granted: true, SafeSequence: seq, Elapsed: time.Since(start)}
}

func printMatrices(s *BankerState) {
	s.mu.Lock()
	defer s.mu.Unlock()

	fmt.Println("Available:", s.Available)
	fmt.Println("Allocation:", s.Allocation)
	fmt.Println("MaxDemand:", s.MaxDemand)
}

func formatSeq(seq []int) string {
	out := ""
	for i, p := range seq {
		if i > 0 {
			out += " -> "
		}
		out += fmt.Sprintf("P%d", p+1)
	}
	return out
}

func runTask3() {
	fmt.Println("\n	Алгоритм банкира Дейкстры")
	fmt.Println()
	state := buildArticleSampleState()
	printMatrices(state)

	initial := checkSafeState(state)
	fmt.Printf("Проверка безопасности (%v): ", initial.Elapsed)
	if initial.IsSafe {
		fmt.Printf("БЕЗОПАСНО (%s)\n", formatSeq(initial.SafeSequence))
	} else {
		fmt.Printf("НЕ БЕЗОПАСНО, незавершённые: %v\n", initial.UnfinishedProcesses)
	}

	pNum, ok := readInt(fmt.Sprintf("Процесс (1..%d, по умолчанию 2): ", state.ProcessCount), 1, state.ProcessCount, 2)
	if !ok {
		return
	}
	req := make([]int, state.ResourceCount)
	for r := 0; r < state.ResourceCount; r++ {
		val, ok := readInt(fmt.Sprintf("Запрос R%d (0..10, по умолчанию 0): ", r+1), 0, 10, 0)
		if !ok {
			return
		}
		req[r] = val
	}

	res := requestResources(state, pNum-1, req)
	fmt.Printf("Запрос P%d: granted=%v (%v)\n", pNum, res.Granted, res.Elapsed)
	if res.Granted {
		fmt.Println("Новая последовательность:", formatSeq(res.SafeSequence))
	}

	var outMu sync.Mutex
	var wg sync.WaitGroup
	wg.Add(2)

	go func() {
		defer wg.Done()
		r := requestResources(state, 0, []int{0, 1, 0})
		outMu.Lock()
		fmt.Printf("[Горутина P1] {0,1,0} -> granted=%v (%v)\n", r.Granted, r.Elapsed)
		outMu.Unlock()
	}()

	go func() {
		defer wg.Done()
		r := requestResources(state, 3, []int{0, 0, 1})
		outMu.Lock()
		fmt.Printf("[Горутина P4] {0,0,1} -> granted=%v (%v)\n", r.Granted, r.Elapsed)
		outMu.Unlock()
	}()

	wg.Wait()
	fmt.Println()
}
