#include "employees.h"
#include "input.h"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using namespace std;

static bool isSameStats(const GradeStats& first, const GradeStats& second) {
    return first.count == second.count && fabs(first.averageAge - second.averageAge) < 1e-6;
}

static void printGradeTable(const EmployeesReport& singleReport, const EmployeesReport& multiReport, int threadCount) {
    string multiAgeHeader = to_string(threadCount) + " пот. (лет)";

    cout << "\nРезультаты обработки (средний возраст по грейдам):\n\n";
    cout << alignLeft("Грейд", 10) << " | " << alignRight("1 поток (лет)", 14) << " | " << alignRight("Кол-во", 7) << " | "
         << alignRight(multiAgeHeader, 15) << " | " << alignRight("Кол-во", 7) << endl;
    cout << string(66, '-') << endl;

    vector<pair<string, pair<GradeStats, GradeStats>>> rows = {
        {"junior", {singleReport.junior, multiReport.junior}},
        {"middle", {singleReport.middle, multiReport.middle}},
        {"senior", {singleReport.senior, multiReport.senior}}
    };

    for (const auto& row : rows) {
        cout << alignLeft(row.first, 10) << " | " << alignRight(formatFixed(row.second.first.averageAge, 2), 14) << " | "
            << alignRight(to_string(row.second.first.count), 7) << " | " << alignRight(formatFixed(row.second.second.averageAge, 2), 15) << " | "
            << alignRight(to_string(row.second.second.count), 7) << endl;
    }
}

void runTask2() {
    cout << "\n   Средний возраст по грейдам\n";

    int employeeCount = 1000000;
    int threadCount = 8;

    if (!readInt("Размер массива сотрудников (1000..200000000): ", 1000, 200000000, employeeCount)) return;
    if (!readInt("Число потоков (1..32): ", 1, 32, threadCount)) return;

    BirthDate referenceDate;
    referenceDate.year = 2026;
    referenceDate.month = 12;
    referenceDate.day = 26;

    vector<Employee> employees = generateEmployees(static_cast<size_t>(employeeCount), 13u);

    EmployeesReport singleReport = computeAgesSingleThread(employees, referenceDate);
    EmployeesReport multiReport = computeAgesMultiThread(employees, referenceDate, threadCount);

    cout << "\nВремя обработки:\n";
    cout << "  - Без многопоточности (1 поток): " << formatFixed(singleReport.elapsedMs, 3) << " мс\n";
    cout << "  - С многопоточностью (" << threadCount << " потоков): " << formatFixed(multiReport.elapsedMs, 3) << " мс\n";

    if (multiReport.elapsedMs > 0.0) {
        double speedup = singleReport.elapsedMs / multiReport.elapsedMs;
        cout << "  - Ускорение: " << formatFixed(speedup, 2) << "x\n";
    }

    printGradeTable(singleReport, multiReport, threadCount);

    bool matches = isSameStats(singleReport.junior, multiReport.junior) && isSameStats(singleReport.middle, multiReport.middle) &&
                isSameStats(singleReport.senior, multiReport.senior);
    cout << "\nСверка 1 поток vs " << threadCount << " потоков: " << (matches ? "Ок (результаты совпадают)" : "Ошибка (результаты расходятся)") << endl;
}