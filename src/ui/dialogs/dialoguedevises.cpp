#include "ui/dialogs/dialoguedevises.h"

#include "core/cashfloodexception.h"
#include "services/cataloguedevises.h"
#include "services/convertisseurdevises.h"
#include "ui/theme/thememanager.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QCompleter>
#include <QDoubleSpinBox>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

DialogueDevises::DialogueDevises(ConvertisseurDevises *convertisseur, QWidget *parent)
    : QDialog(parent),
      m_convertisseur(convertisseur),
      m_montant(new QDoubleSpinBox(this)),
      m_de(creerListeDevises(this)),
      m_vers(creerListeDevises(this)),
      m_resultat(new QLabel(this)),
      m_detail(new QLabel(this)),
      m_taux(new QTableWidget(this)),
      m_deviseTaux(creerListeDevises(this)),
      m_valeurTaux(new QDoubleSpinBox(this))
{
    setWindowTitle(tr("Devises et taux de change"));
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    // --- Conversion instantanee ---
    m_montant->setRange(0, 1e12);
    m_montant->setDecimals(2);
    m_montant->setGroupSeparatorShown(true);
    m_montant->setValue(10000);
    m_de->setCurrentIndex(m_de->findData(Devise::reference()));
    m_vers->setCurrentIndex(m_vers->findData(QStringLiteral("EUR")));
    auto *inversion = new QPushButton(QStringLiteral("⇄"), this);
    inversion->setToolTip(tr("Inverser les devises"));
    inversion->setFixedWidth(44);
    QFont policeResultat = m_resultat->font();
    policeResultat.setPointSize(policeResultat.pointSize() + 8);
    policeResultat.setBold(true);
    m_resultat->setFont(policeResultat);
    m_detail->setObjectName(QStringLiteral("detailIndicateur"));

    auto *ligneConversion = new QHBoxLayout();
    ligneConversion->addWidget(m_montant, 1);
    ligneConversion->addWidget(m_de, 2);
    ligneConversion->addWidget(inversion);
    ligneConversion->addWidget(m_vers, 2);
    auto *groupeConversion = new QGroupBox(tr("Convertir"), this);
    auto *dispositionConversion = new QVBoxLayout(groupeConversion);
    dispositionConversion->addLayout(ligneConversion);
    dispositionConversion->addWidget(m_resultat);
    dispositionConversion->addWidget(m_detail);

    // --- Taux connus et saisie ---
    m_taux->setColumnCount(4);
    m_taux->setHorizontalHeaderLabels(
        {tr("Devise"), tr("1 unité vaut"), tr("Mis à jour le"), tr("Origine")});
    m_taux->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_taux->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_taux->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_taux->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_taux->setSelectionMode(QAbstractItemView::SingleSelection);

    m_deviseTaux->setCurrentIndex(m_deviseTaux->findData(QStringLiteral("USD")));
    m_valeurTaux->setRange(0, 1e9);
    m_valeurTaux->setDecimals(4);
    m_valeurTaux->setSuffix(tr(" FCFA"));
    auto *enregistrer = new QPushButton(tr("Enregistrer le taux"), this);
    enregistrer->setProperty("role", QStringLiteral("principal"));

    auto *ligneTaux = new QHBoxLayout();
    ligneTaux->addWidget(new QLabel(tr("1"), this));
    ligneTaux->addWidget(m_deviseTaux, 2);
    ligneTaux->addWidget(new QLabel(QStringLiteral("="), this));
    ligneTaux->addWidget(m_valeurTaux, 1);
    ligneTaux->addWidget(enregistrer);

    auto *note = new QLabel(tr("L'application fonctionne hors ligne : saisissez le taux du jour "
                               "(banque, bureau de change). Les parités fixes du franc CFA avec "
                               "l'euro sont déjà intégrées. %1 devises disponibles.")
                                .arg(CatalogueDevises::instance().devises().size()),
                            this);
    note->setWordWrap(true);
    note->setObjectName(QStringLiteral("detailIndicateur"));

    auto *groupeTaux = new QGroupBox(tr("Taux de change"), this);
    auto *dispositionTaux = new QVBoxLayout(groupeTaux);
    dispositionTaux->addWidget(m_taux, 1);
    dispositionTaux->addLayout(ligneTaux);
    dispositionTaux->addWidget(note);

    auto *fermer = new QPushButton(tr("Fermer"), this);
    auto *basDePage = new QHBoxLayout();
    basDePage->addStretch();
    basDePage->addWidget(fermer);

    auto *disposition = new QVBoxLayout(this);
    disposition->addWidget(groupeConversion);
    disposition->addWidget(groupeTaux, 1);
    disposition->addLayout(basDePage);

    const auto changement = static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged);
    connect(m_de, changement, this, [this](int) { convertir(); });
    connect(m_vers, changement, this, [this](int) { convertir(); });
    connect(m_montant, static_cast<void (QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, [this](double) { convertir(); });
    connect(inversion, &QPushButton::clicked, this, &DialogueDevises::inverser);
    connect(m_deviseTaux, changement, this, [this](int) { proposerTauxActuel(); });
    connect(enregistrer, &QPushButton::clicked, this, &DialogueDevises::enregistrerTaux);
    connect(fermer, &QPushButton::clicked, this, &QDialog::accept);

    ThemeManager::harmoniser(this);
    remplirTableTaux();
    proposerTauxActuel();
    convertir();
    resize(640, 620);
}

QComboBox *DialogueDevises::creerListeDevises(QWidget *parent)
{
    auto *liste = new QComboBox(parent);
    for (const Devise &devise : CatalogueDevises::instance().devises()) {
        liste->addItem(devise.libelle(), devise.code());
    }
    // Recherche en tapant « dollar », « naira » ou « GHS ».
    liste->setEditable(true);
    liste->setInsertPolicy(QComboBox::NoInsert);
    liste->completer()->setCompletionMode(QCompleter::PopupCompletion);
    liste->completer()->setFilterMode(Qt::MatchContains);
    liste->completer()->setCaseSensitivity(Qt::CaseInsensitive);
    return liste;
}

void DialogueDevises::convertir()
{
    const QString de = m_de->currentData().toString();
    const QString vers = m_vers->currentData().toString();
    if (de.isEmpty() || vers.isEmpty()) {
        return;
    }
    try {
        const double resultat = m_convertisseur->convertir(m_montant->value(), de, vers);
        m_resultat->setText(ConvertisseurDevises::formater(resultat, vers));
        m_detail->setText(tr("1 %1 = %2")
                              .arg(de, ConvertisseurDevises::formater(
                                           m_convertisseur->convertir(1.0, de, vers), vers)));
    } catch (const CashfloodException &exception) {
        m_resultat->setText(QStringLiteral("—"));
        m_detail->setText(QString::fromStdString(exception.what()));
    }
}

void DialogueDevises::inverser()
{
    const int de = m_de->currentIndex();
    m_de->setCurrentIndex(m_vers->currentIndex());
    m_vers->setCurrentIndex(de);
}

void DialogueDevises::proposerTauxActuel()
{
    const QString code = m_deviseTaux->currentData().toString();
    double valeur = 0.0;
    try {
        valeur = m_convertisseur->taux(code);
    } catch (const CashfloodException &) {
        // taux illisible : le champ reste a 0, a saisir par l'utilisateur
    }
    m_valeurTaux->setValue(valeur);
    m_valeurTaux->setEnabled(!ConvertisseurDevises::estFixe(code));
}

void DialogueDevises::enregistrerTaux()
{
    const QString code = m_deviseTaux->currentData().toString();
    try {
        m_convertisseur->definirTaux(code, m_valeurTaux->value());
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Taux non enregistré"), QString::fromStdString(exception.what()));
        return;
    }
    remplirTableTaux();
    convertir();
}

void DialogueDevises::remplirTableTaux()
{
    QVector<TauxChangeRepository::Taux> liste;
    try {
        liste = m_convertisseur->tauxConnus();
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Lecture impossible"), QString::fromStdString(exception.what()));
    }
    const QLocale francais(QLocale::French);
    m_taux->setRowCount(liste.size());
    for (int ligne = 0; ligne < liste.size(); ++ligne) {
        const TauxChangeRepository::Taux &taux = liste.at(ligne);
        auto *valeur = new QTableWidgetItem(
            tr("%1 FCFA").arg(francais.toString(taux.valeur(), 'f', taux.valeur() < 10 ? 4 : 2)));
        valeur->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_taux->setItem(ligne, 0,
                        new QTableWidgetItem(CatalogueDevises::instance().devise(taux.code()).libelle()));
        m_taux->setItem(ligne, 1, valeur);
        m_taux->setItem(ligne, 2, new QTableWidgetItem(
                                      ConvertisseurDevises::estFixe(taux.code())
                                          ? QStringLiteral("—")
                                          : taux.date().toString(QStringLiteral("dd/MM/yyyy"))));
        m_taux->setItem(ligne, 3, new QTableWidgetItem(ConvertisseurDevises::estFixe(taux.code())
                                                           ? tr("Parité fixe")
                                                           : tr("Saisi")));
    }
}
