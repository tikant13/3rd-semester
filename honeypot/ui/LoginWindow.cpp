#include "LoginWindow.h"
#include "ui_LoginWindow.h"
#include "registerwindow.h"
#include "DataBase.h"
#include <QTimer>
#include <QMessageBox>
#include <QByteArray>
#include <QPushButton>
#include <sodium.h>
#include <optional>
#include <exception>

LoginWindow::LoginWindow(QWidget *parent) : QDialog(parent), ui(new Ui::LoginWindow)
{
    ui->setupUi(this);

    connect(ui->buttonLogin, &QPushButton::clicked, this, &LoginWindow::tryLogin);

    connect(ui->buttonRegister, &QPushButton::clicked, this, &LoginWindow::openRegistration);

    ui->buttonRegister->hide();
    ui->buttonLogin->setEnabled(false);

    ui->buttonRegister->setText("Создать администратора");

    QTimer::singleShot(0, this, &LoginWindow::updateRegistration);
}

LoginWindow::~LoginWindow()
{
    delete ui;
}

void LoginWindow::openRegistration(){
    RegisterWindow registration(this);

    registration.exec();

    updateRegistration();
}

void LoginWindow::tryLogin()
{
    // получаем логин
    QString login = ui->editLogin->text().trimmed();

    // проверяем поля
    if (login.isEmpty() || ui->editPassword->text().isEmpty()) {
        QMessageBox::warning(this, "Вход", "Введите логин и пароль");
        return;
    }

    try {
        DataBase database;

        // Получаем хеш пароля пользователя
        std::optional<std::string> hash =
            database.getUserHash(login.toStdString());

        // Получаем введённый пароль
        QByteArray password = ui->editPassword->text().toUtf8();

        ui->editPassword->clear();

        bool valid = false;

        // Если пользователь существует
        if (hash.has_value()) {

            int result = crypto_pwhash_str_verify(
                hash.value().c_str(),
                password.constData(),
                password.size()
                );

            if (result == 0) {
                valid = true;
            }

        } else {
            // выполняем вычисление для отсутствующего логина
            char temporaryHash[crypto_pwhash_STRBYTES]{};

            int result = crypto_pwhash_str(
                temporaryHash,
                password.constData(),
                password.size(),
                crypto_pwhash_OPSLIMIT_INTERACTIVE,
                crypto_pwhash_MEMLIMIT_INTERACTIVE
                );

            sodium_memzero(temporaryHash, sizeof(temporaryHash));

            if (result != 0) {
                sodium_memzero(password.data(), password.size());
                QMessageBox::critical(this, "Ошибка", "Не удалось проверить пароль");
                return;
            }
        }

        // Очищаем буфер пароля
        sodium_memzero(password.data(), password.size());

        // Проверяем результат входа
        if (valid == false) {
            QMessageBox::warning(this, "Вход", "Неверный логин или пароль");

            ui->editPassword->setFocus();

            return;
        }

        // Вход выполнен успешно
        accept();

    } catch (const pqxx::broken_connection&) {

        QMessageBox::critical(this, "Ошибка", "Не удалось подключиться к базе данных");

    } catch (const std::exception&) {

        QMessageBox::critical(this, "Ошибка", "Не удалось проверить учётные данные");
    }
}

void LoginWindow::updateRegistration()
{
    try {
        DataBase database;

        bool adminExists = database.prepareAdminLogin();

        ui->buttonRegister->setVisible(!adminExists);

        ui->buttonLogin->setEnabled(adminExists);
        ui->editLogin->setEnabled(adminExists);
        ui->editPassword->setEnabled(adminExists);

        ui->buttonRegister->setDefault(!adminExists);
        ui->buttonLogin->setDefault(adminExists);

        if (adminExists) {
            ui->editLogin->setFocus();
        } else {
            ui->buttonRegister->setFocus();
        }

    } catch (const pqxx::unique_violation&) {

        QMessageBox::critical(this, "Ошибка", "В базе данных обнаружено несколько пользователей");

        reject();

    } catch (const pqxx::broken_connection&) {

        QMessageBox::critical(this, "Ошибка", "Не удалось подключиться к базе данных");

        reject();

    } catch (const std::exception&) {

        QMessageBox::critical(this, "Ошибка", "Не удалось проверить наличие администратора");

        reject();
    }
}
