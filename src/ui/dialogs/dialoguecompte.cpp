#include "ui/dialogs/dialoguecompte.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>

DialogueCompte::DialogueCompte(QWidget *parent)
    : DialogueBase(parent)
    , m_nom(new QLineEdit(this))
    , m_type(new QComboBox(this))
    , m_solde(new QSpinBox(this))
{
    setWindowTitle(tr("Nouveau compte"));

    m_type->addItem(Compte::libelleType(TypeCompte::MobileMoney),
                    static_cast<int>(TypeCompte::MobileMoney));
    m_type->addItem(Compte::libelleType(TypeCompte::Epargne),
                    static_cast<int>(TypeCompte::Epargne));
    m_type->addItem(Compte::libelleType(TypeCompte::Portefeuille),
                    static_cast<int>(TypeCompte::Portefeuille));
    m_type->addItem(Compte::libelleType(TypeCompte::Banque),
                    static_cast<int>(TypeCompte::Banque));
    m_type->addItem(Compte::libelleType(TypeCompte::Autre),
                    static_cast<int>(TypeCompte::Autre));

    m_solde->setRange(0, 2000000000);
    m_solde->setSingleStep(1000);
    m_solde->setSuffix(tr(" FCFA"));

    QFormLayout *formulaire = new QFormLayout;
    formulaire->addRow(tr("Nom"), m_nom);
    formulaire->addRow(tr("Type"), m_type);
    formulaire->addRow(tr("Solde initial"), m_solde);

    m_contenu->addLayout(formulaire);

    resize(400, 180);
}

void DialogueCompte::charger(const ComptePtr &compte)
{
    if (!compte) {
        return;
    }

    setWindowTitle(tr("Modifier le compte"));
    m_nom->setText(compte->nom());
    m_type->setCurrentIndex(m_type->findData(static_cast<int>(compte->type())));
    m_solde->setValue(static_cast<int>(compte->soldeInitial()));
}

QString DialogueCompte::nom() const
{
    return m_nom->text().trimmed();
}

TypeCompte DialogueCompte::type() const
{
    return static_cast<TypeCompte>(m_type->currentData().toInt());
}

qint64 DialogueCompte::soldeInitial() const
{
    return static_cast<qint64>(m_solde->value());
}

bool DialogueCompte::valider()
{
    if (m_nom->text().trimmed().isEmpty()) {
        QMessageBox::warning(this,
                             tr("Nom manquant"),
                             tr("Le nom du compte ne peut pas etre vide."));
        m_nom->setFocus();
        return false;
    }

    return true;
}
