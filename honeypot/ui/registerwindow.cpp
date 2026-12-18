#include "registerwindow.h"
#include "ui_registerwindow.h"
#include "DataBase.h"

#include <QMessageBox>
#include <QByteArray>
#include <QPushButton>
#include <sodium.h>
#include <exception>

RegisterWindow::RegisterWindow(QWidget *parent) : QDialog(parent), ui(new Ui::RegisterWindow)
{
    ui->setupUi(this);
    ui->labelTitle->setText("Регистрация администратора");
    connect(ui->buttonRegister, &QPushButton::clicked, this, &RegisterWindow::tryRegister);
    connect(ui->buttonCancel, &QPushButton::clicked, this, &QDialog::reject);
}

RegisterWindow::~RegisterWindow()
{
    delete ui;
}

void RegisterWindow::tryRegister()
{
    // Получаем логин
    QString login = ui->editLogin->text().trimmed();

    // Проверяем заполненность полей
    if (login.isEmpty() || ui->editPassword->text().isEmpty() || ui->editRepeat->text().isEmpty()) {

        QMessageBox::warning(this, "Регистрация","Заполните все поля");
        return;
    }

    // Проверяем длину пароля
    if (ui->editPassword->text().toUcs4().size() < 8) {

        QMessageBox::warning(this, "Регистрация", "Пароль должен содержать не менее 8 символов");
        return;
    }

    // Проверяем совпадение паролей
    if (ui->editPassword->text() != ui->editRepeat->text()) {

        QMessageBox::warning(this, "Регистрация", "Пароли не совпадают");
        return;
    }

    // Преобразуем пароль в последовательность байтов
    QByteArray password = ui->editPassword->text().toUtf8();


    ui->editPassword->clear();
    ui->editRepeat->clear();

    // Создаём массив для хранения хеша
    char hash[crypto_pwhash_STRBYTES]{};

    // Хешируем пароль
    int result = crypto_pwhash_str(
        hash,
        password.constData(),
        password.size(),
        crypto_pwhash_OPSLIMIT_INTERACTIVE,
        crypto_pwhash_MEMLIMIT_INTERACTIVE
        );

    sodium_memzero(password.data(), password.size());

    if (result != 0) {
        QMessageBox::critical(this, "Ошибка", "Не удалось создать хеш пароля");
        return;
    }

    // Добавляем пользователя в базу данных
    try {
        DataBase database;

        if (!database.addUser(login.toStdString(), hash)) {

            QMessageBox::warning(this, "Регистрация", "Администратор уже зарегистрирован");

            reject();
            return;
        }

        QMessageBox::information(this, "Регистрация", "Администратор успешно зарегистрирован");

        accept();

    } catch (const pqxx::broken_connection&) {

        QMessageBox::critical(this, "Ошибка", "Не удалось подключиться к базе данных");

    } catch (const std::exception&) {
        QMessageBox::critical(this, "Ошибка", "Не удалось зарегистрировать пользователя");
    }
}
