
#include "FileStorage.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

FileStorage::FileStorage(const std::string& filename)
    : filename(filename), nextId(1) {}

void FileStorage::load() {
    std::ifstream file(filename);

    if (!file.is_open()) {
        return;
    }

    contacts.clear();
    nextId = 1;

    std::string line;

    while (std::getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        std::stringstream ss(line);
        Contact c;

        std::string firstField;
        std::getline(ss, firstField, ';');

        // Проверяем, начинается ли строка с ID.
        bool hasId = !firstField.empty() &&
            std::all_of(firstField.begin(), firstField.end(),
                [](unsigned char ch) {
                    return std::isdigit(ch);
                });

        if (hasId) {
            // Новый формат: ID;Имя;Фамилия;...
            c.id = std::stoi(firstField);

            std::getline(ss, c.firstName, ';');
        } else {
            // Старый формат: Имя;Фамилия;...
            // Назначаем ID старым контактам автоматически.
            c.id = nextId++;
            c.firstName = firstField;
        }

        std::string phonesStr;

        std::getline(ss, c.lastName, ';');
        std::getline(ss, c.patronymic, ';');
        std::getline(ss, c.address, ';');
        std::getline(ss, c.birthDate, ';');
        std::getline(ss, c.email, ';');
        std::getline(ss, phonesStr, ';');

        std::stringstream ps(phonesStr);
        std::string phone;

        while (std::getline(ps, phone, ',')) {
            if (!phone.empty()) {
                c.phones.push_back(phone);
            }
        }

        contacts.push_back(c);

        if (c.id >= nextId) {
            nextId = c.id + 1;
        }
    }
}

void FileStorage::save() {
    std::ofstream file(filename);

    if (!file.is_open()) {
        return;
    }

    for (const auto& c : contacts) {
        std::string phones;

        for (size_t i = 0; i < c.phones.size(); ++i) {
            phones += c.phones[i];

            if (i + 1 < c.phones.size()) {
                phones += ",";
            }
        }

        // Теперь ID тоже сохраняется в файле.
        file << c.id << ";"
             << c.firstName << ";"
             << c.lastName << ";"
             << c.patronymic << ";"
             << c.address << ";"
             << c.birthDate << ";"
             << c.email << ";"
             << phones << "\n";
    }
}

void FileStorage::addContact(const Contact& contact) {
    Contact c = contact;

    // Назначаем новый уникальный ID.
    c.id = nextId++;

    contacts.push_back(c);
    save();
}

void FileStorage::removeContact(int id) {
    for (auto it = contacts.begin(); it != contacts.end(); ++it) {
        if (it->id == id) {
            contacts.erase(it);
            save();
            return;
        }
    }
}

std::vector<Contact> FileStorage::getAll() const {
    return contacts;
}

void FileStorage::updateContact(const Contact& contact) {
    for (auto& c : contacts) {
        if (c.id == contact.id) {
            c = contact;
            save();
            return;
        }
    }
}
