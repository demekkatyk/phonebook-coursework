#include "Validator.h"
#include <regex>
#include <ctime>
#include <sstream>
#include <locale>
#include <cctype>

std::string Validator::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}



bool Validator::isValidName(const std::string& name) {
    std::string trimmed = trim(name);

    if (trimmed.empty()) {
        return false;
    }

    size_t i = 0;
    bool firstIsLetter = false;

    while (i < trimmed.length()) {
        unsigned char c = static_cast<unsigned char>(trimmed[i]);

        bool isEnglish = (c >= 'A' && c <= 'Z') ||
                         (c >= 'a' && c <= 'z');

        bool isDigit = (c >= '0' && c <= '9');
        bool isSpace = (c == ' ');
        bool isDash = (c == '-');
        bool isRussian = false;

        if ((c == 0xD0 || c == 0xD1) && i + 1 < trimmed.length()) {
            unsigned char next = static_cast<unsigned char>(trimmed[i + 1]);

            if (next >= 0x80 && next <= 0xBF) {
                isRussian = true;
            } else {
                return false;
            }
        }

        // Проверяем первый символ до перехода к следующему.
        if (i == 0) {
            firstIsLetter = isEnglish || isRussian;
        }

        if (!isEnglish && !isRussian && !isDigit &&
            !isSpace && !isDash) {
            return false;
        }

        if (isRussian) {
            i += 2;
        } else {
            ++i;
        }
    }

    if (!firstIsLetter) {
        return false;
    }

    if (trimmed.front() == '-' || trimmed.back() == '-') {
        return false;
    }

    if (trimmed.back() == ' ') {
        return false;
    }

    return true;
}



bool Validator::isValidEmail(const std::string& email) {
    std::string trimmed = trim(email);

    // Имя пользователя — латинские буквы и цифры,
    // затем @, затем домен из латинских букв и цифр,
    // при необходимости с точками и зоной (например, gmail.com).
    std::regex pattern("^[a-zA-Z0-9]+@[a-zA-Z0-9]+(\\.[a-zA-Z0-9]+)+$");

    return std::regex_match(trimmed, pattern);
}

bool Validator::isValidPhone(const std::string& phone) {
    std::string trimmed = trim(phone);

    // Допустимые варианты записи номера:
    // +78121234567, 88121234567,
    // +7(812)1234567, 8(812)1234567,
    // +7(812)123-45-67, 8(812)123-45-67.
    //
    // Сначала убираем все нецифровые символы и проверяем,
    // что осталось ровно 11 цифр и первая — 7 или 8.
    // Затем отдельно проверяем исходную строку на допустимый шаблон,
    // чтобы отсечь мусор вроде "8--812--123--45--67".
    std::string digits;
    for (char ch : trimmed) {
        if (std::isdigit(static_cast<unsigned char>(ch))) {
            digits += ch;
        }
    }

    if (digits.size() != 11) {
        return false;
    }

    if (digits[0] != '7' && digits[0] != '8') {
        return false;
    }

    // Проверяем, что исходная строка соответствует одному из
    // разрешённых шаблонов (скобки и дефисы только там, где нужно).
    std::regex pattern(
        "^(\\+7|8)"
        "(\\(\\d{3}\\)|\\d{3})"
        "\\d{3}"
        "(\\d{2}\\d{2}|-\\d{2}-\\d{2})$"
    );

    return std::regex_match(trimmed, pattern);
}

bool Validator::isValidDate(const std::string& date) {
    std::regex pattern("^\\d{4}-\\d{2}-\\d{2}$");
    if (!std::regex_match(date, pattern)) return false;

    int year, month, day;
    char dash1, dash2;
    std::istringstream iss(date);
    iss >> year >> dash1 >> month >> dash2 >> day;

    if (month < 1 || month > 12 || day < 1 || day > 31) return false;

    time_t t = time(nullptr);
    tm* now = localtime(&t);
    int currentYear = now->tm_year + 1900;
    int currentMonth = now->tm_mon + 1;
    int currentDay = now->tm_mday;

    if (year > currentYear) return false;
    if (year == currentYear && month > currentMonth) return false;
    if (year == currentYear && month == currentMonth && day >= currentDay) return false;

    int daysInMonth[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (isLeap) daysInMonth[2] = 29;

    if (day > daysInMonth[month]) return false;
    return true;
}