
#include "FileStorage.h"
#include "Validator.h"
#include <iostream>
#include <sstream>
#include <string>

int main() {
    FileStorage storage("data.txt");
    storage.load();

    int choice;

    while (true) {
        std::cout << "\n1. Добавить 2. Показать 3. Удалить 0. Выход: ";

        std::string menuInput;
        std::getline(std::cin, menuInput);

        // Пустой Enter — выход из программы.
        if (menuInput.empty()) {
            break;
        }

        std::stringstream menuStream(menuInput);
        std::string extra;

        if (!(menuStream >> choice) || (menuStream >> extra)) {
            std::cout << "Введите номер пункта меню.\n";
            continue;
        }

        if (choice == 1) {
            Contact c;

            std::cout << "Имя: ";
            std::getline(std::cin, c.firstName);

            std::cout << "Фамилия: ";
            std::getline(std::cin, c.lastName);

            std::cout << "Отчество: ";
            std::getline(std::cin, c.patronymic);

            std::cout << "Адрес: ";
            std::getline(std::cin, c.address);

            std::cout << "Дата (ГГГГ-ММ-ДД): ";
            std::getline(std::cin, c.birthDate);

            std::cout << "Email: ";
            std::getline(std::cin, c.email);

            std::string phone;

            std::cout << "Телефон (Enter для выхода): ";

            while (std::getline(std::cin, phone) && !phone.empty()) {
                if (Validator::isValidPhone(phone)) {
                    c.phones.push_back(phone);
                } else {
                    std::cout << "Неверный формат. Введите снова: ";
                }
            }

            bool valid =
                Validator::isValidName(c.firstName) &&
                Validator::isValidName(c.lastName) &&
                Validator::isValidEmail(c.email) &&
                Validator::isValidDate(c.birthDate) &&
                !c.phones.empty();

            if (valid) {
                storage.addContact(c);
                std::cout << "Контакт добавлен.\n";
            } else {
                std::cout << "Ошибка валидации!\n";
            }

        } else if (choice == 2) {
            auto contacts = storage.getAll();

            if (contacts.empty()) {
                std::cout << "Справочник пуст.\n";
            } else {
                for (const auto& c : contacts) {
                    std::cout << c.id << " "
                              << c.lastName << " "
                              << c.firstName << " "
                              << c.email << "\n";
                }
            }

        } else if (choice == 3) {
            std::cout << "ID: ";

            std::string idInput;
            std::getline(std::cin, idInput);

            std::stringstream idStream(idInput);
            int id;

            if (!(idStream >> id) || (idStream >> extra)) {
                std::cout << "Некорректный ID.\n";
                continue;
            }

            storage.removeContact(id);
            std::cout << "Если контакт с таким ID существовал, он удален.\n";

        } else if (choice == 0) {
            break;

        } else {
            std::cout << "Нет такого пункта меню.\n";
        }
    }

    std::cout << "Программа завершена.\n";
    return 0;
}
