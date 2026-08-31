#ifndef STATISTICSSERVICE_H
#define STATISTICSSERVICE_H

#include <QList>
#include <QString>

class StatisticsService final
{
public:
    struct CategoryValue
    {
        QString category;
        int value = 0;
    };

    struct DashboardData
    {
        int totalCours = 0;
        int totalSalles = 0;
        double capaciteMoyenne = 0.0;
        double stagiairesMoyenne = 0.0;
        QList<CategoryValue> sallesParType;
        QList<CategoryValue> sallesParStatut;
        QList<CategoryValue> utilisationSalles;
        QList<CategoryValue> coursParNiveau;
        QList<CategoryValue> coursParMois;
    };

    StatisticsService() = delete;

    static bool charger(DashboardData &data, QString *errorMessage = nullptr);
};

#endif // STATISTICSSERVICE_H
