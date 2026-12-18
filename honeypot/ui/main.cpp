#include "connectionwindow.h"
#include "LoginWindow.h"
#include "mainwindow.h"

#include <QApplication>
#include <QColor>
#include <QMessageBox>
#include <QPalette>
#include <QStyleFactory>
#include <sodium.h>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Единое тёмное оформление независимо от системной темы и способа запуска.
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(45, 45, 45));
    darkPalette.setColor(QPalette::WindowText, QColor(230, 230, 230));
    darkPalette.setColor(QPalette::Base, QColor(30, 30, 30));
    darkPalette.setColor(QPalette::AlternateBase, QColor(45, 45, 45));
    darkPalette.setColor(QPalette::ToolTipBase, QColor(45, 45, 45));
    darkPalette.setColor(QPalette::ToolTipText, QColor(230, 230, 230));
    darkPalette.setColor(QPalette::Text, QColor(230, 230, 230));
    darkPalette.setColor(QPalette::PlaceholderText, QColor(150, 150, 150));
    darkPalette.setColor(QPalette::Button, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ButtonText, QColor(230, 230, 230));
    darkPalette.setColor(QPalette::BrightText, QColor(255, 85, 85));
    darkPalette.setColor(QPalette::Link, QColor(100, 160, 220));
    darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));

    darkPalette.setColor(
        QPalette::Disabled,
        QPalette::Text,
        QColor(127, 127, 127)
        );
    darkPalette.setColor(
        QPalette::Disabled,
        QPalette::WindowText,
        QColor(127, 127, 127)
        );
    darkPalette.setColor(
        QPalette::Disabled,
        QPalette::ButtonText,
        QColor(127, 127, 127)
        );

    app.setPalette(darkPalette);

    if (sodium_init() < 0) {
        QMessageBox::critical(
            nullptr,
            "Ошибка",
            "Не удалось запустить libsodium."
            );
        return 1;
    }

    // Вход администратора выполняется до загрузки профиля сервера.
    {
        LoginWindow login;
        if (login.exec() != QDialog::Accepted)
            return 0;
    }

    // Диалог владеет процессом SSH и должен существовать до завершения app.exec().
    ConnectionWindow connection;
    if (connection.exec() != QDialog::Accepted)
        return 0;

    auto db = connection.getDatabase();
    if (!db)
        return 1;

    MainWindow window(db);

    QObject::connect(
        &connection,
        &ConnectionWindow::tunnelClosed,
        &window,
        &MainWindow::connectionLost
        );

    window.show();
    return app.exec();
}
