#pragma once
#include "Contact.h"
#include <vector>

// Общий интерфейс для всех хранилищ контактов.
// FileStorage и DbStorage реализуют его, поэтому остальной код
// (консольный main и Qt-интерфейс) работает с любым из них одинаково.
class IStorage {
public:
    virtual ~IStorage() = default;

    virtual void load() = 0;
    virtual void save() = 0;
    virtual void addContact(const Contact& c) = 0;
    virtual void removeContact(int id) = 0;
    virtual void updateContact(const Contact& c) = 0;
    virtual std::vector<Contact> getAll() const = 0;
};
