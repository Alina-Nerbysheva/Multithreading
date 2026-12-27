#include "input.h"

#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

static string trimText(const string& text) {
    size_t first = 0;
    while (first < text.size() && isspace(static_cast<unsigned char>(text[first]))) {
        first++;
    }
    size_t last = text.size();
    while (last > first && isspace(static_cast<unsigned char>(text[last - 1]))) {
        last--;
    }
    return text.substr(first, last - first);
}

static bool parseStrictInt(const string& token, int& value) {
    if (token.empty()) return false;

    size_t index = 0;
    if (token[0] == '+' || token[0] == '-') index = 1;
    if (index == token.size()) return false;

    for (size_t i = index; i < token.size(); i++) {
        if (!isdigit(static_cast<unsigned char>(token[i]))) return false;
    }

    try {
        size_t processed = 0;
        int parsed = stoi(token, &processed, 10);
        if (processed != token.size()) return false;
        value = parsed;
        return true;
    } catch (const out_of_range&) {
        return false;
    } catch (const invalid_argument&) {
        return false;
    }
}

bool readInt(const string& prompt, int minVal, int maxVal, int& outValue) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) return false;

        string trimmed = trimText(line);
        int parsed = 0;
        if (!parseStrictInt(trimmed, parsed)) {
            cout << "Ошибка ввода: введите целое число от " << minVal << " до " << maxVal <<  endl;
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            cout << "Ошибка диапазона: допустимы значения от " << minVal << " до " << maxVal << endl;
            continue;
        }
        outValue = parsed;
        return true;
    }
}

// кол-во символов, а не байты 
size_t utf8Width(const string& text) {
    size_t width = 0;
    for (unsigned char ch : text) {
        if ((ch & 0xC0) != 0x80) width++;
    }
    return width;
}

// добавление пробела слева
string alignLeft(const string& text, size_t width) {
    size_t len = utf8Width(text);
    if (len >= width) return text;
    return text + string(width - len, ' ');
}

// справа
string alignRight(const string& text, size_t width) {
    size_t len = utf8Width(text);
    if (len >= width) return text;
    return string(width - len, ' ') + text;
}

// double->string
string formatFixed(double value, int precision) {
    ostringstream out;
    out << fixed << setprecision(precision) << value;
    return out.str();
}

string formatValue(double value) {
    ostringstream out;
    out << value;
    return out.str();
}