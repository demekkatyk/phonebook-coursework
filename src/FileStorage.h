#pragma once
#include "Contact.h"
#include <vector>
#include <string>
class FileStorage {
public:
    FileStorage(const std::string& filename);
    void load();
    void save();
    void addContact(const Contact& c);
    void removeContact(int id);
    std::vector<Contact> getAll() const;
private:
    std::string filename;
    std::vector<Contact> contacts;
    int nextId;
};
