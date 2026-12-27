package main

import (
	"fmt"
	"sync"
	"time"
)

type Grade int

const (
	Junior Grade = iota
	Middle
	Senior
	gradeCount
)

func (g Grade) String() string {
	switch g {
	case Junior:
		return "Junior"
	case Middle:
		return "Middle"
	case Senior:
		return "Senior"
	default:
		return "Unknown"
	}
}

type Employee struct {
	Name  string
	Age   int
	Grade Grade
}

type gradeStats struct {
	sum   [gradeCount]int
	count [gradeCount]int
}

func computeAverageAges(employees []Employee, workers int) ([gradeCount]float64, time.Duration) {
	start := time.Now()
	if workers < 1 {
		workers = 1
	}

	var total gradeStats
	var mu sync.Mutex
	var wg sync.WaitGroup

	chunk := (len(employees) + workers - 1) / workers
	for w := 0; w < workers; w++ {
		from := w * chunk
		if from >= len(employees) {
			break
		}
		to := from + chunk
		if to > len(employees) {
			to = len(employees)
		}

		wg.Add(1)
		go func(slice []Employee) {
			defer wg.Done()
			var local gradeStats
			for _, emp := range slice {
				local.sum[emp.Grade] += emp.Age
				local.count[emp.Grade]++
			}
			mu.Lock()
			for g := Grade(0); g < gradeCount; g++ {
				total.sum[g] += local.sum[g]
				total.count[g] += local.count[g]
			}
			mu.Unlock()
		}(employees[from:to])
	}

	wg.Wait()

	var avg [gradeCount]float64
	for g := Grade(0); g < gradeCount; g++ {
		if total.count[g] > 0 {
			avg[g] = float64(total.sum[g]) / float64(total.count[g])
		}
	}
	return avg, time.Since(start)
}

func runTask2() {
	fmt.Println("\n	Средний возраст по грейдам")
	fmt.Println()

	staff := []Employee{
		{"Anna", 22, Junior},
		{"Boris", 25, Junior},
		{"Clara", 28, Middle},
		{"Dan", 31, Middle},
		{"Elena", 35, Senior},
		{"Fedor", 40, Senior},
	}
	avg, elapsed := computeAverageAges(staff, 3)
	for g := Grade(0); g < gradeCount; g++ {
		fmt.Printf("%-8s: %.2f\n", g.String(), avg[g])
	}
	fmt.Printf("Время выполнения: %v\n", elapsed)
	fmt.Println()
}
