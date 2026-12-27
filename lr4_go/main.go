package main

import "fmt"

func main() {
	for {
		fmt.Println("1. Задание 1")
		fmt.Println("2. Задание 2")
		fmt.Println("3. Задание 3")
		fmt.Println("0. Выход")

		choice, ok := readInt("Выбор: ", 0, 3, 0)
		if !ok || choice == 0 {
			return
		}

		switch choice {
		case 1:
			runTask1()
		case 2:
			runTask2()
		case 3:
			runTask3()
		}
	}
}
