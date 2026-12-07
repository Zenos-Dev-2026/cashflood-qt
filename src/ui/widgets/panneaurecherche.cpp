#include "panneaurecherche.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <Qt>

/** @brief Construit le panneau et connecte chaque champ au signal de recherche. */
PanneauRecherche::PanneauRecherche(QWidget *parent)
    : QWidget(parent),
      m_dateDebut(new QDateEdit(this)),
      m_dateFin(new QDateEdit(this)),
      m_compte(new QComboBox(this)),
      m_categorie(new QComboBox(this)),
      m_type(new QComboBox(this)),
      m_montantMin(new QLineEdit(this)),
      m_montantMax(new QLineEdit(this)),
      m_texte(new QLineEdit(this)),
      m_actif(new QCheckBox(tr("Activer les filtres"), this))
{
    m_dateDebut->setCalendarPopup(true);
    m_dateDebut->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_dateDebut->setSpecialValueText(tr("Aucune"));
    m_dateDebut->setMinimumDate(QDate(2000, 1, 1));
    m_dateDebut->setDate(QDate(2000, 1, 1));

    m_dateFin->setCalendarPopup(true);
    m_dateFin->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_dateFin->setSpecialValueText(tr("Aucune"));
    m_dateFin->setMinimumDate(QDate(2000, 1, 1));
    m_dateFin->setDate(QDate(2000, 1, 1));

    m_compte->addItem(tr("Tous les comptes"), 0);
    m_categorie->addItem(tr("Toutes les categories"), 0);
    m_type->addItem(tr("Tous les types"), -1);
    m_type->addItem(tr("Revenus"), static_cast<int>(TypeTransaction::Revenu));
    m_type->addItem(tr("Depenses"), static_cast<int>(TypeTransaction::Depense));

    m_montantMin->setValidator(new QIntValidator(0, 2000000000, m_montantMin));
    m_montantMax->setValidator(new QIntValidator(0, 2000000000, m_montantMax));
    m_texte->setPlaceholderText(tr("Mot-cle dans le libelle"));

    auto *dates = new QHBoxLayout();
    dates->addWidget(new QLabel(tr("Du :"), this));
    dates->addWidget(m_dateDebut);
    dates->addWidget(new QLabel(tr("Au :"), this));
    dates->addWidget(m_dateFin);

    auto *formulaire = new QFormLayout();
    formulaire->addRow(dates);
    formulaire->addRow(tr("Compte :"), m_compte);
    formulaire->addRow(tr("Categorie :"), m_categorie);
    formulaire->addRow(tr("Type :"), m_type);
    formulaire->addRow(tr("Montant min :"), m_montantMin);
    formulaire->addRow(tr("Montant max :"), m_montantMax);
    formulaire->addRow(tr("Texte :"), m_texte);

    auto *boutonEffacer = new QPushButton(tr("Effacer"), this);
    connect(boutonEffacer, &QPushButton::clicked, this, &PanneauRecherche::effacer);
    connect(m_actif, &QCheckBox::toggled, this, &PanneauRecherche::emettreFiltre);

    auto *principal = new QVBoxLayout(this);
    principal->addWidget(m_actif);
    principal->addLayout(formulaire);
    principal->addWidget(boutonEffacer);

    connect(m_dateDebut, &QDateEdit::dateChanged, this, &PanneauRecherche::emettreFiltre);
    connect(m_dateFin, &QDateEdit::dateChanged, this, &PanneauRecherche::emettreFiltre);
    connect(m_compte, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, &PanneauRecherche::emettreFiltre);
    connect(m_categorie, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, &PanneauRecherche::emettreFiltre);
    connect(m_type, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, &PanneauRecherche::emettreFiltre);
    connect(m_montantMin, &QLineEdit::textChanged, this, &PanneauRecherche::emettreFiltre);
    connect(m_montantMax, &QLineEdit::textChanged, this, &PanneauRecherche::emettreFiltre);
    connect(m_texte, &QLineEdit::textChanged, this, &PanneauRecherche::emettreFiltre);
}

FiltreTransaction PanneauRecherche::filtre() const
{
    FiltreTransaction resultat;
    if (!m_actif->isChecked()) {
        return resultat;
    }

    const QDate debutMinimum = m_dateDebut->minimumDate();
    if (m_dateDebut->date() > debutMinimum) {
        resultat.setDateDebut(m_dateDebut->date());
    }
    if (m_dateFin->date() > debutMinimum) {
        resultat.setDateFin(m_dateFin->date());
    }
    if (m_compte->currentData().toInt() > 0) {
        resultat.setCompteId(m_compte->currentData().toInt());
    }
    if (m_categorie->currentData().toInt() > 0) {
        resultat.setCategorieId(m_categorie->currentData().toInt());
    }
    const int type = m_type->currentData().toInt();
    if (type >= 0) {
        resultat.setType(static_cast<TypeTransaction>(type));
    }
    if (!m_montantMin->text().isEmpty()) {
        resultat.setMontantMin(m_montantMin->text().toLongLong());
    }
    if (!m_montantMax->text().isEmpty()) {
        resultat.setMontantMax(m_montantMax->text().toLongLong());
    }
    resultat.setTexte(m_texte->text());
    return resultat;
}

void PanneauRecherche::setComptes(const QVector<QPair<int, QString> > &comptes)
{
    m_compte->clear();
    m_compte->addItem(tr("Tous les comptes"), 0);
    for (const QPair<int, QString> &compte : comptes) {
        m_compte->addItem(compte.second, compte.first);
    }
}

void PanneauRecherche::setCategories(const QVector<QPair<int, QString> > &categories)
{
    m_categorie->clear();
    m_categorie->addItem(tr("Toutes les categories"), 0);
    for (const QPair<int, QString> &categorie : categories) {
        m_categorie->addItem(categorie.second, categorie.first);
    }
}

void PanneauRecherche::effacer()
{
    m_actif->setChecked(false);
    m_dateDebut->setDate(m_dateDebut->minimumDate());
    m_dateFin->setDate(m_dateFin->minimumDate());
    m_compte->setCurrentIndex(0);
    m_categorie->setCurrentIndex(0);
    m_type->setCurrentIndex(0);
    m_montantMin->clear();
    m_montantMax->clear();
    m_texte->clear();
    emit filtreChanged(filtre());
}

void PanneauRecherche::emettreFiltre()
{
    emit filtreChanged(filtre());
}
