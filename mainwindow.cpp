#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "ui/courspage.h"
#include "ui/sallespage.h"

#include <QTabWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    auto *tabs = new QTabWidget(ui->centralwidget);
    tabs->setDocumentMode(true);
    tabs->setStyleSheet(QStringLiteral(
        "QTabWidget::pane { border: 1px solid #cbd5e1; background: #ffffff; }"
        "QTabBar::tab { color: #334155; background: #e2e8f0; padding: 10px 24px; }"
        "QTabBar::tab:selected { color: #0f172a; background: #ffffff; font-weight: 600; }"
        "QTabBar::tab:hover:!selected { background: #cbd5e1; }"));

    auto *sallesPage = new SallesPage(tabs);
    auto *coursPage = new CoursPage(tabs);
    tabs->addTab(sallesPage, tr("Salles"));
    tabs->addTab(coursPage, tr("Cours"));

    connect(tabs, &QTabWidget::currentChanged, this,
            [tabs, coursPage](int index) {
                if (tabs->widget(index) == coursPage) {
                    coursPage->actualiserSalles();
                }
            });

    ui->centralLayout->addWidget(tabs);
}

MainWindow::~MainWindow()
{
    delete ui;
}
