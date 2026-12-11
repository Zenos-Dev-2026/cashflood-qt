#include "ui/dialogs/dialogueobjectif.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>

DialogueObjectif::DialogueObjectif(const QVector<ComptePtr> &comptes, QWidget *parent)
    : DialogueBase(parent),
      m_nom(new QLineEdit(this)),
      m_montant(new QSpinBox(this)),
      m_compte(new QComboBox(this)),
      m_avecDate(new QCheckBox(tr("Avant le"), this)),
      m_date(new QDateEdit(QDate::currentDate().addMonths(6), this))
{
    setWindowTitle(tr("Nouvel objectif d'épargne"));
    m_nom->setPlaceholderText(tr("Moto, rentrée scolaire, fonds d'urgence…"));
    m_montant->setRange(0, 2000000000);
    m_montant->setSingleStep(5000);
    m_montant->setSuffix(tr(" FCFA"));
    for (const ComptePtr &compte : comptes) {
        if (compte) {
            m_compte->addItem(compte->nom(), compte->id());
            // Un compte d'epargne est le choix le plus naturel : on le propose d'abord.
            if (compte->type() == TypeCompte::Epargne && m_compte->count() > 0) {
                m_compte->setCurrentIndex(m_compte->count() - 1);
            }
        }
    }
    m_date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_date->setCalendarPopup(true);
    m_date->setEnabled(false);
    connect(m_avecDate, &QCheckBox::toggled, m_date, &QWidget::setEnabled);

    auto *ligneDate = new QHBoxLayout();
    ligneDate->addWidget(m_avecDate);
    ligneDate->addWidget(m_date, 1);

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Objectif"), m_nom);
    formulaire->addRow(tr("Montant à réunir"), m_montant);
    formulaire->addRow(tr("Sur le compte"), m_compte);
    formulaire->addRow(tr("Échéance"), ligneDate);
    m_contenu->addLayout(formulaire);
    resize(420, 220);
}

void DialogueObjectif::charger(const ObjectifPtr &objectif)
{
    if (!objectif) {
        return;
    }
    setWindowTitle(tr("Modifier l'objectif"));
    m_nom->setText(objectif->nom());
    m_montant->setValue(static_cast<int>(objectif->montantCible()));
    m_compte->setCurrentIndex(m_compte->findData(objectif->compteId()));
    m_avecDate->setChecked(objectif->dateLimite().isValid());
    if (objectif->dateLimite().isValid()) {
        m_date->setDate(objectif->dateLimite());
    }
}

ObjectifEpargne DialogueObjectif::objectif(int id) const
{
    return ObjectifEpargne(id, m_nom->text(), static_cast<qint64>(m_montant->value()),
                           m_compte->currentData().toInt(),
                           m_avecDate->isChecked() ? m_date->date() : QDate());
}

bool DialogueObjectif::valider()
{
    QString erreur;
    if (!objectif().estValide(&erreur)) {
        QMessageBox::warning(this, tr("Objectif incomplet"), erreur);
        return false;
    }
    return true;
}
