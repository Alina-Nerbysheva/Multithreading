#include "employees.h"
#include "stopwatch.h"

#include <algorithm>
#include <array>
#include <random>
#include <thread>

using namespace std;

static void addEmployeeToStats(Grade grade, double age, GradeStats& junior, GradeStats& middle, GradeStats& senior) {
    if (grade == Grade::Junior) {
        junior.count++;
        junior.ageSum += age;
    } else if (grade == Grade::Middle) {
        middle.count++;
        middle.ageSum += age;
    } else {
        senior.count++;
        senior.ageSum += age;
    }
}

static void finalizeAverages(EmployeesReport& report) {
    report.junior.averageAge = report.junior.count > 0 ? report.junior.ageSum / static_cast<double>(report.junior.count) : 0.0;
    report.middle.averageAge = report.middle.count > 0 ? report.middle.ageSum / static_cast<double>(report.middle.count) : 0.0;
    report.senior.averageAge = report.senior.count > 0 ? report.senior.ageSum / static_cast<double>(report.senior.count) : 0.0;
}

string gradeToString(Grade grade) {
    if (grade == Grade::Junior) return "junior";
    if (grade == Grade::Middle) return "middle";
    return "senior";
}

double calculateAgeYears(const BirthDate& birthDate, const BirthDate& referenceDate) {
    double age = static_cast<double>(referenceDate.year - birthDate.year);
    if (referenceDate.month < birthDate.month || (referenceDate.month == birthDate.month && referenceDate.day < birthDate.day)) {
        age -= 1.0;
    }
    int birthDays = birthDate.month * 30 + birthDate.day;
    int refDays = referenceDate.month * 30 + referenceDate.day;
    double fraction = static_cast<double>(refDays - birthDays) / 365.0;
    return max(0.0, age + fraction);
}

vector<Employee> generateEmployees(size_t count, unsigned int seed) {
    mt19937 generator(seed);
    uniform_int_distribution<int> nameIndexDist(0, 5);
    uniform_int_distribution<int> genderDist(0, 1);
    uniform_int_distribution<int> gradeDist(0, 2);
    uniform_int_distribution<int> monthDist(1, 12);
    uniform_int_distribution<int> dayDist(1, 28);

    array<string, 6> names = {"Ivanov Ivan", "Petrova Anna", "Sidorov Petr", "Smirnova Elena", "Kuznetsov Alex", "Volkova Olga"};

    vector<Employee> employees(count);
    for (size_t i = 0; i < count; i++) {
        Grade grade = static_cast<Grade>(gradeDist(generator));
        int minYear = 1980;
        int maxYear = 2004;
        if (grade == Grade::Junior) {
            minYear = 1998;
            maxYear = 2005;
        } else if (grade == Grade::Middle) {
            minYear = 1990;
            maxYear = 2000;
        } else {
            minYear = 1978;
            maxYear = 1994;
        }
        uniform_int_distribution<int> yearDist(minYear, maxYear);

        Employee emp;
        emp.fullName = names[static_cast<size_t>(nameIndexDist(generator))] + " #" + to_string(i + 1);
        emp.gender = genderDist(generator) == 0 ? 'M' : 'F';
        emp.birthDate.year = yearDist(generator);
        emp.birthDate.month = monthDist(generator);
        emp.birthDate.day = dayDist(generator);
        emp.grade = grade;
        employees[i] = emp;
    }
    return employees;
}

EmployeesReport computeAgesSingleThread(const vector<Employee>& employees, const BirthDate& referenceDate) {
    Stopwatch watch;
    watch.start();

    EmployeesReport report;
    for (const Employee& emp : employees) {
        double age = calculateAgeYears(emp.birthDate, referenceDate);
        addEmployeeToStats(emp.grade, age, report.junior, report.middle, report.senior);
    }
    finalizeAverages(report);

    watch.stop();
    report.elapsedMs = watch.elapsedMilliseconds();
    return report;
}

EmployeesReport computeAgesMultiThread(const vector<Employee>& employees, const BirthDate& referenceDate, int threadCount) {
    Stopwatch watch;
    watch.start();

    EmployeesReport report;
    if (employees.empty()) {
        watch.stop();
        report.elapsedMs = watch.elapsedMilliseconds();
        return report;
    }
    int workersCount = max(1, min(threadCount, static_cast<int>(employees.size())));
    vector<GradeStats> localJunior(static_cast<size_t>(workersCount));
    vector<GradeStats> localMiddle(static_cast<size_t>(workersCount));
    vector<GradeStats> localSenior(static_cast<size_t>(workersCount));

    size_t total = employees.size();
    size_t chunk = (total + static_cast<size_t>(workersCount) - 1) / static_cast<size_t>(workersCount);
    {
        vector<jthread> threads;
        threads.reserve(static_cast<size_t>(workersCount));

        for (int t = 0; t < workersCount; t++) {
            size_t begin = static_cast<size_t>(t) * chunk;
            size_t end = min(total, begin + chunk);
            if (begin >= end) continue;

            threads.emplace_back([&, t, begin, end] {
                GradeStats jStats;
                GradeStats mStats;
                GradeStats sStats;
                for (size_t i = begin; i < end; i++) {
                    double age = calculateAgeYears(employees[i].birthDate, referenceDate);
                    addEmployeeToStats(employees[i].grade, age, jStats, mStats, sStats);
                }
                localJunior[static_cast<size_t>(t)] = jStats;
                localMiddle[static_cast<size_t>(t)] = mStats;
                localSenior[static_cast<size_t>(t)] = sStats;
            });
        }
    }
    for (int t = 0; t < workersCount; t++) {
        size_t idx = static_cast<size_t>(t);
        report.junior.count += localJunior[idx].count;
        report.junior.ageSum += localJunior[idx].ageSum;

        report.middle.count += localMiddle[idx].count;
        report.middle.ageSum += localMiddle[idx].ageSum;

        report.senior.count += localSenior[idx].count;
        report.senior.ageSum += localSenior[idx].ageSum;
    }
    finalizeAverages(report);

    watch.stop();
    report.elapsedMs = watch.elapsedMilliseconds();
    return report;
}