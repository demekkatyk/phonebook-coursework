#pragma once
#include <string>
class Validator {
public:
    static bool isValidName(const std::string& name);
    static bool isValidEmail(const std::string& email);
    static bool isValidPhone(const std::string& phone);
    static bool isValidDate(const std::string& date);
    static std::string trim(const std::string& str);
};
