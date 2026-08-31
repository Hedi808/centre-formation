#ifndef COURSPAGE_H
#define COURSPAGE_H

#include "entities/cours.h"

#include <QWidget>

class QItemSelection;
class QStandardItemModel;

namespace Ui {
class CoursPage;
}

class CoursPage : public QWidget
{
    Q_OBJECT

public:
    explicit CoursPage(QWidget *parent = nullptr);
    ~CoursPage() override;

signals:
    void donneesModifiees();

public slots:
    void actualiserSalles();

private slots:
    void ajouterCours();
    void modifierCours();
    void supprimerCours();
    void viderFormulaire();
    void chargerSelection(const QItemSelection &selected, const QItemSelection &deselected);
    void reinitialiserFiltres();
    void afficherSallesAdaptees();
    void genererPdf();

private:
    Cours coursDepuisFormulaire(qint64 idCours = 0) const;
    bool actualiserTable();
    void afficherErreur(const QString &message);
    void afficherInformation(const QString &message);
    void definirEtatSelection(bool selected);

    Ui::CoursPage *ui;
    QStandardItemModel *m_model;
    QList<Cours> m_cours;
    qint64 m_selectedCoursId = 0;
};

#endif // COURSPAGE_H
