#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "database/databaseconnection.h"
#include "ui/courspage.h"
#include "ui/sallespage.h"
#include "ui/statisticspage.h"

#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

namespace {
QPushButton *createNavigationButton(const QString &text,
                                    const QKeySequence &shortcut,
                                    QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setProperty("nav", true);
    button->setCheckable(true);
    button->setAutoExclusive(true);
    button->setShortcut(shortcut);
    button->setToolTip(QStringLiteral("%1 (%2)")
                           .arg(text, shortcut.toString(QKeySequence::NativeText)));
    return button;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    ui->menubar->hide();
    setMinimumSize(1100, 700);

    auto *appRoot = new QWidget(ui->centralwidget);
    appRoot->setObjectName(QStringLiteral("appRoot"));
    auto *rootLayout = new QHBoxLayout(appRoot);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *sidebar = new QFrame(appRoot);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(218);
    auto *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(18, 24, 18, 18);
    sidebarLayout->setSpacing(8);

    auto *brandTitle = new QLabel(tr("CentreFormation"), sidebar);
    brandTitle->setObjectName(QStringLiteral("brandTitle"));
    auto *brandSubtitle = new QLabel(tr("Gestion du centre"), sidebar);
    brandSubtitle->setObjectName(QStringLiteral("brandSubtitle"));
    sidebarLayout->addWidget(brandTitle);
    sidebarLayout->addWidget(brandSubtitle);
    sidebarLayout->addSpacing(22);

    auto *dashboardButton = createNavigationButton(
        tr("Tableau de bord"), QKeySequence(QStringLiteral("Alt+1")), sidebar);
    auto *coursButton = createNavigationButton(
        tr("Cours"), QKeySequence(QStringLiteral("Alt+2")), sidebar);
    auto *sallesButton = createNavigationButton(
        tr("Salles"), QKeySequence(QStringLiteral("Alt+3")), sidebar);
    sidebarLayout->addWidget(dashboardButton);
    sidebarLayout->addWidget(coursButton);
    sidebarLayout->addWidget(sallesButton);
    sidebarLayout->addStretch(1);

    auto *connectionStatus = new QLabel(sidebar);
    connectionStatus->setObjectName(QStringLiteral("connectionStatus"));
    connectionStatus->setWordWrap(true);
    connectionStatus->setText(DatabaseConnection::isOpen()
                                  ? tr("Base de données : Connectée")
                                  : tr("Base de données : Déconnectée"));
    sidebarLayout->addWidget(connectionStatus);

    auto *quitButton = new QPushButton(tr("Quitter"), sidebar);
    quitButton->setObjectName(QStringLiteral("quitButton"));
    quitButton->setShortcut(QKeySequence::Quit);
    quitButton->setToolTip(tr("Fermer l'application (%1)")
                               .arg(QKeySequence(QKeySequence::Quit)
                                        .toString(QKeySequence::NativeText)));
    sidebarLayout->addWidget(quitButton);

    auto *contentArea = new QWidget(appRoot);
    auto *contentLayout = new QVBoxLayout(contentArea);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    auto *topBar = new QFrame(contentArea);
    topBar->setObjectName(QStringLiteral("topBar"));
    auto *topBarLayout = new QVBoxLayout(topBar);
    topBarLayout->setContentsMargins(24, 13, 24, 12);
    topBarLayout->setSpacing(2);
    auto *currentSectionTitle = new QLabel(tr("Tableau de bord"), topBar);
    currentSectionTitle->setObjectName(QStringLiteral("currentSectionTitle"));
    auto *sectionContext = new QLabel(
        tr("Vue d'ensemble des cours et des salles"), topBar);
    sectionContext->setObjectName(QStringLiteral("sectionContext"));
    topBarLayout->addWidget(currentSectionTitle);
    topBarLayout->addWidget(sectionContext);

    auto *stack = new QStackedWidget(contentArea);
    auto *statisticsPage = new StatisticsPage(stack);
    auto *coursPage = new CoursPage(stack);
    auto *sallesPage = new SallesPage(stack);
    stack->addWidget(statisticsPage);
    stack->addWidget(coursPage);
    stack->addWidget(sallesPage);

    contentLayout->addWidget(topBar);
    contentLayout->addWidget(stack, 1);
    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(contentArea, 1);
    ui->centralLayout->addWidget(appRoot);

    connect(dashboardButton, &QPushButton::clicked, stack,
            [stack] { stack->setCurrentIndex(0); });
    connect(coursButton, &QPushButton::clicked, stack,
            [stack] { stack->setCurrentIndex(1); });
    connect(sallesButton, &QPushButton::clicked, stack,
            [stack] { stack->setCurrentIndex(2); });
    connect(quitButton, &QPushButton::clicked, qApp, &QApplication::quit);

    connect(sallesPage,
            &SallesPage::donneesModifiees,
            statisticsPage,
            &StatisticsPage::actualiser);
    connect(coursPage,
            &CoursPage::donneesModifiees,
            statisticsPage,
            &StatisticsPage::actualiser);
    connect(sallesPage,
            &SallesPage::donneesModifiees,
            coursPage,
            &CoursPage::actualiserSalles);

    connect(stack, &QStackedWidget::currentChanged, this,
            [stack, coursPage, statisticsPage, currentSectionTitle, sectionContext](int index) {
                if (stack->widget(index) == statisticsPage) {
                    currentSectionTitle->setText(tr("Tableau de bord"));
                    sectionContext->setText(
                        tr("Vue d'ensemble des cours et des salles"));
                    statisticsPage->actualiser();
                } else if (stack->widget(index) == coursPage) {
                    currentSectionTitle->setText(tr("Gestion des cours"));
                    sectionContext->setText(
                        tr("Planification, affectation et suivi des formations"));
                    coursPage->actualiserSalles();
                } else {
                    currentSectionTitle->setText(tr("Gestion des salles"));
                    sectionContext->setText(
                        tr("Capacité, disponibilité et équipements"));
                }
            });

    dashboardButton->setChecked(true);
    stack->setCurrentWidget(statisticsPage);
    statusBar()->showMessage(tr("Prêt - Connexion Oracle active"));
}

MainWindow::~MainWindow()
{
    delete ui;
}
