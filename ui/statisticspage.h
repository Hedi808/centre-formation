#ifndef STATISTICSPAGE_H
#define STATISTICSPAGE_H

#include <QWidget>

class QLabel;
class StatisticsChartWidget;

class StatisticsPage : public QWidget
{
    Q_OBJECT

public:
    explicit StatisticsPage(QWidget *parent = nullptr);

public slots:
    void actualiser();

private:
    void afficherIndisponible(const QString &message);

    QLabel *m_totalCoursValue = nullptr;
    QLabel *m_totalSallesValue = nullptr;
    QLabel *m_capaciteMoyenneValue = nullptr;
    QLabel *m_stagiairesMoyenneValue = nullptr;
    QLabel *m_messageLabel = nullptr;
    QLabel *m_updatedLabel = nullptr;
    StatisticsChartWidget *m_coursParNiveauChart = nullptr;
    StatisticsChartWidget *m_coursParMoisChart = nullptr;
    StatisticsChartWidget *m_sallesParTypeChart = nullptr;
    StatisticsChartWidget *m_sallesParStatutChart = nullptr;
    StatisticsChartWidget *m_utilisationSallesChart = nullptr;
};

#endif // STATISTICSPAGE_H
