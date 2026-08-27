#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "ui/sallespage.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->centralLayout->addWidget(new SallesPage(ui->centralwidget));
}

MainWindow::~MainWindow()
{
    delete ui;
}
