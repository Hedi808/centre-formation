#include "sallespage.h"
#include "ui_sallespage.h"

#include "entities/salle.h"
#include "services/pdfservice.h"

#include <QDir>
#include <QFileDialog>
#include <QHeaderView>
#include <QItemSelection>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QStandardPaths>

#include <algorithm>

namespace {
QStandardItem *displayItem(const QVariant &value)
{
    auto *item = new QStandardItem;
    item->setData(value, Qt::DisplayRole);
    return item;
}

QString typeSalleAffiche(const QString &type)
{
    if (type == QStringLiteral("CLASSE")) {
        return QStringLiteral("Salle de classe");
    }
    if (type == QStringLiteral("INFORMATIQUE")) {
        return QStringLiteral("Salle informatique");
    }
    if (type == QStringLiteral("LABORATOIRE")) {
        return QStringLiteral("Laboratoire");
    }
    if (type == QStringLiteral("CONFERENCE")) {
        return QStringLiteral("Salle de conférence");
    }
    return type;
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

SallesPage::SallesPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SallesPage)
    , m_model(new QStandardItemModel(this))
{
    ui->setupUi(this);
    ui->titleLabel->hide();
    ui->subtitleLabel->hide();

    ui->typeComboBox->addItem(tr("Salle de classe"), QStringLiteral("CLASSE"));
    ui->typeComboBox->addItem(tr("Salle informatique"), QStringLiteral("INFORMATIQUE"));
    ui->typeComboBox->addItem(tr("Laboratoire"), QStringLiteral("LABORATOIRE"));
    ui->typeComboBox->addItem(tr("Salle de conférence"), QStringLiteral("CONFERENCE"));

    ui->statutComboBox->addItem(tr("Disponible"), QStringLiteral("AVAILABLE"));
    ui->statutComboBox->addItem(tr("En maintenance"), QStringLiteral("MAINTENANCE"));
    ui->statutComboBox->addItem(tr("Inactive"), QStringLiteral("INACTIVE"));

    ui->typeRechercheComboBox->addItem(tr("Tous les types"), QString());
    ui->typeRechercheComboBox->addItem(tr("Salle de classe"), QStringLiteral("CLASSE"));
    ui->typeRechercheComboBox->addItem(tr("Salle informatique"),
                                      QStringLiteral("INFORMATIQUE"));
    ui->typeRechercheComboBox->addItem(tr("Laboratoire"),
                                      QStringLiteral("LABORATOIRE"));
    ui->typeRechercheComboBox->addItem(tr("Salle de conférence"),
                                      QStringLiteral("CONFERENCE"));

    ui->statutRechercheComboBox->addItem(tr("Tous les statuts"), QString());
    ui->statutRechercheComboBox->addItem(tr("Disponible"), QStringLiteral("AVAILABLE"));
    ui->statutRechercheComboBox->addItem(tr("En maintenance"),
                                        QStringLiteral("MAINTENANCE"));
    ui->statutRechercheComboBox->addItem(tr("Inactive"), QStringLiteral("INACTIVE"));

    ui->triComboBox->addItem(tr("Nom"), static_cast<int>(Salle::CritereTri::Nom));
    ui->triComboBox->addItem(tr("Capacité"), static_cast<int>(Salle::CritereTri::Capacite));
    ui->triComboBox->addItem(tr("Étage"), static_cast<int>(Salle::CritereTri::Etage));
    ui->ordreTriComboBox->addItem(tr("Croissant"),
                                 static_cast<int>(Salle::OrdreTri::Croissant));
    ui->ordreTriComboBox->addItem(tr("Décroissant"),
                                 static_cast<int>(Salle::OrdreTri::Decroissant));

    m_model->setColumnCount(7);
    m_model->setHorizontalHeaderLabels({tr("ID"),
                                        tr("Nom"),
                                        tr("Capacité"),
                                        tr("Type"),
                                        tr("Étage"),
                                        tr("Équipement"),
                                        tr("Statut")});
    ui->sallesTableView->setModel(m_model);
    ui->sallesTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->sallesTableView->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    ui->sallesTableView->horizontalHeader()->setMinimumSectionSize(72);
    ui->sallesTableView->verticalHeader()->setDefaultSectionSize(34);
    ui->sallesTableView->setShowGrid(false);
    ui->sallesTableView->setWordWrap(false);
    ui->sallesTableView->setTextElideMode(Qt::ElideRight);
    ui->sallesTableView->setAccessibleName(tr("Liste des salles"));

    ui->ajouterButton->setToolTip(tr("Ajouter la salle saisie."));
    ui->modifierButton->setToolTip(tr("Enregistrer les modifications de la salle sélectionnée."));
    ui->supprimerButton->setToolTip(tr("Supprimer la salle sélectionnée."));
    ui->viderButton->setToolTip(tr("Vider le formulaire de salle."));
    ui->reinitialiserFiltresButton->setToolTip(tr("Effacer tous les filtres et rétablir le tri initial."));

    connect(ui->ajouterButton, &QPushButton::clicked, this, &SallesPage::ajouterSalle);
    connect(ui->modifierButton, &QPushButton::clicked, this, &SallesPage::modifierSalle);
    connect(ui->supprimerButton, &QPushButton::clicked, this, &SallesPage::supprimerSalle);
    connect(ui->pdfButton, &QPushButton::clicked, this, &SallesPage::genererPdf);
    connect(ui->viderButton, &QPushButton::clicked, this, &SallesPage::viderFormulaire);
    connect(ui->reinitialiserFiltresButton,
            &QPushButton::clicked,
            this,
            &SallesPage::reinitialiserFiltres);
    connect(ui->nomRechercheLineEdit,
            &QLineEdit::textChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->typeRechercheComboBox,
            &QComboBox::currentIndexChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->capaciteRechercheSpinBox,
            &QSpinBox::valueChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->statutRechercheComboBox,
            &QComboBox::currentIndexChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->triComboBox,
            &QComboBox::currentIndexChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->ordreTriComboBox,
            &QComboBox::currentIndexChanged,
            this,
            [this] { actualiserTable(); });
    connect(ui->sallesTableView->selectionModel(),
            &QItemSelectionModel::selectionChanged,
            this,
            &SallesPage::chargerSelection);

    definirEtatSelection(false);
    actualiserTable();
}

SallesPage::~SallesPage()
{
    delete ui;
}

void SallesPage::ajouterSalle()
{
    const Salle salle(0,
                      ui->nomLineEdit->text(),
                      ui->capaciteSpinBox->value(),
                      ui->typeComboBox->currentData().toString(),
                      ui->etageSpinBox->value(),
                      ui->equipementLineEdit->text(),
                      ui->statutComboBox->currentData().toString());

    QString errorMessage;
    if (!salle.ajouter(&errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    actualiserTable();
    viderFormulaire();
    emit donneesModifiees();
    afficherInformation(tr("Salle ajoutée avec succès."));
}

void SallesPage::modifierSalle()
{
    if (m_selectedSalleId <= 0) {
        afficherErreur(tr("Sélectionnez une salle dans le tableau avant de la modifier."));
        return;
    }

    const Salle salle(m_selectedSalleId,
                      ui->nomLineEdit->text(),
                      ui->capaciteSpinBox->value(),
                      ui->typeComboBox->currentData().toString(),
                      ui->etageSpinBox->value(),
                      ui->equipementLineEdit->text(),
                      ui->statutComboBox->currentData().toString());

    QString errorMessage;
    if (!salle.modifier(&errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    actualiserTable();
    viderFormulaire();
    emit donneesModifiees();
    afficherInformation(tr("Salle modifiée avec succès."));
}

void SallesPage::supprimerSalle()
{
    if (m_selectedSalleId <= 0) {
        afficherErreur(tr("Sélectionnez une salle dans le tableau avant de la supprimer."));
        return;
    }

    const QString roomName = ui->nomLineEdit->text().trimmed();
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this,
        tr("Confirmer la suppression"),
        tr("Voulez-vous vraiment supprimer la salle « %1 » ?").arg(roomName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    Salle salle;
    salle.setIdSalle(m_selectedSalleId);

    QString errorMessage;
    if (!salle.supprimer(&errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    actualiserTable();
    viderFormulaire();
    emit donneesModifiees();
    afficherInformation(tr("Salle supprimée avec succès."));
}

void SallesPage::genererPdf()
{
    if (m_selectedSalleId <= 0) {
        afficherErreur(tr("Sélectionnez une salle dans le tableau avant de générer son PDF."));
        return;
    }

    const auto selectedSalle = std::find_if(
        m_salles.cbegin(),
        m_salles.cend(),
        [this](const Salle &salle) { return salle.idSalle() == m_selectedSalleId; });
    if (selectedSalle == m_salles.cend()) {
        afficherErreur(tr("La salle sélectionnée n'est plus disponible. Actualisez la liste."));
        return;
    }

    QString documentsPath = QStandardPaths::writableLocation(
        QStandardPaths::DocumentsLocation);
    if (documentsPath.isEmpty()) {
        documentsPath = QDir::homePath();
    }
    QString filePath = QFileDialog::getSaveFileName(
        this,
        tr("Enregistrer la fiche de la salle"),
        QDir(documentsPath).filePath(PdfService::nomFichierSalle(*selectedSalle)),
        tr("Document PDF (*.pdf)"));
    if (filePath.isEmpty()) {
        return;
    }
    if (!filePath.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) {
        filePath += QStringLiteral(".pdf");
    }

    QString errorMessage;
    if (!PdfService::genererFicheSalle(*selectedSalle, filePath, &errorMessage)) {
        afficherErreur(errorMessage);
        return;
    }

    const QString message = tr("La fiche PDF de la salle a été générée :\n%1")
                                .arg(QDir::toNativeSeparators(filePath));
    afficherInformation(message);
    QMessageBox::information(this, tr("PDF généré"), message);
}

void SallesPage::viderFormulaire()
{
    m_selectedSalleId = 0;
    ui->nomLineEdit->clear();
    ui->capaciteSpinBox->setValue(20);
    ui->typeComboBox->setCurrentIndex(0);
    ui->etageSpinBox->setValue(0);
    ui->equipementLineEdit->clear();
    ui->statutComboBox->setCurrentIndex(0);
    ui->sallesTableView->clearSelection();
    definirEtatSelection(false);
    ui->nomLineEdit->setFocus();
}

void SallesPage::reinitialiserFiltres()
{
    const QSignalBlocker nameBlocker(ui->nomRechercheLineEdit);
    const QSignalBlocker typeBlocker(ui->typeRechercheComboBox);
    const QSignalBlocker capacityBlocker(ui->capaciteRechercheSpinBox);
    const QSignalBlocker statusBlocker(ui->statutRechercheComboBox);
    const QSignalBlocker sortBlocker(ui->triComboBox);
    const QSignalBlocker orderBlocker(ui->ordreTriComboBox);

    ui->nomRechercheLineEdit->clear();
    ui->typeRechercheComboBox->setCurrentIndex(0);
    ui->capaciteRechercheSpinBox->setValue(0);
    ui->statutRechercheComboBox->setCurrentIndex(0);
    ui->triComboBox->setCurrentIndex(0);
    ui->ordreTriComboBox->setCurrentIndex(0);
    actualiserTable();
}

void SallesPage::chargerSelection(const QItemSelection &selected,
                                  const QItemSelection &deselected)
{
    Q_UNUSED(deselected)

    if (selected.indexes().isEmpty()) {
        return;
    }

    const int row = selected.indexes().constFirst().row();
    if (row < 0 || row >= m_salles.size()) {
        return;
    }

    const Salle &salle = m_salles.at(row);
    m_selectedSalleId = salle.idSalle();
    ui->nomLineEdit->setText(salle.nom());
    ui->capaciteSpinBox->setValue(salle.capacite());

    const QString typeSalle = salle.typeSalle();
    const int typeIndex = ui->typeComboBox->findData(typeSalle);
    if (typeIndex >= 0) {
        ui->typeComboBox->setCurrentIndex(typeIndex);
    }

    ui->etageSpinBox->setValue(salle.etage());
    ui->equipementLineEdit->setText(salle.equipement());

    const QString statut = salle.statut();
    const int statutIndex = ui->statutComboBox->findData(statut);
    if (statutIndex >= 0) {
        ui->statutComboBox->setCurrentIndex(statutIndex);
    }

    definirEtatSelection(true);
    ui->messageLabel->setText(tr("Salle #%1 sélectionnée.").arg(m_selectedSalleId));
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #334155;"));
}

bool SallesPage::actualiserTable()
{
    Salle::Recherche recherche;
    recherche.nom = ui->nomRechercheLineEdit->text();
    recherche.typeSalle = ui->typeRechercheComboBox->currentData().toString();
    recherche.capaciteMinimale = ui->capaciteRechercheSpinBox->value();
    recherche.statut = ui->statutRechercheComboBox->currentData().toString();

    const auto critereTri = static_cast<Salle::CritereTri>(
        ui->triComboBox->currentData().toInt());
    const auto ordreTri = static_cast<Salle::OrdreTri>(
        ui->ordreTriComboBox->currentData().toInt());

    QString errorMessage;
    if (!Salle::rechercher(m_salles,
                           recherche,
                           critereTri,
                           ordreTri,
                           &errorMessage)) {
        afficherErreur(errorMessage);
        return false;
    }

    m_selectedSalleId = 0;
    definirEtatSelection(false);
    m_model->removeRows(0, m_model->rowCount());
    for (const Salle &salle : m_salles) {
        const int row = m_model->rowCount();
        m_model->insertRow(row);
        m_model->setItem(row, 0, displayItem(salle.idSalle()));
        m_model->setItem(row, 1, displayItem(salle.nom()));
        m_model->setItem(row, 2, displayItem(salle.capacite()));
        m_model->setItem(row, 3, displayItem(typeSalleAffiche(salle.typeSalle())));
        m_model->setItem(row, 4, displayItem(salle.etage()));
        m_model->setItem(row, 5, displayItem(salle.equipement()));
        m_model->setItem(row, 6, displayItem(statutSalleAffiche(salle.statut())));
    }

    ui->messageLabel->setText(tr("%n salle(s) affichée(s).", nullptr, m_salles.size()));
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #334155;"));
    return true;
}

void SallesPage::afficherErreur(const QString &message)
{
    ui->messageLabel->setText(message);
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    QMessageBox::warning(this, tr("Gestion des salles"), message);
}

void SallesPage::afficherInformation(const QString &message)
{
    ui->messageLabel->setText(message);
    ui->messageLabel->setStyleSheet(QStringLiteral("color: #15803d; font-weight: 600;"));
}

void SallesPage::definirEtatSelection(bool selected)
{
    ui->modifierButton->setEnabled(selected);
    ui->supprimerButton->setEnabled(selected);
}
