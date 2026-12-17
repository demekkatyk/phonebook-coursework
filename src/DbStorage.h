#pragma once
#include "Contact.h"
#include "IStorage.h"
#include <QSqlDatabase>
#include <string>
#include <vector>

// Хранилище контактов в PostgreSQL через Qt SQL.
// Реализует тот же интерфейс, что и FileStorage.
class DbStorage : public IStorage {
public:
    DbStorage(const std::string& host,
              int port,
              const std::string& dbName,
              const std::string& user,
              const std::string& password);

    ~DbStorage() override;

    void load() override;
    void save() override;
    void addContact(const Contact& c) override;
    void removeContact(int id) override;
    void updateContact(const Contact& c) override;
    std::vector<Contact> getAll() const override;

private:
    bool ensureSchema();
    std::vector<std::string> phonesFor(int contactId) const;

    QSqlDatabase db;
    std::vector<Contact> contacts;
};
