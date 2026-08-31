#include "courspage.h"
#include "ui_courspage.h"

#include "entities/salle.h"
#include "services/pdfservice.h"

#include <QDate>
#include <QDir>
#include <QFileDialog>
#include <QHeaderView>
#include <QItemSelection>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTime>

#include <algorithm>

namespace {
QStandardItem *displayItem(const QVariant &value)
{
    auto *item = new QStandardItem;
    item->setData(value, Qt::DisplayRole);
    return item;
}

QString niveauAffiche(const QString &niveau)
{
    if (niveau == QStringLiteral("DEBUTANT")) {
        return QStringLiteral("Débutant");
    }
    if (niveau == QStringLiteral("INTERMEDIAIRE")) {
        return QStringLiteral("Intermédiaire");
    }
    if (niveau == QStringLiteral("AVANCE")) {
        return QStringLiteral("Avancé");
    }
    return niveau;
}

QString statutSalleAffiche(const QString &statut)
{
    if (statut == QStringLiteral("AVAILABLE")) {
        return QStringLiteral("Disponible");
    }
    if (statut == QStringLiteral("MAINTENANCE")) {
        return QStringLiteral("Maintenance");
    }
    if (statut == QStringLiteral("INACTIVE")) {
        return QStringLiteral("Inactive");
    }
    return statut;
}
}
CoursPage::CoursPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::CoursPage)
    , m_model(new QStandardItemModel(this))
{
    ui->setupUi(this);
    ui->titleLabel->hide();
    ui->subtitleLabel->hide();

    ui->niveauComboBox->addItem(tr("Débutant"), QStringLiteral("DEBUTANT"));
    ui->niveauComboBox->addItem(tr("Intermédiaire"), QStringLiteral("INTERMEDIAIRE"));
    ui->niveauComboBox->addItem(tr("Avancé"), QStringLiteral("AVANCE"));

    ui->niveauRechercheComboBox->addItem(tr("Tous les niveaux"), QString());
    ui->niveauRechercheComboBox->addItem(tr("Débutant"), QStringLiteral("DEBUTANT"));
    ui->niveauRechercheComboBox->addItem(tr("Intermédiaire"),
                                         QStringLiteral("INTERMEDIAIRE"));
    ui->niveauRechercheComboBox->addItem(tr("Avancé"), QStringLiteral("AVANCE"));

    ui->triComboBox->addItem(tr("Titre"), static_cast<int>(Cours::CritereTri::Titre));
    ui->triComboBox->addItem(tr("Date de début"),
                            static_cast<int>(Cours::CritereTri::DateDebut));
    ui->triComboBox->addItem(tr("Nombre de stagiaires"),
                            static_cast<int>(Cours::CritereTri::NombreStagiaires));
    ui->ordreTriComboBox->addItem(tr("Croissant"),
                                 static_cast<int>(Cours::OrdreTri::Croissant));
    ui->ordreTriComboBox->addItem(tr("Décroissant"),
                                 static_cast<int>(Cours::OrdreTri::Decroissant));

    ui->dateDebutEdit->setDate(QDate::currentDate());
    ui->dateFinEdit->setDate(QDate::currentDate());
    ui->heureDebutEdit->setTime(QTime(9, 0));
    ui->heureFinEdit->setTime(QTime(12, 0));
    ui->dateRechercheEdit->setDate(QDate::currentDate());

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
    ui->coursTableView->horizontalHeader()->setMinimumSectionSize(72);
    ui->coursTableView->verticalHeader()->setDefaultSectionSize(34);
    ui->coursTableView->setShowGrid(false);
    ui->coursTableView->setWordWrap(false);
    ui->coursTableView->setTextElideMode(Qt::ElideRight);
    ui->coursTableView->setAccessibleName(tr("Liste des cours"));

    ui->ajouterButton->setToolTip(tr("Ajouter le cours saisi."));
    ui->modifierButton->setToolTip(tr("Enregistrer les modifications du cours sélectionné."));
    ui->supprimerButton->setToolTip(tr("Supprimer le cours sélectionné."));
    ui->viderButton->setToolTip(tr("Vider le formulaire de cours."));
    ui->reinitialiserFiltresButton->setToolTip(tr("Effacer tous les filtres et rétablir le tri initial."));
    ui->toutesSallesButton->setToolTip(tr("Afficher de nouveau toutes les salles."));

    connect(ui->ajouterButton, &QPushButton::clicked, this, &CoursPage::ajouterCours);
    connect(ui->modifierButton, &QPushButton::clicked, this, &CoursPage::modifierCours);
    connect(ui->supprimerButton, &QPushButton::clicked, this, &CoursPage::supprimerCours);
    connect(ui->pdfButton, &QPushButton::clicked, this, &CoursPage::genererPdf);
    connect(ui->viderButton, &QPushButton::clicked, this, &CoursPage::viderFormulaire);
    connect(ui->sallesAdapteesButton,
            &QPushButton::clicked,
            this,
            &CoursPage::afficherSallesAdaptees);
    connect(ui->toutesSallesButton,
            &QPushButton::clicked,
            this,
            &CoursPage::actualiserSalles);
    connect(ui->reinitialiserFiltresButton,
            &QPushButton::clicked,
            this,
            &CoursPage::reinitialiserFiltres);
    connect(ui->titreRechercheLineEdit,
            &QLineEdit::textChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->niveauRechercheComboBox,
            &QComboBox::currentIndexChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->salleRechercheComboBox,
            &QComboBox::currentIndexChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->dateRechercheCheckBox,
            &QCheckBox::toggled,
            ui->dateRechercheEdit,
            &QDateEdit::setEnabled);
    connect(ui->dateRechercheCheckBox,
            &QCheckBox::toggled,
            this,
            [this] { actualiserTable(); });
    connect(ui->dateRechercheEdit,
            &QDateEdit::dateChanged,
            this,
            [this] {
                if (ui->dateRechercheCheckBox->isChecked()) {
                    actualiserTable();
                }
            });
    connect(ui->triComboBox,
            &QComboBox::currentIndexChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->ordreTriComboBox,
            &QComboBox::currentIndexChanged,
            this,
            [this] { actualiserTable(); });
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
    const qint64 previousFilterSalleId =
        ui->salleRechercheComboBox->currentData().toLongLong();
    QList<Salle> salles;
    QString errorMessage;
    if (!Salle::chargerListe(salles, &errorMessage)) {
        ui->salleComboBox->clear();
        ui->salleRechercheComboBox->clear();
        ui->ajouterButton->setEnabled(false);
        afficherErreur(errorMessage);
        return;
    }

    const QSignalBlocker salleBlocker(ui->salleComboBox);
    const QSignalBlocker filterBlocker(ui->salleRechercheComboBox);
    ui->salleComboBox->clear();
    ui->salleRechercheComboBox->clear();
    ui->salleRechercheComboBox->addItem(tr("Toutes les salles"), qint64(0));

    int firstAvailableIndex = -1;
    for (const Salle &salle : salles) {
        ui->salleComboBox->addItem(
            tr("%1 — %2 place(s) — %3")
                .arg(salle.nom())
                .arg(salle.capacite())
                .arg(statutSalleAffiche(salle.statut())),
            salle.idSalle());
        ui->salleRechercheComboBox->addItem(salle.nom(), salle.idSalle());
        if (firstAvailableIndex < 0 && salle.statut() == QStringLiteral("AVAILABLE")) {
            firstAvailableIndex = ui->salleComboBox->count() - 1;
        }
    }

    const int previousIndex = ui->salleComboBox->findData(previousSalleId);
    if (previousIndex >= 0) {
        ui->salleComboBox->setCurrentIndex(previousIndex);
    } else if (firstAvailableIndex >= 0) {
        ui->salleComboBox->setCurrentIndex(firstAvailableIndex);
    }

    const int previousFilterIndex =
        ui->salleRechercheComboBox->findData(previousFilterSalleId);
    if (previousFilterIndex >= 0) {
        ui->salleRechercheComboBox->setCurrentIndex(previousFilterIndex);
    }

    ui->ajouterButton->setEnabled(firstAvailableIndex >= 0);
    if (firstAvailableIndex < 0) {
        ui->messageLabel->setText(tr("Aucune salle disponible ne peut recevoir un cours."));
        ui->messageLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    }
}

void CoursPage::afficherSallesAdaptees()
{
    const Cours cours = coursDepuisFormulaire(m_selectedCoursId);
    QList<Salle> salles;
    QString errorMessage;
    if (!cours.chargerSallesAdaptees(salles, &errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    const qint64 previousSalleId = ui->salleComboBox->currentData().toLongLong();
    const QSignalBlocker blocker(ui->salleComboBox);
    ui->salleComboBox->clear();
    for (const Salle &salle : salles) {
        ui->salleComboBox->addItem(
            tr("%1 — %2 place(s) — Disponible")
                .arg(salle.nom())
                .arg(salle.capacite()),
            salle.idSalle());
    }

    const int previousIndex = ui->salleComboBox->findData(previousSalleId);
    if (previousIndex >= 0) {
        ui->salleComboBox->setCurrentIndex(previousIndex);
    }

    ui->ajouterButton->setEnabled(!salles.isEmpty());
    if (salles.isEmpty()) {
        ui->messageLabel->setText(
            tr("Aucune salle disponible, assez grande et libre pour ce créneau."));
        ui->messageLabel->setStyleSheet(
            QStringLiteral("color: #b45309; font-weight: 600;"));
        return;
    }

    ui->messageLabel->setText(
        tr("%n salle(s) adaptée(s) trouvée(s).", nullptr, salles.size()));
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #15803d; font-weight: 600;"));
}

void CoursPage::reinitialiserFiltres()
{
    const QSignalBlocker titleBlocker(ui->titreRechercheLineEdit);
    const QSignalBlocker levelBlocker(ui->niveauRechercheComboBox);
    const QSignalBlocker roomBlocker(ui->salleRechercheComboBox);
    const QSignalBlocker dateCheckBlocker(ui->dateRechercheCheckBox);
    const QSignalBlocker dateBlocker(ui->dateRechercheEdit);
    const QSignalBlocker sortBlocker(ui->triComboBox);
    const QSignalBlocker orderBlocker(ui->ordreTriComboBox);

    ui->titreRechercheLineEdit->clear();
    ui->niveauRechercheComboBox->setCurrentIndex(0);
    ui->salleRechercheComboBox->setCurrentIndex(0);
    ui->dateRechercheCheckBox->setChecked(false);
    ui->dateRechercheEdit->setEnabled(false);
    ui->dateRechercheEdit->setDate(QDate::currentDate());
    ui->triComboBox->setCurrentIndex(0);
    ui->ordreTriComboBox->setCurrentIndex(0);
    actualiserTable();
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
    emit donneesModifiees();
    afficherInformation(tr("Cours ajouté avec succès."));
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
    emit donneesModifiees();
    afficherInformation(tr("Cours modifié avec succès."));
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
    emit donneesModifiees();
    afficherInformation(tr("Cours supprimé avec succès."));
}

void CoursPage::genererPdf()
{
    if (m_selectedCoursId <= 0) {
        afficherErreur(tr("Sélectionnez un cours dans le tableau avant de générer son PDF."));
        return;
    }

    const auto selectedCours = std::find_if(
        m_cours.cbegin(),
        m_cours.cend(),
        [this](const Cours &cours) { return cours.idCours() == m_selectedCoursId; });
    if (selectedCours == m_cours.cend()) {
        afficherErreur(tr("Le cours sélectionné n'est plus disponible. Actualisez la liste."));
        return;
    }

    QString documentsPath = QStandardPaths::writableLocation(
        QStandardPaths::DocumentsLocation);
    if (documentsPath.isEmpty()) {
        documentsPath = QDir::homePath();
    }
    QString filePath = QFileDialog::getSaveFileName(
        this,
        tr("Enregistrer la fiche du cours"),
        QDir(documentsPath).filePath(PdfService::nomFichierCours(*selectedCours)),
        tr("Document PDF (*.pdf)"));
    if (filePath.isEmpty()) {
        return;
    }
    if (!filePath.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) {
        filePath += QStringLiteral(".pdf");
    }

    QString errorMessage;
    if (!PdfService::genererFicheCours(*selectedCours, filePath, &errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    const QString message = tr("La fiche PDF du cours a été générée :\n%1")
                                .arg(QDir::toNativeSeparators(filePath));
    afficherInformation(message);
    QMessageBox::information(this, tr("PDF généré"), message);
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
    actualiserSalles();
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
    Cours::Recherche recherche;
    recherche.titre = ui->titreRechercheLineEdit->text();
    recherche.niveau = ui->niveauRechercheComboBox->currentData().toString();
    recherche.idSalle = ui->salleRechercheComboBox->currentData().toLongLong();
    recherche.filtrerParDate = ui->dateRechercheCheckBox->isChecked();
    recherche.date = ui->dateRechercheEdit->date();

    const auto critereTri = static_cast<Cours::CritereTri>(
        ui->triComboBox->currentData().toInt());
    const auto ordreTri = static_cast<Cours::OrdreTri>(
        ui->ordreTriComboBox->currentData().toInt());

    QString errorMessage;
    if (!Cours::rechercher(m_cours,
                           recherche,
                           critereTri,
                           ordreTri,
                           &errorMessage)) {
        afficherErreur(errorMessage);
        return false;
    }

    m_selectedCoursId = 0;
    definirEtatSelection(false);
    m_model->removeRows(0, m_model->rowCount());
    for (const Cours &cours : m_cours) {
        const int row = m_model->rowCount();
        m_model->insertRow(row);
        m_model->setItem(row, 0, displayItem(cours.idCours()));
        m_model->setItem(row, 1, displayItem(cours.titre()));
        m_model->setItem(row, 2, displayItem(niveauAffiche(cours.niveau())));
        m_model->setItem(row, 3, displayItem(cours.dateDebut().toString(QStringLiteral("dd/MM/yyyy"))));
        m_model->setItem(row, 4, displayItem(cours.dateFin().toString(QStringLiteral("dd/MM/yyyy"))));
        m_model->setItem(row, 5, displayItem(cours.heureDebut().toString(QStringLiteral("HH:mm"))));
        m_model->setItem(row, 6, displayItem(cours.heureFin().toString(QStringLiteral("HH:mm"))));
        m_model->setItem(row, 7, displayItem(cours.nombreStagiaires()));
        m_model->setItem(row, 8, displayItem(cours.salleNom()));
        m_model->setItem(row, 9, displayItem(cours.description()));
    }

    ui->messageLabel->setText(tr("%n cours affiché(s).", nullptr, m_cours.size()));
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
