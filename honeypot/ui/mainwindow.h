#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "AttemptPages.h"
#include <pqxx/pqxx>
#include <memory>
#include <QMainWindow>

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(std::shared_ptr<pqxx::connection> db,
                        QWidget *parent = nullptr);
    ~MainWindow() override;

    void connectionLost();

private:
    Ui::MainWindow *ui;
    std::shared_ptr<pqxx::connection> serverDatabase;
    AttemptPages pages;
    bool statistics = false;
    bool busy = false;
    bool disconnected = false;

    void loadAttempts();
    void resetSearch();
    void showStatistics();
    void requestPage(AttemptPages requested, bool stats, bool refresh);
    void showPageButtons();
};

#endif // MAINWINDOW_H
