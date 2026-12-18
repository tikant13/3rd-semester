#ifndef CONNECTIONWINDOW_H
#define CONNECTIONWINDOW_H

#include <pqxx/pqxx>
#include <memory>
#include <QDialog>
#include <QProcess>
#include <QSettings>
#include <QTimer>

namespace Ui { class ConnectionWindow; }

class ConnectionWindow : public QDialog
{
    Q_OBJECT

public:
    explicit ConnectionWindow(QWidget *parent = nullptr);
    ~ConnectionWindow() override;

    std::shared_ptr<pqxx::connection> getDatabase() const
    {
        return database;
    }

signals:
    void tunnelClosed();

private:
    enum class State { Idle, Connecting, Ready, CheckingDB, Connected };

    Ui::ConnectionWindow *ui;
    std::shared_ptr<pqxx::connection> database;
    QSettings settings{"Kolmakov", "SSH-Honeypot"};
    QProcess ssh;
    QTimer sshTimer;
    State state = State::Idle;
    bool testMode = false;
    bool sshOnly = false;
    bool timedOut = false;
    quint64 generation = 0;

    void chooseKey();
    bool validateFields();
    void loadSettings();
    bool saveSettings();
    void setState(State next);
    void tryConnect();
    void startSsh();
    void readSshOutput();
    void sshFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void checkServerDatabase();
};

#endif // CONNECTIONWINDOW_H
