#include "../src/Validator.h"
#include <iostream>

int main() {
    const char* phones[] = {
        "+78121234567",
        "88121234567",
        "+7(812)1234567",
        "8(812)1234567",
        "+7(812)123-45-67",
        "8(812)123-45-67"
    };

    for (const char* p : phones) {
        std::cout << p << " -> " << Validator::isValidPhone(p) << "\n";
    }
    return 0;
}
