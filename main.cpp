#include "input.h"

#include <iostream>

using namespace std;

void runTask1();
void runTask2();
void runTask3();

int main() {
    while (true) {
        cout << "\n1 - Задание 1\n" << "2 - Задание 2\n" << "3 - Задание 3\n" << "0 - Выход\n";

        int choice = 0;
        if (!readInt("Выбор: ", 0, 3, choice)) break;
        switch (choice) {
            case 1:
                runTask1();
                break;
            case 2:
                runTask2();
                break;
            case 3:
                runTask3();
                break;
            case 0: return 0;
            default: break;
        }
    }
    return 0;
}