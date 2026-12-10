#include "dialoguecategorie.h"

#include <QColorDialog>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

/** @brief Construit le formulaire et le remplit avec la categorie donnee. */
DialogueCategorie::DialogueCategorie(const Categorie &categorie, QWidget *parent)
    : DialogueBase(parent),
      m_nom(new QLineEdit(this)),
      m_nature(new QComboBox(this)),
      m_couleur(new QLineEdit(this)),
      m_icone(new QLineEdit(this)),
      m_id(categorie.id())
{
    setWindowTitle(categorie.estPersistee() ? tr("Modifier la categorie") : tr("Nouvelle categorie"));

    m_nom->setText(categorie.nom());
    m_nom->setMaxLength(60);

    m_nature->addItem(Categorie::natureVersTexte(NatureCategorie::Revenu),
                      static_cast<int>(NatureCategorie::Revenu));
    m_nature->addItem(Categorie::natureVersTexte(NatureCategorie::Depense),
                      static_cast<int>(NatureCategorie::Depense));
    m_nature->setCurrentIndex(categorie.nature() == NatureCategorie::Revenu ? 0 : 1);

    m_couleur->setText(categorie.couleur().isValid() ? categorie.couleur().name() : QString());
    m_couleur->setPlaceholderText(tr("#1e88e5"));
    m_icone->setText(categorie.icone());

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Nom :"), m_nom);
    formulaire->addRow(tr("Nature :"), m_nature);
    formulaire->addRow(tr("Couleur :"), m_couleur);
    formulaire->addRow(tr("Icone :"), m_icone);

    auto *boutonCouleur = new QPushButton(tr("Choisir..."), this);
    formulaire->addRow(QString(), boutonCouleur);
    connect(boutonCouleur, &QPushButton::clicked, this, &DialogueCategorie::choisirCouleur);

    m_contenu->addLayout(formulaire);

    m_nom->setFocus();
}

Categorie DialogueCategorie::categorie() const
{
    const NatureCategorie nature = m_nature->currentData().toInt() == 0
                                       ? NatureCategorie::Revenu
                                       : NatureCategorie::Depense;
    const QString texteCouleur = m_couleur->text().trimmed();
    const QColor couleur = texteCouleur.isEmpty() ? QColor() : QColor(texteCouleur);
    return Categorie(m_id, m_nom->text(), nature, couleur, m_icone->text());
}

bool DialogueCategorie::valider()
{
    const Categorie valeur = categorie();
    QString erreur;
    if (!valeur.estValide(&erreur)) {
        QMessageBox::warning(this, tr("Saisie invalide"), erreur);
        return false;
    }
    const QString texteCouleur = m_couleur->text().trimmed();
    if (!texteCouleur.isEmpty() && !QColor(texteCouleur).isValid()) {
        QMessageBox::warning(this, tr("Saisie invalide"), tr("La couleur saisie est invalide."));
        return false;
    }
    return true;
}

void DialogueCategorie::choisirCouleur()
{
    const QColor initiale = m_couleur->text().isEmpty() ? QColor() : QColor(m_couleur->text());
    const QColor choix = QColorDialog::getColor(initiale, this, tr("Choisir une couleur"));
    if (choix.isValid()) {
        m_couleur->setText(choix.name());
    }
}
