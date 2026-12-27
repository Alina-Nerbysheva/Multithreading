package main

import (
	"bufio"
	"fmt"
	"os"
	"strconv"
	"strings"
)

var reader = bufio.NewReader(os.Stdin)

func readInt(prompt string, minVal, maxVal, defaultVal int) (int, bool) {
	for {
		fmt.Print(prompt)
		line, err := reader.ReadString('\n')
		if err != nil {
			return defaultVal, false
		}
		trimmed := strings.TrimSpace(line)
		if trimmed == "" {
			return defaultVal, true
		}
		v, err := strconv.Atoi(trimmed)
		if err != nil || v < minVal || v > maxVal {
			fmt.Printf("Введите целое число в диапазоне [%d..%d].\n", minVal, maxVal)
			continue
		}
		return v, true
	}
}
