#include "courspage.h"
#include "ui_courspage.h"

#include "entities/salle.h"

#include <QDate>
#include <QHeaderView>
#include <QItemSelection>
#include <QMessageBox>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QTime>

namespace {
QStandardItem *displayItem(const QVariant &value)
{
    auto *item = new QStandardItem;
    item->setData(value, Qt::DisplayRole);
    return item;
}
}
CoursPage::CoursPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CoursPage)
    , m_model(new QStandardItemModel(this))
{
    ui->setupUi(this);

    ui->niveauComboBox->addItem(tr("Débutant"), QStringLiteral("DEBUTANT"));
    ui->niveauComboBox->addItem(tr("Intermédiaire"), QStringLiteral("INTERMEDIAIRE"));
    ui->niveauComboBox->addItem(tr("Avancé"), QStringLiteral("AVANCE"));

    ui->dateDebutEdit->setDate(QDate::currentDate());
    ui->dateFinEdit->setDate(QDate::currentDate());
    ui->heureDebutEdit->setTime(QTime(9, 0));
    ui->heureFinEdit->setTime(QTime(12, 0));

    m_model->setColumnCount(10);
    m_model->setHorizontalHeaderLabels({tr("ID"),
                                        tr("Titre"),
                                        tr("Niveau"),
                                        tr("Date début"),
                                        tr("Date fin"),
                                        tr("Heure début"),
                                        tr("Heure fin"),
                                        tr("Stagiaires"),
                                        tr("Salle"),
                                        tr("Description")});
    ui->coursTableView->setModel(m_model);
    ui->coursTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->coursTableView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui->coursTableView->horizontalHeader()->setSectionResizeMode(9, QHeaderView::Stretch);

    connect(ui->ajouterButton, &QPushButton::clicked, this, &CoursPage::ajouterCours);
    connect(ui->modifierButton, &QPushButton::clicked, this, &CoursPage::modifierCours);
    connect(ui->supprimerButton, &QPushButton::clicked, this, &CoursPage::supprimerCours);
    connect(ui->viderButton, &QPushButton::clicked, this, &CoursPage::viderFormulaire);
    connect(ui->coursTableView->selectionModel(),
            &QItemSelectionModel::selectionChanged,
            this,
            &CoursPage::chargerSelection);

    definirEtatSelection(false);
    actualiserSalles();
    actualiserTable();
}

CoursPage::~CoursPage()
{
    delete ui;
}

void CoursPage::actualiserSalles()
{
    const qint64 previousSalleId = ui->salleComboBox->currentData().toLongLong();
    QList<Salle> salles;
    QString errorMessage;
    if (!Salle::chargerListe(salles, &errorMessage)) {
        ui->salleComboBox->clear();
        ui->ajouterButton->setEnabled(false);
        afficherErreur(errorMessage);
        return;
    }

    ui->salleComboBox->clear();
    for (const Salle &salle : salles) {
        ui->salleComboBox->addItem(
            tr("%1 — %2 place(s)").arg(salle.nom()).arg(salle.capacite()),
            salle.idSalle());
    }

    const int previousIndex = ui->salleComboBox->findData(previousSalleId);
    if (previousIndex >= 0) {
        ui->salleComboBox->setCurrentIndex(previousIndex);
    }

    ui->ajouterButton->setEnabled(!salles.isEmpty());
    if (salles.isEmpty()) {
        ui->messageLabel->setText(tr("Aucune salle n'est disponible dans la base."));
        ui->messageLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    }
}

void CoursPage::ajouterCours()
{
    const Cours cours = coursDepuisFormulaire();
    QString errorMessage;
    if (!cours.ajouter(&errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    actualiserTable();
    viderFormulaire();
    afficherInformation(tr("Le cours a été ajouté avec succès."));
}

void CoursPage::modifierCours()
{
    if (m_selectedCoursId <= 0) {
        afficherErreur(tr("Sélectionnez un cours dans le tableau avant de le modifier."));
        return;
    }

    const Cours cours = coursDepuisFormulaire(m_selectedCoursId);
    QString errorMessage;
    if (!cours.modifier(&errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    actualiserTable();
    viderFormulaire();
    afficherInformation(tr("Le cours a été modifié avec succès."));
}

void CoursPage::supprimerCours()
{
    if (m_selectedCoursId <= 0) {
        afficherErreur(tr("Sélectionnez un cours dans le tableau avant de le supprimer."));
        return;
    }

    const QString title = ui->titreLineEdit->text().trimmed();
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this,
        tr("Confirmer la suppression"),
        tr("Voulez-vous vraiment supprimer le cours « %1 » ?").arg(title),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    Cours cours;
    cours.setIdCours(m_selectedCoursId);

    QString errorMessage;
    if (!cours.supprimer(&errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    actualiserTable();
    viderFormulaire();
    afficherInformation(tr("Le cours a été supprimé avec succès."));
}

void CoursPage::viderFormulaire()
{
    m_selectedCoursId = 0;
    ui->titreLineEdit->clear();
    ui->descriptionTextEdit->clear();
    ui->niveauComboBox->setCurrentIndex(0);
    ui->dateDebutEdit->setDate(QDate::currentDate());
    ui->dateFinEdit->setDate(QDate::currentDate());
    ui->heureDebutEdit->setTime(QTime(9, 0));
    ui->heureFinEdit->setTime(QTime(12, 0));
    ui->stagiairesSpinBox->setValue(0);
    if (ui->salleComboBox->count() > 0) {
        ui->salleComboBox->setCurrentIndex(0);
    }
    ui->coursTableView->clearSelection();
    definirEtatSelection(false);
    ui->titreLineEdit->setFocus();
}

void CoursPage::chargerSelection(const QItemSelection &selected,
                                 const QItemSelection &deselected)
{
    Q_UNUSED(deselected)

    if (selected.indexes().isEmpty()) {
        return;
    }

    const int row = selected.indexes().constFirst().row();
    if (row < 0 || row >= m_cours.size()) {
        return;
    }

    const Cours &cours = m_cours.at(row);
    m_selectedCoursId = cours.idCours();
    ui->titreLineEdit->setText(cours.titre());
    ui->descriptionTextEdit->setPlainText(cours.description());

    const int niveauIndex = ui->niveauComboBox->findData(cours.niveau());
    if (niveauIndex >= 0) {
        ui->niveauComboBox->setCurrentIndex(niveauIndex);
    }

    ui->dateDebutEdit->setDate(cours.dateDebut());
    ui->dateFinEdit->setDate(cours.dateFin());
    ui->heureDebutEdit->setTime(cours.heureDebut());
    ui->heureFinEdit->setTime(cours.heureFin());
    ui->stagiairesSpinBox->setValue(cours.nombreStagiaires());

    int salleIndex = ui->salleComboBox->findData(cours.idSalle());
    if (salleIndex < 0) {
        actualiserSalles();
        salleIndex = ui->salleComboBox->findData(cours.idSalle());
    }
    if (salleIndex >= 0) {
        ui->salleComboBox->setCurrentIndex(salleIndex);
    }

    definirEtatSelection(true);
    ui->messageLabel->setText(tr("Cours #%1 sélectionné.").arg(m_selectedCoursId));
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #334155;"));
}

Cours CoursPage::coursDepuisFormulaire(qint64 idCours) const
{
    return Cours(idCours,
                 ui->titreLineEdit->text(),
                 ui->descriptionTextEdit->toPlainText(),
                 ui->niveauComboBox->currentData().toString(),
                 ui->dateDebutEdit->date(),
                 ui->dateFinEdit->date(),
                 ui->heureDebutEdit->time(),
                 ui->heureFinEdit->time(),
                 ui->stagiairesSpinBox->value(),
                 ui->salleComboBox->currentData().toLongLong());
}

bool CoursPage::actualiserTable()
{
    QString errorMessage;
    if (!Cours::chargerListe(m_cours, &errorMessage)) {
        afficherErreur(errorMessage);
        return false;
    }

    m_model->removeRows(0, m_model->rowCount());
    for (const Cours &cours : m_cours) {
        const int row = m_model->rowCount();
        m_model->insertRow(row);
        m_model->setItem(row, 0, displayItem(cours.idCours()));
        m_model->setItem(row, 1, displayItem(cours.titre()));
        m_model->setItem(row, 2, displayItem(cours.niveau()));
        m_model->setItem(row, 3, displayItem(cours.dateDebut().toString(QStringLiteral("dd/MM/yyyy"))));
        m_model->setItem(row, 4, displayItem(cours.dateFin().toString(QStringLiteral("dd/MM/yyyy"))));
        m_model->setItem(row, 5, displayItem(cours.heureDebut().toString(QStringLiteral("HH:mm"))));
        m_model->setItem(row, 6, displayItem(cours.heureFin().toString(QStringLiteral("HH:mm"))));
        m_model->setItem(row, 7, displayItem(cours.nombreStagiaires()));
        m_model->setItem(row, 8, displayItem(cours.salleNom()));
        m_model->setItem(row, 9, displayItem(cours.description()));
    }

    ui->messageLabel->setText(tr("%n cours chargé(s) depuis Oracle.", nullptr, m_cours.size()));
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #334155;"));
    return true;
}

void CoursPage::afficherErreur(const QString &message)
{
    ui->messageLabel->setText(message);
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    QMessageBox::warning(this, tr("Gestion des cours"), message);
}

void CoursPage::afficherInformation(const QString &message)
{
    ui->messageLabel->setText(message);
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #15803d; font-weight: 600;"));
}

void CoursPage::definirEtatSelection(bool selected)
{
    ui->modifierButton->setEnabled(selected);
    ui->supprimerButton->setEnabled(selected);
}
