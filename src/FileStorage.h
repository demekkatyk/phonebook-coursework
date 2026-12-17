#pragma once
#include "Contact.h"
#include "IStorage.h"
#include <vector>
#include <string>

class FileStorage : public IStorage {
public:
    explicit FileStorage(const std::string& filename);

    void load() override;
    void save() override;
    void addContact(const Contact& c) override;
    void removeContact(int id) override;
    void updateContact(const Contact& c) override;
    std::vector<Contact> getAll() const override;

private:
    std::string filename;
    std::vector<Contact> contacts;
    int nextId;
};
