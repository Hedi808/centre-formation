#ifndef STATISTICSCHARTWIDGET_H
#define STATISTICSCHARTWIDGET_H

#include <QFrame>
#include <QList>
#include <QStringList>

class QBarCategoryAxis;
class QBarSeries;
class QBarSet;
class QLabel;
class QPieSeries;
class QQuickWidget;
class QStackedWidget;
class QValueAxis;

class StatisticsChartWidget : public QFrame
{
public:
    enum class ChartType
    {
        Bar,
        Donut
    };

    explicit StatisticsChartWidget(const QString &title,
                                   ChartType chartType,
                                   QWidget *parent = nullptr);

    void setData(const QStringList &labels, const QList<qreal> &values);
    void clearData(const QString &message = {});

private:
    void initializeGraph();
    void updateBarData(const QStringList &labels, const QList<qreal> &values);
    void updatePieData(const QStringList &labels, const QList<qreal> &values);

    ChartType m_chartType;
    QQuickWidget *m_quickWidget = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QBarSeries *m_barSeries = nullptr;
    QBarSet *m_barSet = nullptr;
    QBarCategoryAxis *m_categoryAxis = nullptr;
    QValueAxis *m_valueAxis = nullptr;
    QPieSeries *m_pieSeries = nullptr;
};

#endif // STATISTICSCHARTWIDGET_H
