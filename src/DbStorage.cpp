#include "DbStorage.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

DbStorage::DbStorage(const std::string& host,
                     int port,
                     const std::string& dbName,
                     const std::string& user,
                     const std::string& password) {
    // Важно присвоить результат QSqlDatabase::addDatabase() переменной,
    // иначе конфигурация соединения не применится.
    db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName(QString::fromStdString(host));
    db.setPort(port);
    db.setDatabaseName(QString::fromStdString(dbName));
    db.setUserName(QString::fromStdString(user));
    db.setPassword(QString::fromStdString(password));

    if (!db.open()) {
        qWarning() << "Не удалось подключиться к PostgreSQL:"
                   << db.lastError().text();
    } else {
        ensureSchema();
    }
}

DbStorage::~DbStorage() {
    if (db.isOpen()) {
        db.close();
    }
}

bool DbStorage::ensureSchema() {
    // Таблицы создаются скриптом при настройке базы,
    // но на всякий случай проверим наличие contacts.
    QSqlQuery query(db);
    if (!query.exec("SELECT 1 FROM contacts LIMIT 1")) {
        qWarning() << "Таблица contacts не найдена:" << query.lastError().text();
        return false;
    }
    return true;
}

std::vector<std::string> DbStorage::phonesFor(int contactId) const {
    std::vector<std::string> result;
    QSqlQuery query(db);
    query.prepare("SELECT phone FROM phones WHERE contact_id = :id ORDER BY id");
    query.bindValue(":id", contactId);

    if (!query.exec()) {
        qWarning() << "Ошибка чтения телефонов:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.push_back(query.value(0).toString().toStdString());
    }

    return result;
}

void DbStorage::load() {
    contacts.clear();

    QSqlQuery query(db);
    if (!query.exec("SELECT id, first_name, last_name, patronymic, "
                    "address, birth_date, email FROM contacts ORDER BY id")) {
        qWarning() << "Ошибка загрузки контактов:" << query.lastError().text();
        return;
    }

    while (query.next()) {
        Contact c;
        c.id = query.value(0).toInt();
        c.firstName = query.value(1).toString().toStdString();
        c.lastName = query.value(2).toString().toStdString();
        c.patronymic = query.value(3).toString().toStdString();
        c.address = query.value(4).toString().toStdString();
        c.birthDate = query.value(5).toString().toStdString();
        c.email = query.value(6).toString().toStdString();
        c.phones = phonesFor(c.id);

        contacts.push_back(c);
    }
}

void DbStorage::save() {
    // Данные пишутся по одной операции сразу в базу,
    // поэтому отдельное сохранение не требуется.
}

void DbStorage::addContact(const Contact& contact) {
    QSqlQuery query(db);
    query.prepare("INSERT INTO contacts "
                  "(first_name, last_name, patronymic, address, birth_date, email) "
                  "VALUES (:first, :last, :patr, :addr, :birth, :email) "
                  "RETURNING id");
    query.bindValue(":first", QString::fromStdString(contact.firstName));
    query.bindValue(":last", QString::fromStdString(contact.lastName));
    query.bindValue(":patr", QString::fromStdString(contact.patronymic));
    query.bindValue(":addr", QString::fromStdString(contact.address));
    query.bindValue(":birth", QString::fromStdString(contact.birthDate));
    query.bindValue(":email", QString::fromStdString(contact.email));

    if (!query.exec() || !query.next()) {
        qWarning() << "Ошибка добавления контакта:" << query.lastError().text();
        return;
    }

    int newId = query.value(0).toInt();

    for (const std::string& phone : contact.phones) {
        QSqlQuery phoneQuery(db);
        phoneQuery.prepare("INSERT INTO phones (contact_id, phone) "
                           "VALUES (:contact_id, :phone)");
        phoneQuery.bindValue(":contact_id", newId);
        phoneQuery.bindValue(":phone", QString::fromStdString(phone));

        if (!phoneQuery.exec()) {
            qWarning() << "Ошибка добавления телефона:"
                       << phoneQuery.lastError().text();
        }
    }
}

void DbStorage::removeContact(int id) {
    // Удаление контакта каскадно удалит и его телефоны
    // благодаря ON DELETE CASCADE в схеме.
    QSqlQuery query(db);
    query.prepare("DELETE FROM contacts WHERE id = :id");
    query.bindValue(":id", id);

    if (!query.exec()) {
        qWarning() << "Ошибка удаления контакта:" << query.lastError().text();
    }
}

void DbStorage::updateContact(const Contact& contact) {
    QSqlQuery query(db);
    query.prepare("UPDATE contacts SET first_name = :first, last_name = :last, "
                  "patronymic = :patr, address = :addr, birth_date = :birth, "
                  "email = :email WHERE id = :id");
    query.bindValue(":first", QString::fromStdString(contact.firstName));
    query.bindValue(":last", QString::fromStdString(contact.lastName));
    query.bindValue(":patr", QString::fromStdString(contact.patronymic));
    query.bindValue(":addr", QString::fromStdString(contact.address));
    query.bindValue(":birth", QString::fromStdString(contact.birthDate));
    query.bindValue(":email", QString::fromStdString(contact.email));
    query.bindValue(":id", contact.id);

    if (!query.exec()) {
        qWarning() << "Ошибка обновления контакта:" << query.lastError().text();
    }

    // Перезаписываем телефоны: удаляем старые и вставляем новые.
    QSqlQuery deletePhones(db);
    deletePhones.prepare("DELETE FROM phones WHERE contact_id = :id");
    deletePhones.bindValue(":id", contact.id);
    deletePhones.exec();

    for (const std::string& phone : contact.phones) {
        QSqlQuery phoneQuery(db);
        phoneQuery.prepare("INSERT INTO phones (contact_id, phone) "
                           "VALUES (:contact_id, :phone)");
        phoneQuery.bindValue(":contact_id", contact.id);
        phoneQuery.bindValue(":phone", QString::fromStdString(phone));
        phoneQuery.exec();
    }
}

std::vector<Contact> DbStorage::getAll() const {
    return contacts;
}
