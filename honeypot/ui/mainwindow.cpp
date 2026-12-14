#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QHeaderView>
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "DataBase.h"
#include <QTableWidgetItem>
#include <QMessageBox>
#include <QStatusBar>
#include <exception>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    QHBoxLayout *pagesLayout = new QHBoxLayout(ui->widgetPages);
    pagesLayout->setContentsMargins(0, 0, 0, 0);
    pagesLayout->setSpacing(5);

    QHeaderView *header = ui->tableAttempts->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(2, QHeaderView::Stretch);
    header->setSectionResizeMode(3, QHeaderView::Stretch);
    header->setSectionResizeMode(4, QHeaderView::Stretch);
    header->setSectionResizeMode(5, QHeaderView::Stretch);

    connect(ui->buttonRefresh, &QPushButton::clicked, this, &MainWindow::loadAttempts);
    connect(ui->buttonSearch, &QPushButton::clicked, this, &MainWindow::loadAttempts);
    connect(ui->buttonReset, &QPushButton::clicked, this, &MainWindow::resetSearch);
    connect(ui->buttonStat,&QPushButton::clicked,this,&MainWindow::showStatistics);

    // Загружаем записи при открытии окна
    loadAttempts();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::loadAttempts() {
    try {
        DataBase database;
        std::string ip = ui->lineIp->text().trimmed().toStdString();

        pages = database.getAttemptPages(ip);
        pages.current = 1;

        showPage();
    } catch (const std::exception& e) {
        statusBar()->showMessage("Ошибка загрузки журнала");
        QMessageBox::critical(this, "Ошибка", e.what());
    }
}

void MainWindow::resetSearch() {
    ui->lineIp->clear();
    loadAttempts();
}

void MainWindow::showStatistics() {
    try {
        DataBase database;
        pqxx::result result = database.getIpStat();

        if (result.empty()) {
            QMessageBox::information(this, "Статистика по IP", "Журнал пуст.");
            return;
        }

        QString text = "IP-адрес — количество попыток\n\n";
        int rows = static_cast<int>(result.size());

        for (int i = 0; i < rows; ++i) {
            QString ip = QString::fromUtf8(result[i][0].c_str());
            int count = result[i][1].as<int>();
            text += ip + " — " + QString::number(count) + "\n";
        }

        QMessageBox message(this);
        message.setWindowTitle("Статистика по IP");
        message.setIcon(QMessageBox::Information);
        message.setText(text);
        message.setStandardButtons(QMessageBox::Ok);
        message.setMinimumWidth(450);
        message.exec();
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void MainWindow::showPage() {
    try {
        DataBase database;
        pqxx::result result = database.getAttempts(pages);

        ui->tableAttempts->clearContents();

        int rows = static_cast<int>(result.size());
        ui->tableAttempts->setRowCount(rows);

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < 6; ++j) {
                QString value = QString::fromUtf8(result[i][j].c_str());
                ui->tableAttempts->setItem(i, j, new QTableWidgetItem(value));
            }
        }
        ui->labelCount->setText("Всего записей: " + QString::number(pages.total));

        showPageButtons();

        if (pages.total == 0) {
            statusBar()->showMessage("Записи не найдены");
        } else {
            statusBar()->showMessage("Страница " + QString::number(pages.current) + " из " + QString::number(pages.pageCount()));
        }
    } catch (const std::exception& e) {
        statusBar()->showMessage("Ошибка загрузки страницы");
        QMessageBox::critical(this, "Ошибка", e.what());
    }
}

void MainWindow::showPageButtons() {
    QLayout *layout = ui->widgetPages->layout();

    while (layout->count() > 0) {
        QLayoutItem *item = layout->takeAt(0);

        if (item->widget() != nullptr) {
            item->widget()->deleteLater();
        }

        delete item;
    }

    std::vector<int> numbers = pages.pageNumbers();

    for (int i = 0; i < static_cast<int>(numbers.size()); ++i) {
        int page = numbers[i];

        if (page == 0) {
            QLabel *label = new QLabel("...", ui->widgetPages);
            layout->addWidget(label);
        } else {
            QPushButton *button = new QPushButton(QString::number(page), ui->widgetPages);

            if (page == pages.current) {
                button->setEnabled(false);
            }

            connect(button, &QPushButton::clicked, this, [this, page]() {
                pages.current = page;
                showPage();
            });

            layout->addWidget(button);
        }
    }
}
