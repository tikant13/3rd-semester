#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QFutureWatcher>
#include <QHeaderView>
#include <QHostAddress>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidgetItem>
#include <QtConcurrent/QtConcurrentRun>
#include <exception>
#include <utility>

namespace {
struct PageResult {
    AttemptPages pages;
    QList<QStringList> rows;
    QString error;
    bool lost = false;
};

QString localTime(const pqxx::field &field)
{
    const auto seconds = field.as<long long>();
    return QDateTime::fromSecsSinceEpoch(seconds).toLocalTime().toString("dd.MM.yyyy HH:mm:ss");
}

QString cellText(const pqxx::field &field)
{
    if (field.is_null())
        return QStringLiteral("—");
    return QString::fromUtf8(field.c_str()).replace('\n', ' ').replace('\r', ' ');
}

// Здесь нет виджетов. В один момент на соединении выполняется только один запрос.
PageResult fetchPage(std::shared_ptr<pqxx::connection> db, AttemptPages page,
                     bool stats, bool refresh)
{
    PageResult result;
    try {
        pqxx::work tx(*db);
        tx.exec("SET TRANSACTION ISOLATION LEVEL REPEATABLE READ, READ ONLY");

        // IP всегда передаётся параметром. Пустое поле снимает фильтр.
        const std::string source =
            " FROM hp.attempts "
            "WHERE ($1::text = '' OR ip = NULLIF($1::text, '')::inet) ";

        if (refresh) {
            const std::string count = stats ? "COUNT(DISTINCT ip)" : "COUNT(*)";
            auto info = tx.exec_params(
                "SELECT " + count + ", COALESCE(MAX(id), 0)" + source, page.ip);
            page.total = info[0][0].as<int>();
            page.maxId = info[0][1].as<int>();
            page.current = 1;
        }

        // Новые записи с большим id появятся после нажатия «Обновить».
        if (page.total > 0) {
            std::string sql;
            if (stats) {
                sql = "SELECT host(ip), COUNT(*), "
                      "floor(extract(epoch FROM MAX(time)))::bigint" + source +
                      "AND id <= $2 GROUP BY ip ORDER BY COUNT(*) DESC, ip ";
            } else {
                sql = "SELECT floor(extract(epoch FROM time))::bigint, "
                      "username, host(ip), client" + source +
                      "AND id <= $2 ORDER BY time DESC, id DESC ";
            }
            sql += "LIMIT $3 OFFSET $4";
            const auto data = tx.exec_params(
                sql, page.ip, page.maxId, AttemptPages::pageSize, page.offset());

            for (const auto &row : data) {
                QStringList cells;
                cells << QString::number(page.offset() + result.rows.size() + 1);
                if (stats) {
                    cells << cellText(row[0]) << cellText(row[1]) << localTime(row[2]);
                } else {
                    cells << localTime(row[0]) << cellText(row[1])
                    << cellText(row[2]) << cellText(row[3]);
                }
                result.rows.append(cells);
            }
        }
        tx.commit();
        result.pages = std::move(page);
    } catch (const pqxx::broken_connection &) {
        result.lost = true;
    } catch (const std::exception &) {
        result.error = "Запрос к журналу не выполнен. Проверьте права hp_panel и повторите попытку.";
    }
    return result;
}
} // namespace

MainWindow::MainWindow(std::shared_ptr<pqxx::connection> db, QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow), serverDatabase(std::move(db))
{
    ui->setupUi(this);
    ui->tableAttempts->verticalHeader()->hide();
    auto *header = ui->tableAttempts->horizontalHeader();
    header->setMinimumSectionSize(40);
    header->setSectionResizeMode(QHeaderView::Stretch);
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);

    connect(ui->buttonRefresh, &QPushButton::clicked, this, &MainWindow::loadAttempts);
    connect(ui->buttonSearch, &QPushButton::clicked, this, &MainWindow::loadAttempts);
    connect(ui->lineIp, &QLineEdit::returnPressed, this, &MainWindow::loadAttempts);
    connect(ui->buttonReset, &QPushButton::clicked, this, &MainWindow::resetSearch);
    connect(ui->buttonStat, &QPushButton::clicked, this, &MainWindow::showStatistics);
    loadAttempts();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::loadAttempts()
{
    AttemptPages requested;
    const QString text = ui->lineIp->text().trimmed();
    if (!text.isEmpty()) {
        QHostAddress ip;
        if (text.contains('%') || !ip.setAddress(text)) {
            statusBar()->showMessage("Введите адрес IPv4 или IPv6 без маски и зоны.");
            ui->lineIp->setFocus();
            return;
        }
        requested.ip = ip.toString().toStdString();
    }
    requestPage(requested, statistics, true);
}

void MainWindow::resetSearch()
{
    ui->lineIp->clear();
    loadAttempts();
}

void MainWindow::showStatistics()
{
    // Статистика учитывает фильтр, уже применённый к журналу.
    requestPage(pages, !statistics, true);
}

void MainWindow::requestPage(AttemptPages requested, bool stats, bool refresh)
{
    if (busy || disconnected)
        return;

    busy = true;
    ui->centralwidget->setEnabled(false);
    statusBar()->showMessage(stats ? "Считаем статистику…" : "Загружаем журнал…");

    auto *watcher = new QFutureWatcher<PageResult>(this);
    connect(watcher, &QFutureWatcher<PageResult>::finished, this, [this, watcher, stats] {
        watcher->deleteLater();
        if (disconnected)
            return;

        const auto result = watcher->result();
        busy = false;
        if (result.lost) {
            connectionLost();
            return;
        }

        ui->centralwidget->setEnabled(true);
        if (!result.error.isEmpty()) {
            ui->lineIp->setText(QString::fromStdString(pages.ip));
            statusBar()->showMessage(result.error);
            return;
        }

        pages = result.pages;
        statistics = stats;
        ui->lineIp->setText(QString::fromStdString(pages.ip));
        ui->labelTitl->setText(stats ? "Статистика по IP" : "Журнал попыток входа");
        ui->buttonStat->setText(stats ? "К журналу" : "Статистика по IP");
        ui->labelCount->setText((stats ? tr("IP-адресов — %1") : tr("Записей — %1"))
                                    .arg(pages.total));

        const QStringList headers = stats
                                        ? QStringList{"№", "IP-адрес", "Попыток", "Последняя попытка"}
                                        : QStringList{"№", "Время", "Логин", "IP-адрес", "SSH-клиент"};

        auto *table = ui->tableAttempts;
        table->setUpdatesEnabled(false);
        table->clearContents();
        table->setColumnCount(static_cast<int>(headers.size()));
        table->setHorizontalHeaderLabels(headers);
        table->setRowCount(static_cast<int>(result.rows.size()));

        for (int i = 0; i < table->rowCount(); ++i) {
            for (int j = 0; j < table->columnCount(); ++j)
                table->setItem(i, j, new QTableWidgetItem(result.rows.at(i).at(j)));
        }

        auto *header = table->horizontalHeader();
        header->setSectionResizeMode(QHeaderView::Stretch);
        header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        header->setSectionResizeMode(stats ? 3 : 1, QHeaderView::ResizeToContents);
        table->setUpdatesEnabled(true);
        table->scrollToTop();
        showPageButtons();

        if (pages.total == 0) {
            statusBar()->showMessage(pages.ip.empty() ? "Серверный журнал пуст."
                                                      : "По этому IP записей нет.");
        } else {
            statusBar()->showMessage(tr("Страница %1 из %2   •   Местное время")
                                         .arg(pages.current).arg(pages.pageCount()));
        }
    });
    watcher->setFuture(QtConcurrent::run(fetchPage, serverDatabase, requested, stats, refresh));
}

void MainWindow::showPageButtons()
{
    auto *layout = ui->pagesLayout;
    while (auto *item = layout->takeAt(0)) {
        if (auto *widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }

    if (pages.pageCount() < 2)
        return;

    layout->addStretch();
    for (int number : pages.pageNumbers()) {
        if (number == 0) {
            layout->addWidget(new QLabel("…", ui->widgetPages));
            continue;
        }
        auto *button = new QPushButton(QString::number(number), ui->widgetPages);
        button->setEnabled(number != pages.current);
        button->setMinimumWidth(32);
        button->setMaximumWidth(105);
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        connect(button, &QPushButton::clicked, this, [this, number] {
            auto next = pages;
            next.current = number;
            requestPage(next, statistics, false);
        });
        layout->addWidget(button);
    }
    layout->addStretch();
}

void MainWindow::connectionLost()
{
    if (disconnected)
        return;
    disconnected = true;
    ui->centralwidget->setEnabled(false);
    ui->tableAttempts->setRowCount(0);
    statusBar()->showMessage("Связь с сервером потеряна.");
    QMessageBox::warning(this, "Подключение прервано",
                         "Журнал будет закрыт. Запустите приложение и подключитесь заново.");
    close();
}
