#include "../src/Validator.h"
#include <iostream>

int main() {
    const char* emails[] = {
        "kvakva@gmail.com",
        "user123@mail.ru",
        "  test@example.com  ",
        "bad@",
        "@bad.com",
        "bad name@mail.com",
        "bad@mail",
        "русский@mail.com"
    };

    for (const char* e : emails) {
        std::cout << "\"" << e << "\" -> " << Validator::isValidEmail(e) << "\n";
    }
    return 0;
}
