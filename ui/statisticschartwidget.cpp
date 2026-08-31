#include "statisticschartwidget.h"

#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QColor>
#include <QDebug>
#include <QGraphsTheme>
#include <QLabel>
#include <QPieSeries>
#include <QPieSlice>
#include <QQuickWidget>
#include <QQmlError>
#include <QStackedWidget>
#include <QValueAxis>
#include <QVariantMap>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace {
const QList<QColor> kChartColors = {
    QColor(QStringLiteral("#2563eb")),
    QColor(QStringLiteral("#16a34a")),
    QColor(QStringLiteral("#f59e0b")),
    QColor(QStringLiteral("#7c3aed")),
    QColor(QStringLiteral("#0891b2")),
    QColor(QStringLiteral("#dc2626")),
    QColor(QStringLiteral("#475569")),
    QColor(QStringLiteral("#db2777"))};
}

StatisticsChartWidget::StatisticsChartWidget(const QString &title,
                                             ChartType chartType,
                                             QWidget *parent)
    : QFrame(parent)
    , m_chartType(chartType)
{
    setObjectName(QStringLiteral("statisticsChartCard"));
    setFrameShape(QFrame::StyledPanel);
    setStyleSheet(QStringLiteral(
        "QFrame#statisticsChartCard { background: #ffffff; border: 1px solid #dbe3ee; "
        "border-radius: 10px; }"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);

    auto *titleLabel = new QLabel(title, this);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(11);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet(QStringLiteral("color: #0f172a; border: none;"));
    layout->addWidget(titleLabel);

    m_stack = new QStackedWidget(this);
    m_stack->setStyleSheet(QStringLiteral("border: none; background: #ffffff;"));
    m_stack->setMinimumHeight(265);

    m_quickWidget = new QQuickWidget(m_stack);
    m_quickWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quickWidget->setClearColor(QColor(QStringLiteral("#ffffff")));

    m_emptyLabel = new QLabel(tr("Aucune donnée disponible."), m_stack);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_emptyLabel->setStyleSheet(QStringLiteral(
        "color: #64748b; background: #f8fafc; border: 1px dashed #cbd5e1; "
        "border-radius: 8px; padding: 18px;"));

    m_stack->addWidget(m_quickWidget);
    m_stack->addWidget(m_emptyLabel);
    layout->addWidget(m_stack, 1);

    initializeGraph();
    clearData();
}

void StatisticsChartWidget::initializeGraph()
{
    auto *theme = new QGraphsTheme(m_quickWidget);
    theme->setTheme(QGraphsTheme::Theme::BlueSeries);
    theme->setColorScheme(QGraphsTheme::ColorScheme::Light);
    theme->setBackgroundColor(QColor(QStringLiteral("#ffffff")));
    theme->setPlotAreaBackgroundColor(QColor(QStringLiteral("#ffffff")));
    theme->setLabelTextColor(QColor(QStringLiteral("#0f172a")));
    theme->setLabelBackgroundColor(QColor(QStringLiteral("#ffffff")));
    theme->setLabelBackgroundVisible(true);
    theme->setLabelBorderVisible(false);
    theme->setSeriesColors(kChartColors);

    QVariantMap properties{{QStringLiteral("theme"), QVariant::fromValue(theme)}};

    if (m_chartType == ChartType::Bar) {
        m_barSeries = new QBarSeries(m_quickWidget);
        m_barSeries->setName(tr("Nombre"));
        m_barSeries->setLabelsVisible(true);
        m_barSeries->setLabelsFormat(QStringLiteral("@value"));
        m_barSeries->setLabelsPosition(QBarSeries::LabelsPosition::OutsideEnd);
        m_barSeries->setLabelsPrecision(0);
        m_barSeries->setSeriesColors({kChartColors.constFirst()});

        m_barSet = new QBarSet(tr("Nombre"), m_barSeries);
        m_barSet->setColor(kChartColors.constFirst());
        m_barSet->setBorderColor(QColor(QStringLiteral("#1d4ed8")));
        m_barSeries->append(m_barSet);

        m_categoryAxis = new QBarCategoryAxis(m_quickWidget);
        m_categoryAxis->setGridVisible(false);
        m_categoryAxis->setSubGridVisible(false);
        m_categoryAxis->setTitleText(tr("Catégorie"));

        m_valueAxis = new QValueAxis(m_quickWidget);
        m_valueAxis->setRange(0.0, 1.0);
        m_valueAxis->setTickInterval(1.0);
        m_valueAxis->setLabelDecimals(0);
        m_valueAxis->setSubGridVisible(false);
        m_valueAxis->setTitleText(tr("Nombre"));

        m_barSeries->setAxisX(m_categoryAxis);
        m_barSeries->setAxisY(m_valueAxis);
        properties.insert(QStringLiteral("seriesList"), QVariant::fromValue(m_barSeries));
        properties.insert(QStringLiteral("axisX"), QVariant::fromValue(m_categoryAxis));
        properties.insert(QStringLiteral("axisY"), QVariant::fromValue(m_valueAxis));
    } else {
        m_pieSeries = new QPieSeries(m_quickWidget);
        m_pieSeries->setName(tr("Répartition"));
        m_pieSeries->setHoleSize(0.42);
        m_pieSeries->setPieSize(0.78);
        m_pieSeries->setLabelsPosition(QPieSlice::LabelPosition::Outside);
        properties.insert(QStringLiteral("seriesList"), QVariant::fromValue(m_pieSeries));
    }

    m_quickWidget->setInitialProperties(properties);
    connect(m_quickWidget,
            &QQuickWidget::statusChanged,
            this,
            [this](QQuickWidget::Status status) {
                if (status != QQuickWidget::Error) {
                    return;
                }
                for (const QQmlError &error : m_quickWidget->errors()) {
                    qWarning().noquote() << "Qt Graphs:" << error.toString();
                }
                clearData(tr("Le graphique Qt Graphs n'a pas pu être chargé."));
            });
    m_quickWidget->loadFromModule(QStringLiteral("QtGraphs"),
                                  QStringLiteral("GraphsView"));
}

void StatisticsChartWidget::setData(const QStringList &labels,
                                    const QList<qreal> &values)
{
    const qsizetype count = std::min(labels.size(), values.size());
    if (count <= 0) {
        clearData();
        return;
    }

    const QStringList safeLabels = labels.mid(0, count);
    const QList<qreal> safeValues = values.mid(0, count);
    if (m_chartType == ChartType::Bar) {
        updateBarData(safeLabels, safeValues);
    } else {
        const qreal total = std::accumulate(safeValues.cbegin(),
                                            safeValues.cend(),
                                            0.0);
        if (total <= 0.0) {
            clearData();
            return;
        }
        updatePieData(safeLabels, safeValues);
    }
    m_stack->setCurrentWidget(m_quickWidget);
}

void StatisticsChartWidget::clearData(const QString &message)
{
    if (m_barSet) {
        m_barSet->clear();
    }
    if (m_categoryAxis) {
        m_categoryAxis->clear();
    }
    if (m_pieSeries) {
        m_pieSeries->clear();
    }
    m_emptyLabel->setText(message.isEmpty() ? tr("Aucune donnée disponible.") : message);
    m_stack->setCurrentWidget(m_emptyLabel);
}

void StatisticsChartWidget::updateBarData(const QStringList &labels,
                                          const QList<qreal> &values)
{
    m_barSet->clear();
    m_barSet->append(values);
    m_categoryAxis->setCategories(labels);

    const qreal maximumValue = *std::max_element(values.cbegin(), values.cend());
    const qreal axisMaximum = std::max(1.0, std::ceil(maximumValue * 1.25));
    const qreal tickInterval = std::max(1.0, std::ceil(axisMaximum / 5.0));
    m_valueAxis->setRange(0.0, axisMaximum);
    m_valueAxis->setTickInterval(tickInterval);
    m_categoryAxis->setLabelsAngle(labels.size() > 5 ? -28.0 : 0.0);
}

void StatisticsChartWidget::updatePieData(const QStringList &labels,
                                          const QList<qreal> &values)
{
    m_pieSeries->clear();
    for (qsizetype index = 0; index < labels.size(); ++index) {
        if (values.at(index) <= 0.0) {
            continue;
        }
        auto *slice = new QPieSlice(
            tr("%1 (%2)").arg(labels.at(index)).arg(values.at(index), 0, 'f', 0),
            values.at(index));
        slice->setColor(kChartColors.at(index % kChartColors.size()));
        slice->setBorderColor(QColor(QStringLiteral("#ffffff")));
        slice->setBorderWidth(2.0);
        slice->setLabelColor(QColor(QStringLiteral("#0f172a")));
        slice->setLabelVisible(true);
        slice->setLabelPosition(QPieSlice::LabelPosition::Outside);
        m_pieSeries->append(slice);
    }
}
