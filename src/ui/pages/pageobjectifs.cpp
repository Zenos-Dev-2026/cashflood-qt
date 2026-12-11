#include "ui/pages/pageobjectifs.h"

#include "core/cashfloodexception.h"
#include "models/compte.h"
#include "services/compteservice.h"
#include "services/objectifservice.h"
#include "ui/dialogs/dialogueobjectif.h"
#include "ui/widgets/carteobjectif.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLayoutItem>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

PageObjectifs::PageObjectifs(ObjectifService *objectifs, CompteService *comptes, QWidget *parent)
    : PageBase(parent),
      m_objectifs(objectifs),
      m_comptes(comptes),
      m_boutonAjouter(new QPushButton(tr("Ajouter"), this)),
      m_resume(new QLabel(this)),
      m_vide(new QLabel(this)),
      m_grille(new QGridLayout()),
      m_defilement(new QScrollArea(this))
{
    m_resume->setObjectName(QStringLiteral("detailIndicateur"));
    m_vide->setWordWrap(true);
    m_vide->setAlignment(Qt::AlignCenter);
    m_vide->setObjectName(QStringLiteral("detailIndicateur"));
    m_vide->setText(tr("Aucun objectif pour l'instant.\nUne moto, la rentrée scolaire, un fonds "
                       "d'urgence ? Fixez un montant et une date : Ca$hfl00d vous dit combien "
                       "mettre de côté chaque mois."));

    auto *barre = new QHBoxLayout();
    barre->addWidget(m_boutonAjouter);
    barre->addSpacing(12);
    barre->addWidget(m_resume, 1);

    auto *contenu = new QWidget(this);
    auto *dispositionContenu = new QVBoxLayout(contenu);
    dispositionContenu->setContentsMargins(0, 0, 6, 0);
    m_grille->setHorizontalSpacing(16);
    m_grille->setVerticalSpacing(16);
    m_grille->setColumnStretch(0, 1);
    m_grille->setColumnStretch(1, 1);
    dispositionContenu->addLayout(m_grille);
    dispositionContenu->addStretch();

    m_defilement->setObjectName(QStringLiteral("defilementParametres"));
    m_defilement->setFrameShape(QFrame::NoFrame);
    m_defilement->setWidgetResizable(true);
    m_defilement->setWidget(contenu);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(0, 0, 0, 0);
    principal->addLayout(barre);
    principal->addWidget(m_defilement, 1);
    principal->addWidget(m_vide, 1);

    connect(m_boutonAjouter, &QPushButton::clicked, this, &PageObjectifs::ajouter);
    rafraichir();
}

QString PageObjectifs::titre() const
{
    return tr("Objectifs");
}

void PageObjectifs::viderGrille()
{
    while (QLayoutItem *element = m_grille->takeAt(0)) {
        if (QWidget *carte = element->widget()) {
            carte->hide();
            carte->deleteLater();
        }
        delete element;
    }
}

void PageObjectifs::rafraichir()
{
    viderGrille();
    int nombre = 0;
    int atteints = 0;
    try {
        QHash<int, QString> noms;
        for (const ComptePtr &compte : m_comptes->comptes()) {
            if (compte) {
                noms.insert(compte->id(), compte->nom());
            }
        }
        for (const ObjectifPtr &objectif : m_objectifs->objectifs()) {
            if (!objectif) {
                continue;
            }
            const ObjectifService::Progression progression = m_objectifs->progression(*objectif);
            atteints += progression.estAtteint() ? 1 : 0;
            auto *carte = new CarteObjectif(*objectif, noms.value(objectif->compteId()),
                                            progression, this);
            connect(carte, &CarteObjectif::modificationDemandee, this, &PageObjectifs::modifier);
            connect(carte, &CarteObjectif::suppressionDemandee, this, &PageObjectifs::supprimer);
            m_grille->addWidget(carte, nombre / 2, nombre % 2);
            ++nombre;
        }
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Lecture impossible"), QString::fromStdString(exception.what()));
    }
    m_resume->setText(nombre == 0 ? QString()
                                  : tr("%1 objectif(s) · %2 atteint(s)").arg(nombre).arg(atteints));
    m_vide->setVisible(nombre == 0);
    m_defilement->setVisible(nombre > 0);
}

void PageObjectifs::ajouter()
{
    try {
        DialogueObjectif dialogue(m_comptes->comptes(), this);
        if (dialogue.exec() != QDialog::Accepted) {
            return;
        }
        ObjectifEpargne objectif = dialogue.objectif();
        m_objectifs->ajouter(objectif);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Ajout impossible"), QString::fromStdString(exception.what()));
        return;
    }
    rafraichir();
}

void PageObjectifs::modifier(int id)
{
    try {
        const ObjectifPtr existant = m_objectifs->objectif(id);
        if (!existant) {
            rafraichir();
            return;
        }
        DialogueObjectif dialogue(m_comptes->comptes(), this);
        dialogue.charger(existant);
        if (dialogue.exec() != QDialog::Accepted) {
            return;
        }
        ObjectifEpargne objectif = dialogue.objectif(id);
        m_objectifs->modifier(objectif);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Modification impossible"),
                             QString::fromStdString(exception.what()));
        return;
    }
    rafraichir();
}

void PageObjectifs::supprimer(int id)
{
    const auto reponse = QMessageBox::question(
        this, tr("Supprimer l'objectif"),
        tr("Supprimer cet objectif ? L'argent du compte n'est pas touché."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reponse != QMessageBox::Yes) {
        return;
    }
    try {
        m_objectifs->supprimer(id);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Suppression impossible"),
                             QString::fromStdString(exception.what()));
    }
    // Les cartes sont detruites par deleteLater : sans risque pour celle qui a ete cliquee.
    rafraichir();
}
