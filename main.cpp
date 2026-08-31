#include "mainwindow.h"
#include "database/databaseconnection.h"

#include <QApplication>
#include <QColor>
#include <QFile>
#include <QMessageBox>
#include <QPalette>
#include <QStyleFactory>
#include <QDebug>

#include <cstdlib>

namespace {
void applyReadableLightTheme(QApplication &application)
{
    application.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(QStringLiteral("#f8fafc")));
    palette.setColor(QPalette::WindowText, QColor(QStringLiteral("#0f172a")));
    palette.setColor(QPalette::Base, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#f1f5f9")));
    palette.setColor(QPalette::ToolTipBase, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::ToolTipText, QColor(QStringLiteral("#0f172a")));
    palette.setColor(QPalette::Text, QColor(QStringLiteral("#0f172a")));
    palette.setColor(QPalette::Button, QColor(QStringLiteral("#e2e8f0")));
    palette.setColor(QPalette::ButtonText, QColor(QStringLiteral("#0f172a")));
    palette.setColor(QPalette::BrightText, QColor(QStringLiteral("#ffffff")));
    palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#bfdbfe")));
    palette.setColor(QPalette::HighlightedText, QColor(QStringLiteral("#0f172a")));
    palette.setColor(QPalette::PlaceholderText, QColor(QStringLiteral("#64748b")));
    palette.setColor(QPalette::Link, QColor(QStringLiteral("#1d4ed8")));
    palette.setColor(QPalette::Disabled,
                     QPalette::WindowText,
                     QColor(QStringLiteral("#64748b")));
    palette.setColor(QPalette::Disabled,
                     QPalette::Text,
                     QColor(QStringLiteral("#64748b")));
    palette.setColor(QPalette::Disabled,
                     QPalette::ButtonText,
                     QColor(QStringLiteral("#64748b")));
    palette.setColor(QPalette::Disabled,
                     QPalette::Base,
                     QColor(QStringLiteral("#e2e8f0")));
    application.setPalette(palette);

    QFile styleFile(QStringLiteral(":/styles/app.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        application.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    } else {
        qWarning() << "Impossible de charger la feuille de style centralisée."
                   << styleFile.errorString();
    }
}
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("CentreFormation"));
    QApplication::setOrganizationName(QStringLiteral("CentreFormation"));
    applyReadableLightTheme(a);

    QString databaseError;
    if (!DatabaseConnection::open(&databaseError)) {
        QMessageBox::critical(nullptr,
                              QStringLiteral("Connexion Oracle"),
                              databaseError);
        return EXIT_FAILURE;
    }

    MainWindow w;
    w.show();

    const int exitCode = QApplication::exec();
    DatabaseConnection::close();
    return exitCode;
}
