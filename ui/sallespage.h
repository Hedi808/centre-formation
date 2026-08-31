#ifndef SALLESPAGE_H
#define SALLESPAGE_H

#include <QWidget>

class QItemSelection;
class QStandardItemModel;

namespace Ui {
class SallesPage;
}

class SallesPage : public QWidget
{
    Q_OBJECT

public:
    explicit SallesPage(QWidget *parent = nullptr);
    ~SallesPage() override;

signals:
    void donneesModifiees();

private slots:
    void ajouterSalle();
    void modifierSalle();
    void supprimerSalle();
    void viderFormulaire();
    void chargerSelection(const QItemSelection &selected, const QItemSelection &deselected);
    void reinitialiserFiltres();

private:
    bool actualiserTable();
    void afficherErreur(const QString &message);
    void afficherInformation(const QString &message);
    void definirEtatSelection(bool selected);

    Ui::SallesPage *ui;
    QStandardItemModel *m_model;
    qint64 m_selectedSalleId = 0;
};

#endif // SALLESPAGE_H
