#pragma once
#include <string>
#include <vector>
struct Contact {
    int id;
    std::string firstName, lastName, patronymic, address, birthDate, email;
    std::vector<std::string> phones;
};
