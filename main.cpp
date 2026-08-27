#include "mainwindow.h"
#include "database/databaseconnection.h"

#include <QApplication>
#include <QColor>
#include <QMessageBox>
#include <QPalette>
#include <QStyleFactory>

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

    application.setStyleSheet(QStringLiteral(
        "QWidget { color: #0f172a; }"
        "QMainWindow, QDialog, QMessageBox { background-color: #f8fafc; }"
        "QLabel, QCheckBox, QRadioButton { color: #0f172a; }"
        "QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QDoubleSpinBox, "
        "QComboBox, QDateEdit, QTimeEdit { color: #0f172a; background-color: #ffffff; "
        "selection-color: #0f172a; selection-background-color: #bfdbfe; }"
        "QLineEdit:disabled, QTextEdit:disabled, QPlainTextEdit:disabled, "
        "QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled, "
        "QDateEdit:disabled, QTimeEdit:disabled { color: #64748b; "
        "background-color: #e2e8f0; }"
        "QComboBox QAbstractItemView, QAbstractItemView { color: #0f172a; "
        "background-color: #ffffff; selection-color: #0f172a; "
        "selection-background-color: #bfdbfe; }"
        "QMenuBar, QMenu, QStatusBar { color: #0f172a; background-color: #f8fafc; }"
        "QMenu::item:selected { color: #0f172a; background-color: #bfdbfe; }"
        "QToolTip { color: #0f172a; background-color: #ffffff; "
        "border: 1px solid #94a3b8; }"
        "QCalendarWidget QWidget, QCalendarWidget QToolButton { color: #0f172a; "
        "background-color: #ffffff; }"));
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
