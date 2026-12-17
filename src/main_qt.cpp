#include "FileStorage.h"
#include "DbStorage.h"
#include "Validator.h"

#include <QApplication>
#include <QMainWindow>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialog>
#include <QFormLayout>
#include <QDateEdit>
#include <QMessageBox>
#include <QHeaderView>
#include <QFile>
#include <QTextStream>
#include <QStringList>

// Простое окно со таблицей контактов, поиском и кнопками.
class MainWindow : public QMainWindow {
public:
    MainWindow(IStorage* storage, QWidget* parent = nullptr)
        : QMainWindow(parent), storage(storage) {
        setWindowTitle("Телефонный справочник");
        resize(900, 600);

        auto* central = new QWidget(this);
        auto* layout = new QVBoxLayout(central);

        // Строка поиска по нескольким полям.
        auto* searchLayout = new QHBoxLayout();
        searchEdit = new QLineEdit(this);
        searchEdit->setPlaceholderText("Поиск по фамилии, имени, email или телефону");
        searchLayout->addWidget(searchEdit);
        layout->addLayout(searchLayout);

        // Таблица контактов.
        table = new QTableWidget(this);
        table->setColumnCount(6);
        table->setHorizontalHeaderLabels(
            {"ID", "Фамилия", "Имя", "Отчество", "Email", "Телефоны"});
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        // Включаем сортировку по клику на заголовок.
        table->setSortingEnabled(true);
        table->horizontalHeader()->setStretchLastSection(true);
        layout->addWidget(table);

        // Кнопки управления.
        auto* buttonsLayout = new QHBoxLayout();
        auto* addButton = new QPushButton("Добавить", this);
        auto* editButton = new QPushButton("Редактировать", this);
        auto* deleteButton = new QPushButton("Удалить", this);
        buttonsLayout->addWidget(addButton);
        buttonsLayout->addWidget(editButton);
        buttonsLayout->addWidget(deleteButton);
        layout->addLayout(buttonsLayout);

        setCentralWidget(central);

        connect(addButton, &QPushButton::clicked, this, [this]() { addContact(); });
        connect(editButton, &QPushButton::clicked, this, [this]() { editContact(); });
        connect(deleteButton, &QPushButton::clicked, this, [this]() { deleteContact(); });
        connect(searchEdit, &QLineEdit::textChanged, this, [this](const QString&) { refreshTable(); });

        refreshTable();
    }

private:
    IStorage* storage;
    QTableWidget* table;
    QLineEdit* searchEdit;

    // Диалог ввода/редактирования контакта.
    bool editDialog(Contact& contact, const QString& title) {
        QDialog dialog(this);
        dialog.setWindowTitle(title);

        auto* form = new QFormLayout(&dialog);

        auto* firstNameEdit = new QLineEdit(QString::fromStdString(contact.firstName));
        auto* lastNameEdit = new QLineEdit(QString::fromStdString(contact.lastName));
        auto* patronymicEdit = new QLineEdit(QString::fromStdString(contact.patronymic));
        auto* addressEdit = new QLineEdit(QString::fromStdString(contact.address));
        auto* emailEdit = new QLineEdit(QString::fromStdString(contact.email));
        auto* phonesEdit = new QLineEdit();

        QStringList phonesList;
        for (const auto& p : contact.phones) phonesList << QString::fromStdString(p);
        phonesEdit->setText(phonesList.join(", "));
        phonesEdit->setPlaceholderText("Несколько номеров через запятую");

        auto* dateEdit = new QDateEdit(&dialog);
        dateEdit->setCalendarPopup(true);
        dateEdit->setDisplayFormat("yyyy-MM-dd");
        QDate date = QDate::fromString(QString::fromStdString(contact.birthDate), "yyyy-MM-dd");
        if (!date.isValid()) date = QDate::currentDate().addYears(-20);
        dateEdit->setDate(date);

        form->addRow("Имя:", firstNameEdit);
        form->addRow("Фамилия:", lastNameEdit);
        form->addRow("Отчество:", patronymicEdit);
        form->addRow("Адрес:", addressEdit);
        form->addRow("Дата рождения:", dateEdit);
        form->addRow("Email:", emailEdit);
        form->addRow("Телефоны:", phonesEdit);

        auto* buttons = new QHBoxLayout();
        auto* okButton = new QPushButton("Сохранить", &dialog);
        auto* cancelButton = new QPushButton("Отмена", &dialog);
        buttons->addWidget(okButton);
        buttons->addWidget(cancelButton);
        form->addRow(buttons);

        connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);
        connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);

        if (dialog.exec() != QDialog::Accepted) {
            return false;
        }

        // Валидация полей через те же правила, что и в консольной версии.
        std::string firstName = Validator::trim(firstNameEdit->text().toStdString());
        std::string lastName = Validator::trim(lastNameEdit->text().toStdString());
        std::string email = Validator::trim(emailEdit->text().toStdString());
        std::string birth = dateEdit->date().toString("yyyy-MM-dd").toStdString();

        if (!Validator::isValidName(firstName) ||
            !Validator::isValidName(lastName) ||
            !Validator::isValidEmail(email) ||
            !Validator::isValidDate(birth)) {
            QMessageBox::warning(this, "Ошибка", "Некорректные данные контакта.");
            return false;
        }

        std::vector<std::string> phones;
        for (const QString& part : phonesEdit->text().split(',', Qt::SkipEmptyParts)) {
            std::string phone = Validator::trim(part.toStdString());
            if (!Validator::isValidPhone(phone)) {
                QMessageBox::warning(this, "Ошибка",
                                     "Некорректный телефон: " + QString::fromStdString(phone));
                return false;
            }
            phones.push_back(phone);
        }
        if (phones.empty()) {
            QMessageBox::warning(this, "Ошибка", "Нужен хотя бы один телефон.");
            return false;
        }

        contact.firstName = firstName;
        contact.lastName = lastName;
        contact.patronymic = Validator::trim(patronymicEdit->text().toStdString());
        contact.address = Validator::trim(addressEdit->text().toStdString());
        contact.birthDate = birth;
        contact.email = email;
        contact.phones = phones;
        return true;
    }

    void addContact() {
        Contact c;
        c.id = 0;
        if (!editDialog(c, "Добавить контакт")) return;

        storage->addContact(c);
        storage->load();
        refreshTable();
    }

    void editContact() {
        int row = table->currentRow();
        if (row < 0) {
            QMessageBox::information(this, "Нет выбора", "Выберите контакт в таблице.");
            return;
        }

        int id = table->item(row, 0)->text().toInt();
        auto all = storage->getAll();
        for (const auto& c : all) {
            if (c.id == id) {
                Contact edited = c;
                if (!editDialog(edited, "Редактировать контакт")) return;
                storage->updateContact(edited);
                storage->load();
                refreshTable();
                return;
            }
        }
    }

    void deleteContact() {
        int row = table->currentRow();
        if (row < 0) {
            QMessageBox::information(this, "Нет выбора", "Выберите контакт в таблице.");
            return;
        }

        int id = table->item(row, 0)->text().toInt();
        if (QMessageBox::question(this, "Удаление",
                                  "Удалить выбранный контакт?") != QMessageBox::Yes) {
            return;
        }

        storage->removeContact(id);
        storage->load();
        refreshTable();
    }

    void refreshTable() {
        QString filter = searchEdit->text().trimmed().toLower();
        auto contacts = storage->getAll();

        table->setSortingEnabled(false);
        table->setRowCount(0);

        for (const auto& c : contacts) {
            QStringList phones;
            for (const auto& p : c.phones) phones << QString::fromStdString(p);

            QStringList searchable = {
                QString::fromStdString(c.lastName).toLower(),
                QString::fromStdString(c.firstName).toLower(),
                QString::fromStdString(c.email).toLower(),
                phones.join(" ").toLower()
            };

            if (!filter.isEmpty()) {
                bool matched = false;
                for (const QString& field : searchable) {
                    if (field.contains(filter)) { matched = true; break; }
                }
                if (!matched) continue;
            }

            int row = table->rowCount();
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(QString::number(c.id)));
            table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(c.lastName)));
            table->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(c.firstName)));
            table->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(c.patronymic)));
            table->setItem(row, 4, new QTableWidgetItem(QString::fromStdString(c.email)));
            table->setItem(row, 5, new QTableWidgetItem(phones.join(", ")));
        }

        table->setSortingEnabled(true);
    }
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    // Выбор хранилища: если рядом лежит config.txt с "storage=database",
    // используем PostgreSQL, иначе — файл data.txt.
    bool useDatabase = false;
    QFile config("config.txt");
    if (config.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&config);
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (line == "storage=database") {
                useDatabase = true;
            }
        }
    }

    IStorage* storage = nullptr;
    if (useDatabase) {
        storage = new DbStorage("localhost", 5432, "phonebook_db",
                                "phonebook_user", "phonebook_pass");
    } else {
        storage = new FileStorage("data.txt");
    }

    storage->load();

    MainWindow window(storage);
    window.show();

    int result = app.exec();
    delete storage;
    return result;
}
