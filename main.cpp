#include "mainwindow.h"
#include "database/databaseconnection.h"

#include <QApplication>
#include <QMessageBox>

#include <cstdlib>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("CentreFormation"));
    QApplication::setOrganizationName(QStringLiteral("CentreFormation"));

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
