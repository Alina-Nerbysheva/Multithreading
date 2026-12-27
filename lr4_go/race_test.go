package main

import "testing"

func BenchmarkRaceMutex(b *testing.B) {
	for i := 0; i < b.N; i++ {
		runRace(4, 1000, ModeMutex, false)
	}
}

func BenchmarkRaceSpinLock(b *testing.B) {
	for i := 0; i < b.N; i++ {
		runRace(4, 1000, ModeSpinLock, false)
	}
}

func BenchmarkRaceUnsafe(b *testing.B) {
	for i := 0; i < b.N; i++ {
		runRace(4, 1000, ModeUnsafe, false)
	}
}
