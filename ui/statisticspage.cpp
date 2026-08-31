#include "statisticspage.h"

#include "services/statisticsservice.h"
#include "ui/statisticschartwidget.h"

#include <QDate>
#include <QDateTime>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <functional>

namespace {
QFrame *createKpiCard(const QString &title,
                      const QString &description,
                      QLabel **valueLabel,
                      QWidget *parent)
{
    auto *card = new QFrame(parent);
    card->setObjectName(QStringLiteral("kpiCard"));
    card->setStyleSheet(QStringLiteral(
        "QFrame#kpiCard { background: #ffffff; border: 1px solid #dbe3ee; "
        "border-radius: 10px; }"));
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 13, 16, 13);
    layout->setSpacing(3);

    auto *titleLabel = new QLabel(title, card);
    titleLabel->setStyleSheet(QStringLiteral(
        "color: #475569; border: none; font-weight: 600;"));

    *valueLabel = new QLabel(QStringLiteral("—"), card);
    QFont valueFont = (*valueLabel)->font();
    valueFont.setPointSize(21);
    valueFont.setBold(true);
    (*valueLabel)->setFont(valueFont);
    (*valueLabel)->setStyleSheet(QStringLiteral("color: #0f172a; border: none;"));

    auto *descriptionLabel = new QLabel(description, card);
    descriptionLabel->setStyleSheet(QStringLiteral(
        "color: #64748b; border: none; font-size: 9pt;"));
    descriptionLabel->setWordWrap(true);

    layout->addWidget(titleLabel);
    layout->addWidget(*valueLabel);
    layout->addWidget(descriptionLabel);
    return card;
}

QString roomTypeLabel(const QString &value)
{
    if (value == QStringLiteral("CLASSE")) {
        return QStringLiteral("Classe");
    }
    if (value == QStringLiteral("INFORMATIQUE")) {
        return QStringLiteral("Informatique");
    }
    if (value == QStringLiteral("LABORATOIRE")) {
        return QStringLiteral("Laboratoire");
    }
    if (value == QStringLiteral("CONFERENCE")) {
        return QStringLiteral("Conférence");
    }
    return value;
}

QString roomStatusLabel(const QString &value)
{
    if (value == QStringLiteral("AVAILABLE")) {
        return QStringLiteral("Disponible");
    }
    if (value == QStringLiteral("MAINTENANCE")) {
        return QStringLiteral("Maintenance");
    }
    if (value == QStringLiteral("INACTIVE")) {
        return QStringLiteral("Inactive");
    }
    return value;
}

QString courseLevelLabel(const QString &value)
{
    if (value == QStringLiteral("DEBUTANT")) {
        return QStringLiteral("Débutant");
    }
    if (value == QStringLiteral("INTERMEDIAIRE")) {
        return QStringLiteral("Intermédiaire");
    }
    if (value == QStringLiteral("AVANCE")) {
        return QStringLiteral("Avancé");
    }
    return value;
}

QString monthLabel(const QString &value)
{
    const QDate month = QDate::fromString(value + QStringLiteral("-01"),
                                          QStringLiteral("yyyy-MM-dd"));
    return month.isValid()
               ? QLocale(QLocale::French).toString(month, QStringLiteral("MMM yyyy"))
               : value;
}

void categoryLists(const QList<StatisticsService::CategoryValue> &source,
                   const std::function<QString(const QString &)> &labelMapper,
                   QStringList &labels,
                   QList<qreal> &values)
{
    labels.clear();
    values.clear();
    for (const StatisticsService::CategoryValue &item : source) {
        labels.append(labelMapper(item.category));
        values.append(item.value);
    }
}
}

StatisticsPage::StatisticsPage(QWidget *parent)
    : QWidget(parent)
{
    auto *pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setStyleSheet(QStringLiteral("QScrollArea { background: #f8fafc; }"));

    auto *content = new QWidget(scrollArea);
    content->setStyleSheet(QStringLiteral("background: #f8fafc;"));
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(22, 18, 22, 24);
    contentLayout->setSpacing(15);

    auto *headerLayout = new QHBoxLayout;
    auto *headingLayout = new QVBoxLayout;
    auto *titleLabel = new QLabel(tr("Tableau de bord statistique"), content);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet(QStringLiteral("color: #0f172a;"));
    auto *subtitleLabel = new QLabel(
        tr("Indicateurs calculés à partir des données Oracle en temps réel."), content);
    subtitleLabel->setStyleSheet(QStringLiteral("color: #64748b;"));
    headingLayout->addWidget(titleLabel);
    headingLayout->addWidget(subtitleLabel);

    auto *refreshButton = new QPushButton(tr("Actualiser"), content);
    refreshButton->setMinimumHeight(36);
    refreshButton->setStyleSheet(QStringLiteral(
        "QPushButton { color: #ffffff; background: #2563eb; border: none; "
        "border-radius: 6px; padding: 7px 18px; font-weight: 600; }"
        "QPushButton:hover { background: #1d4ed8; }"));
    connect(refreshButton, &QPushButton::clicked, this, &StatisticsPage::actualiser);

    headerLayout->addLayout(headingLayout, 1);
    headerLayout->addWidget(refreshButton, 0, Qt::AlignTop);
    contentLayout->addLayout(headerLayout);

    m_messageLabel = new QLabel(content);
    m_messageLabel->setWordWrap(true);
    m_messageLabel->hide();
    contentLayout->addWidget(m_messageLabel);

    auto *kpiLayout = new QGridLayout;
    kpiLayout->setHorizontalSpacing(12);
    kpiLayout->setVerticalSpacing(12);
    kpiLayout->addWidget(createKpiCard(tr("Total cours"),
                                       tr("Cours enregistrés"),
                                       &m_totalCoursValue,
                                       content),
                         0,
                         0);
    kpiLayout->addWidget(createKpiCard(tr("Total salles"),
                                       tr("Salles enregistrées"),
                                       &m_totalSallesValue,
                                       content),
                         0,
                         1);
    kpiLayout->addWidget(createKpiCard(tr("Capacité moyenne"),
                                       tr("Places par salle"),
                                       &m_capaciteMoyenneValue,
                                       content),
                         0,
                         2);
    kpiLayout->addWidget(createKpiCard(tr("Moyenne stagiaires"),
                                       tr("Stagiaires par cours"),
                                       &m_stagiairesMoyenneValue,
                                       content),
                         0,
                         3);
    for (int column = 0; column < 4; ++column) {
        kpiLayout->setColumnStretch(column, 1);
    }
    contentLayout->addLayout(kpiLayout);

    auto *chartsLayout = new QGridLayout;
    chartsLayout->setHorizontalSpacing(14);
    chartsLayout->setVerticalSpacing(14);
    m_coursParNiveauChart = new StatisticsChartWidget(
        tr("Cours par niveau"), StatisticsChartWidget::ChartType::Bar, content);
    m_sallesParTypeChart = new StatisticsChartWidget(
        tr("Salles par type"), StatisticsChartWidget::ChartType::Bar, content);
    m_coursParMoisChart = new StatisticsChartWidget(
        tr("Cours par mois"), StatisticsChartWidget::ChartType::Bar, content);
    m_sallesParStatutChart = new StatisticsChartWidget(
        tr("Salles par statut"), StatisticsChartWidget::ChartType::Donut, content);
    m_utilisationSallesChart = new StatisticsChartWidget(
        tr("Utilisation des salles — nombre de cours"),
        StatisticsChartWidget::ChartType::Bar,
        content);

    chartsLayout->addWidget(m_coursParNiveauChart, 0, 0);
    chartsLayout->addWidget(m_sallesParTypeChart, 0, 1);
    chartsLayout->addWidget(m_coursParMoisChart, 1, 0);
    chartsLayout->addWidget(m_sallesParStatutChart, 1, 1);
    chartsLayout->addWidget(m_utilisationSallesChart, 2, 0, 1, 2);
    chartsLayout->setColumnStretch(0, 1);
    chartsLayout->setColumnStretch(1, 1);
    contentLayout->addLayout(chartsLayout);

    m_updatedLabel = new QLabel(content);
    m_updatedLabel->setAlignment(Qt::AlignRight);
    m_updatedLabel->setStyleSheet(QStringLiteral("color: #64748b; font-size: 9pt;"));
    contentLayout->addWidget(m_updatedLabel);

    scrollArea->setWidget(content);
    pageLayout->addWidget(scrollArea);
    actualiser();
}

void StatisticsPage::actualiser()
{
    StatisticsService::DashboardData data;
    QString errorMessage;
    if (!StatisticsService::charger(data, &errorMessage)) {
        afficherIndisponible(errorMessage);
        return;
    }

    const QLocale french(QLocale::French);
    m_totalCoursValue->setText(french.toString(data.totalCours));
    m_totalSallesValue->setText(french.toString(data.totalSalles));
    m_capaciteMoyenneValue->setText(
        tr("%1 places").arg(french.toString(data.capaciteMoyenne, 'f', 1)));
    m_stagiairesMoyenneValue->setText(
        tr("%1 stagiaires").arg(french.toString(data.stagiairesMoyenne, 'f', 1)));

    QStringList labels;
    QList<qreal> values;
    categoryLists(data.coursParNiveau, courseLevelLabel, labels, values);
    m_coursParNiveauChart->setData(labels, values);
    categoryLists(data.sallesParType, roomTypeLabel, labels, values);
    m_sallesParTypeChart->setData(labels, values);
    categoryLists(data.sallesParStatut, roomStatusLabel, labels, values);
    m_sallesParStatutChart->setData(labels, values);
    categoryLists(data.coursParMois, monthLabel, labels, values);
    m_coursParMoisChart->setData(labels, values);
    categoryLists(data.utilisationSalles,
                  [](const QString &value) { return value; },
                  labels,
                  values);
    m_utilisationSallesChart->setData(labels, values);

    m_messageLabel->hide();
    m_updatedLabel->setText(
        tr("Dernière mise à jour : %1")
            .arg(french.toString(QDateTime::currentDateTime(),
                                 QStringLiteral("dd/MM/yyyy HH:mm:ss"))));
}

void StatisticsPage::afficherIndisponible(const QString &message)
{
    m_totalCoursValue->setText(QStringLiteral("—"));
    m_totalSallesValue->setText(QStringLiteral("—"));
    m_capaciteMoyenneValue->setText(QStringLiteral("—"));
    m_stagiairesMoyenneValue->setText(QStringLiteral("—"));
    m_coursParNiveauChart->clearData(message);
    m_coursParMoisChart->clearData(message);
    m_sallesParTypeChart->clearData(message);
    m_sallesParStatutChart->clearData(message);
    m_utilisationSallesChart->clearData(message);
    m_messageLabel->setText(message);
    m_messageLabel->setStyleSheet(QStringLiteral(
        "color: #991b1b; background: #fee2e2; border: 1px solid #fecaca; "
        "border-radius: 6px; padding: 10px; font-weight: 600;"));
    m_messageLabel->show();
    m_updatedLabel->clear();
}
