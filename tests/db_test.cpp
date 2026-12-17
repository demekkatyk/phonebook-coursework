#include "../src/DbStorage.h"
#include <QCoreApplication>
#include <iostream>

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);

    DbStorage db("localhost", 5432, "phonebook_db", "phonebook_user", "phonebook_pass");
    db.load();

    std::cout << "Контактов до добавления: " << db.getAll().size() << "\n";

    Contact c;
    c.firstName = "Тест";
    c.lastName = "Проверка";
    c.patronymic = "Дб";
    c.address = "ул. Тестовая, 1";
    c.birthDate = "2000-01-01";
    c.email = "test@mail.com";
    c.phones = {"+78121234567", "8(812)123-45-67"};

    db.addContact(c);
    db.load();

    auto all = db.getAll();
    std::cout << "Контактов после добавления: " << all.size() << "\n";

    bool found = false;
    int addedId = -1;
    for (const auto& item : all) {
        if (item.email == "test@mail.com") {
            found = true;
            addedId = item.id;
            std::cout << "Найден контакт id=" << item.id
                      << ", телефонов: " << item.phones.size() << "\n";
        }
    }

    if (!found) {
        std::cout << "FAIL: добавленный контакт не найден\n";
        return 1;
    }

    db.removeContact(addedId);
    db.load();
    std::cout << "Контактов после удаления: " << db.getAll().size() << "\n";

    std::cout << "DB TEST PASSED\n";
    return 0;
}
