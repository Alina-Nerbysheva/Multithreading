#pragma once

#include <cstddef>
#include <string>

using namespace std;

bool readInt(const string& prompt, int minVal, int maxVal, int& outValue);

size_t utf8Width(const string& text);
string alignLeft(const string& text, size_t width);
string alignRight(const string& text, size_t width);
string formatFixed(double value, int precision);
string formatValue(double value);