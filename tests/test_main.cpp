#include "../src/Validator.h"
#include "../src/FileStorage.h"
#include <iostream>
#include <fstream>
#include <cstdio>

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++passed;
        std::cout << "  [OK]   " << name << "\n";
    } else {
        ++failed;
        std::cout << "  [FAIL] " << name << "\n";
    }
}

void testNames() {
    std::cout << "Проверка имён:\n";
    check(Validator::isValidName("Иван"), "Иван");
    check(Validator::isValidName("Иван-Царевич"), "Иван-Царевич");
    check(Validator::isValidName("  Иван  "), "Иван с пробелами по краям");
    check(Validator::isValidName("Иван 2"), "Иван с цифрой");
    check(!Validator::isValidName("-Иван"), "начинается с дефиса");
    check(!Validator::isValidName("Иван-"), "заканчивается дефисом");
    check(!Validator::isValidName(""), "пустая строка");
    check(!Validator::isValidName("Иван!"), "запрещённый символ");
}

void testEmails() {
    std::cout << "Проверка email:\n";
    check(Validator::isValidEmail("kvakva@gmail.com"), "kvakva@gmail.com");
    check(Validator::isValidEmail("user123@mail.ru"), "user123@mail.ru");
    check(Validator::isValidEmail("  test@example.com  "), "с пробелами по краям");
    check(!Validator::isValidEmail("bad@"), "без домена");
    check(!Validator::isValidEmail("@bad.com"), "без имени пользователя");
    check(!Validator::isValidEmail("bad name@mail.com"), "пробел в имени");
    check(!Validator::isValidEmail("bad@mail"), "домен без точки");
    check(!Validator::isValidEmail("русский@mail.com"), "кириллица в имени");
}

void testPhones() {
    std::cout << "Проверка телефонов:\n";
    check(Validator::isValidPhone("+78121234567"), "+78121234567");
    check(Validator::isValidPhone("88121234567"), "88121234567");
    check(Validator::isValidPhone("+7(812)1234567"), "+7(812)1234567");
    check(Validator::isValidPhone("8(812)1234567"), "8(812)1234567");
    check(Validator::isValidPhone("+7(812)123-45-67"), "+7(812)123-45-67");
    check(Validator::isValidPhone("8(812)123-45-67"), "8(812)123-45-67");
    check(!Validator::isValidPhone("12345"), "слишком короткий");
    check(!Validator::isValidPhone("+18121234567"), "неверный код страны");
    check(!Validator::isValidPhone("8--812--123--45--67"), "лишние дефисы");
}

void testDates() {
    std::cout << "Проверка дат:\n";
    check(Validator::isValidDate("2000-01-01"), "2000-01-01");
    check(Validator::isValidDate("2000-02-29"), "високосный 2000-02-29");
    check(!Validator::isValidDate("2001-02-29"), "невисокосный 2001-02-29");
    check(!Validator::isValidDate("2000-13-01"), "месяц 13");
    check(!Validator::isValidDate("2000-00-10"), "месяц 0");
    check(!Validator::isValidDate("2000-04-31"), "31 апреля");
    check(!Validator::isValidDate("2999-01-01"), "дата в будущем");
    check(!Validator::isValidDate("01.01.2000"), "неверный формат");
}

void testFileStorage() {
    std::cout << "Проверка файлового хранилища:\n";

    const std::string path = "test_contacts.txt";
    std::remove(path.c_str());

    {
        FileStorage storage(path);
        storage.load();

        Contact c;
        c.firstName = "Иван";
        c.lastName = "Петров";
        c.patronymic = "Иванович";
        c.address = "ул. Ленина, 1";
        c.birthDate = "2000-01-01";
        c.email = "ivan@mail.com";
        c.phones = {"+78121234567", "8(812)123-45-67"};

        storage.addContact(c);

        auto all = storage.getAll();
        check(all.size() == 1, "контакт добавлен");
        check(all[0].id > 0, "контакту присвоен ID");
        check(all[0].phones.size() == 2, "сохранены два телефона");
    }

    {
        FileStorage storage(path);
        storage.load();

        auto all = storage.getAll();
        check(all.size() == 1, "контакт прочитан после перезагрузки");
        check(all[0].email == "ivan@mail.com", "email сохранился");
        check(all[0].phones.size() == 2, "телефоны сохранились");

        int id = all[0].id;
        storage.removeContact(id);
        check(storage.getAll().empty(), "контакт удалён по ID");
    }

    std::remove(path.c_str());
}

int main() {
    testNames();
    testEmails();
    testPhones();
    testDates();
    testFileStorage();

    std::cout << "\nПройдено: " << passed << ", провалено: " << failed << "\n";
    return failed == 0 ? 0 : 1;
}
