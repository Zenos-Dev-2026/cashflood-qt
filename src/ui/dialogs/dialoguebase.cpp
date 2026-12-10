#include "ui/dialogs/dialoguebase.h"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QVBoxLayout>

DialogueBase::DialogueBase(QWidget *parent)
    : QDialog(parent)
    , m_contenu(new QVBoxLayout)
    , m_boutons(new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                                     this))
{
    m_boutons->button(QDialogButtonBox::Ok)->setText(tr("Valider"));
    m_boutons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));

    connect(m_boutons, &QDialogButtonBox::accepted,
            this, &DialogueBase::surValidation);
    connect(m_boutons, &QDialogButtonBox::rejected,
            this, &QDialog::reject);

    QVBoxLayout *principal = new QVBoxLayout(this);
    principal->addLayout(m_contenu);
    principal->addWidget(m_boutons);
}

void DialogueBase::surValidation()
{
    if (valider()) {
        accept();
    }
}
