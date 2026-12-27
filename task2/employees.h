#pragma once

#include <cstddef>
#include <string>
#include <vector>

using namespace std;

enum class Grade {
    Junior,
    Middle,
    Senior
};

struct BirthDate {
    int year = 1990;
    int month = 1;
    int day = 1;
};

struct Employee {
    string fullName;
    char gender = 'M';
    BirthDate birthDate;
    Grade grade = Grade::Junior;
};

struct GradeStats {
    size_t count = 0;
    double ageSum = 0.0;
    double averageAge = 0.0;
};

struct EmployeesReport {
    GradeStats junior;
    GradeStats middle;
    GradeStats senior;
    double elapsedMs = 0.0;
};

string gradeToString(Grade grade);
vector<Employee> generateEmployees(size_t count, unsigned int seed);
double calculateAgeYears(const BirthDate& birthDate, const BirthDate& referenceDate);
EmployeesReport computeAgesSingleThread(const vector<Employee>& employees, const BirthDate& referenceDate);
EmployeesReport computeAgesMultiThread(const vector<Employee>& employees, const BirthDate& referenceDate, int threadCount);