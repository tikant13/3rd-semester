#include "connectionwindow.h"
#include "ui_connectionwindow.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHostAddress>
#include <QInputDialog>
#include <QLineEdit>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>
#include <sodium.h>
#include <exception>
#include <utility>

namespace {
struct OpenResult {
    std::shared_ptr<pqxx::connection> db;
    QString error;
};

// Выполняется в рабочем потоке. Обращений к виджетам здесь нет.
OpenResult openPanel(QByteArray encodedPassword)
{
    QByteArray uri;
    uri.reserve(encodedPassword.size() + 150);
    uri += "postgresql://hp_panel:";
    uri += encodedPassword;
    uri += "@127.0.0.1:15432/honeypot?connect_timeout=5&sslmode=require";
    sodium_memzero(encodedPassword.data(), encodedPassword.size());

    std::shared_ptr<pqxx::connection> db;
    try {
        db = std::make_shared<pqxx::connection>(uri.constData());
    } catch (const std::exception &) {
        sodium_memzero(uri.data(), uri.size());
        return {nullptr, "Проверьте пароль hp_panel и доступность PostgreSQL."};
    }
    sodium_memzero(uri.data(), uri.size());

    try {
        pqxx::work tx(*db);
        tx.exec("SET statement_timeout = '10s'");
        tx.exec("SET default_transaction_read_only = on");
        tx.exec("SELECT id, time, username, ip, client FROM hp.attempts LIMIT 0");
        tx.commit();
        return {std::move(db), {}};
    } catch (const pqxx::broken_connection &) {
        return {nullptr, "При проверке журнала прервалось соединение с базой."};
    } catch (const std::exception &) {
        return {nullptr, "Проверьте таблицу hp.attempts и права чтения hp_panel."};
    }
}
} // namespace

ConnectionWindow::ConnectionWindow(QWidget *parent)
    : QDialog(parent), ui(new Ui::ConnectionWindow)
{
    ui->setupUi(this);

    const QStringList args = QCoreApplication::arguments();
    testMode = args.contains("--test-connection");
    sshOnly = args.contains("--check-ssh");
    // Обычный запуск и --check-tunnel открывают журнал через SSH.
    settings.setFallbacksEnabled(false);
    settings.beginGroup(testMode ? "TestConnection" : "Connection");
    loadSettings();
    setState(State::Idle);

    connect(ui->buttonBrowse, &QPushButton::clicked, this, &ConnectionWindow::chooseKey);
    connect(ui->buttonCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui->buttonConnect, &QPushButton::clicked, this, &ConnectionWindow::tryConnect);

    sshTimer.setSingleShot(true);
    connect(&sshTimer, &QTimer::timeout, this, [this] {
        if (state == State::Connecting) {
            timedOut = true;
            ssh.kill();
        }
    });
    connect(&ssh, &QProcess::readyReadStandardOutput,
            this, &ConnectionWindow::readSshOutput);
    connect(&ssh, &QProcess::finished, this, &ConnectionWindow::sshFinished);
    connect(&ssh, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            sshTimer.stop();
            setState(State::Idle);
            ui->labelStatus->setText("Не удалось запустить /usr/bin/ssh.");
        }
    });
}

ConnectionWindow::~ConnectionWindow()
{
    sshTimer.stop();
    ssh.disconnect(this);
    database.reset();
    if (ssh.state() != QProcess::NotRunning) {
        ssh.terminate();
        if (!ssh.waitForFinished(800)) {
            ssh.kill();
            ssh.waitForFinished(1000);
        }
    }
    delete ui;
}

void ConnectionWindow::chooseKey()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Выберите закрытый SSH-ключ", QDir::homePath() + "/.ssh");
    if (path.isEmpty())
        return;

    if (path.endsWith(".pub", Qt::CaseInsensitive)) {
        ui->labelStatus->setText("Выберите закрытый ключ без расширения .pub.");
        return;
    }
    ui->editKey->setText(path);
    ui->labelStatus->clear();
}

bool ConnectionWindow::validateFields()
{
    const QString ip = ui->editIp->text().trimmed();
    const QString user = ui->editUser->text().trimmed();
    const QFileInfo key(ui->editKey->text());
    static const QRegularExpression userPattern("^[a-zA-Z0-9_][a-zA-Z0-9_.-]*[$]?$");

    if (QHostAddress(ip).isNull() || ip.contains('%')) {
        ui->labelStatus->setText("Введите IP-адрес сервера без маски и зоны.");
        ui->editIp->setFocus();
        return false;
    }
    if (!userPattern.match(user).hasMatch()) {
        ui->labelStatus->setText("Проверьте имя пользователя SSH.");
        ui->editUser->setFocus();
        return false;
    }
    if (!key.isAbsolute() || !key.isFile() || !key.isReadable()
        || key.fileName().endsWith(".pub", Qt::CaseInsensitive)) {
        ui->labelStatus->setText("Выберите доступный закрытый SSH-ключ.");
        return false;
    }
    return true;
}

void ConnectionWindow::loadSettings()
{
    ui->editIp->setText(settings.value("ip").toString());
    ui->spinPort->setValue(settings.value("port", 22222).toInt());
    ui->editUser->setText(settings.value("user").toString());
    ui->editKey->setText(settings.value("keyPath").toString());
    ui->checkRemember->setChecked(settings.contains("ip"));
}

bool ConnectionWindow::saveSettings()
{
    if (ui->checkRemember->isChecked()) {
        settings.setValue("ip", ui->editIp->text().trimmed());
        settings.setValue("port", ui->spinPort->value());
        settings.setValue("user", ui->editUser->text().trimmed());
        settings.setValue("keyPath", ui->editKey->text());
    } else {
        settings.remove("");
    }
    settings.sync();
    return settings.status() == QSettings::NoError;
}

void ConnectionWindow::setState(State next)
{
    state = next;
    const bool idle = state == State::Idle;
    ui->editIp->setEnabled(idle);
    ui->spinPort->setEnabled(idle);
    ui->editUser->setEnabled(idle);
    ui->editKey->setEnabled(idle);
    ui->buttonBrowse->setEnabled(idle);
    ui->checkRemember->setEnabled(idle);
    ui->buttonConnect->setEnabled(idle || state == State::Ready);
    ui->buttonCancel->setText(idle || state == State::Connecting
                                  ? "Отмена" : "Отключиться");

    if (state == State::Ready || state == State::CheckingDB)
        ui->buttonConnect->setText("Открыть журнал");
    else
        ui->buttonConnect->setText(testMode || sshOnly ? "Проверить" : "Подключиться");
}

void ConnectionWindow::tryConnect()
{
    if (state == State::Ready) {
        checkServerDatabase();
        return;
    }
    if (state != State::Idle || !validateFields())
        return;

    if (testMode) {
        ui->labelStatus->setText(saveSettings() ? "Параметры проверены."
                                                : "Не удалось сохранить параметры.");
        return;
    }
    startSsh();
}

void ConnectionWindow::startSsh()
{
    ++generation;
    timedOut = false;
    QStringList args{
        "-nT", "-F", "none",
        "-o", "BatchMode=yes",
        "-o", "IdentitiesOnly=yes",
        "-o", "PreferredAuthentications=publickey",
        "-o", "StrictHostKeyChecking=yes",
        "-o", "ConnectTimeout=8",
        "-p", QString::number(ui->spinPort->value()),
        "-i", ui->editKey->text(),
        "-l", ui->editUser->text().trimmed()
    };
    if (!sshOnly) {
        args << "-N"
             << "-o" << "ExitOnForwardFailure=yes"
             << "-o" << "ServerAliveInterval=15"
             << "-o" << "ServerAliveCountMax=2"
             << "-o" << "PermitLocalCommand=yes"
             << "-o" << "LocalCommand=echo TUNNEL_OK"
             << "-L" << "127.0.0.1:15432:127.0.0.1:5432";
    }
    args << "--" << QHostAddress(ui->editIp->text().trimmed()).toString();
    if (sshOnly)
        args << "true";

    auto env = QProcessEnvironment::systemEnvironment();
    env.remove("LD_LIBRARY_PATH");
    env.insert("LC_ALL", "C");
    ssh.setProcessEnvironment(env);
    setState(State::Connecting);
    ui->labelStatus->setText("Подключаемся к серверу…");
    sshTimer.start(15000);
    ssh.start("/usr/bin/ssh", args);
}

void ConnectionWindow::readSshOutput()
{
    while (ssh.canReadLine()) {
        const QByteArray line = ssh.readLine().trimmed();
        if (sshOnly || state != State::Connecting || timedOut || line != "TUNNEL_OK")
            continue;

        sshTimer.stop();
        setState(State::Ready);
        ui->labelStatus->setText(saveSettings()
                                     ? "SSH-туннель открыт. Нажмите «Открыть журнал»."
                                     : "Туннель открыт, но параметры не удалось сохранить.");
    }
}

void ConnectionWindow::sshFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    ++generation; // Результаты фоновой проверки прежнего туннеля устарели.
    sshTimer.stop();
    const State previous = state;
    const QByteArray error = ssh.readAllStandardError();
    ssh.readAllStandardOutput();
    setState(State::Idle);

    if (previous == State::Connected) {
        database.reset();
        emit tunnelClosed();
        return;
    }
    if (previous == State::Ready || previous == State::CheckingDB) {
        ui->labelStatus->setText("Туннель закрылся. Подключитесь ещё раз.");
    } else if (timedOut) {
        ui->labelStatus->setText("Истекло время ожидания SSH.");
    } else if (sshOnly && exitCode == 0 && exitStatus == QProcess::NormalExit) {
        ui->labelStatus->setText(saveSettings() ? "SSH-подключение проверено."
                                                : "SSH работает, но настройки не сохранены.");
    } else if (error.contains("Address already in use")) {
        ui->labelStatus->setText("Порт 15432 занят. Закройте прежний туннель.");
    } else if (error.contains("Host key verification failed")
               || error.contains("REMOTE HOST IDENTIFICATION HAS CHANGED")) {
        ui->labelStatus->setText("Не удалось подтвердить ключ сервера. Проверьте его отпечаток.");
    } else if (error.contains("Permission denied")) {
        ui->labelStatus->setText("Проверьте имя пользователя SSH и закрытый ключ.");
    } else {
        ui->labelStatus->setText("Подключиться по SSH не удалось. Проверьте адрес и порт.");
    }
}

void ConnectionWindow::checkServerDatabase()
{
    const quint64 attempt = generation;
    bool ok = false;
    QString password = QInputDialog::getText(
        this, "PostgreSQL", "Пароль пользователя hp_panel",
        QLineEdit::Password, QString(), &ok);

    if (!ok || state != State::Ready || attempt != generation)
        return;
    if (password.isEmpty()) {
        ui->labelStatus->setText("Введите пароль для доступа к журналу.");
        return;
    }

    setState(State::CheckingDB);
    ui->labelStatus->setText("Проверяем доступ к журналу…");

    auto *watcher = new QFutureWatcher<OpenResult>(this);
    connect(watcher, &QFutureWatcher<OpenResult>::finished, this, [this, watcher, attempt] {
        watcher->deleteLater();
        if (attempt != generation || state != State::CheckingDB
            || ssh.state() != QProcess::Running)
            return;

        const auto result = watcher->result();
        if (!result.db) {
            setState(State::Ready);
            ui->labelStatus->setText(result.error);
            return;
        }

        database = result.db;
        setState(State::Connected);
        accept();
    });

    auto encoded = QUrl::toPercentEncoding(password);
    password.fill(QChar{});
    watcher->setFuture(QtConcurrent::run(openPanel, std::move(encoded)));
}
