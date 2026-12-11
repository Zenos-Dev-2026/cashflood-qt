#include "ui/dialogs/dialogueinstrument.h"

#include "ui/dialogs/dialoguedevises.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>

DialogueInstrument::DialogueInstrument(QWidget *parent)
    : DialogueBase(parent),
      m_symbole(new QLineEdit(this)),
      m_nom(new QLineEdit(this)),
      m_devise(DialogueDevises::creerListeDevises(this))
{
    setWindowTitle(tr("Suivre un titre"));
    m_symbole->setPlaceholderText(tr("aapl.us, ^spx, SNTS…"));
    m_nom->setPlaceholderText(tr("Apple, S&P 500, Sonatel…"));
    m_devise->setCurrentIndex(qMax(0, m_devise->findData(QStringLiteral("XOF"))));

    auto *aide = new QLabel(tr("Pour le téléchargement automatique, utilisez le symbole Stooq : "
                               "aapl.us (Apple), mc.fr (LVMH), ^spx (S&P 500). Pour la BRVM "
                               "(SNTS, ORAC…), importez un fichier CSV d'historique."),
                            this);
    aide->setWordWrap(true);
    aide->setObjectName(QStringLiteral("detailIndicateur"));

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Symbole"), m_symbole);
    formulaire->addRow(tr("Nom"), m_nom);
    formulaire->addRow(tr("Devise de cotation"), m_devise);
    m_contenu->addLayout(formulaire);
    m_contenu->addWidget(aide);
    resize(440, 240);
}

Instrument DialogueInstrument::instrument() const
{
    return Instrument(0, m_symbole->text(), m_nom->text(), m_devise->currentData().toString());
}

bool DialogueInstrument::valider()
{
    QString erreur;
    if (!instrument().estValide(&erreur)) {
        QMessageBox::warning(this, tr("Titre incomplet"), erreur);
        return false;
    }
    return true;
}
