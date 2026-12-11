#include "ui/dialogs/dialoguecodepin.h"

#include "services/codepinservice.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

DialogueCodePin::DialogueCodePin(QWidget *parent)
    : DialogueBase(parent), m_code(new QLineEdit(this)), m_confirmation(new QLineEdit(this))
{
    setWindowTitle(tr("Code PIN"));
    const QRegularExpression chiffres(
        QStringLiteral("\\d{0,%1}").arg(CodePinService::LONGUEUR_MAX));
    for (QLineEdit *champ : {m_code, m_confirmation}) {
        champ->setEchoMode(QLineEdit::Password);
        champ->setMaxLength(CodePinService::LONGUEUR_MAX);
        champ->setValidator(new QRegularExpressionValidator(chiffres, champ));
    }

    auto *explication = new QLabel(
        tr("Choisissez un code de %1 à %2 chiffres. Il sera demandé à chaque ouverture "
           "de Ca$hfl00d.").arg(CodePinService::LONGUEUR_MIN).arg(CodePinService::LONGUEUR_MAX),
        this);
    explication->setWordWrap(true);

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Nouveau code"), m_code);
    formulaire->addRow(tr("Confirmation"), m_confirmation);
    m_contenu->addWidget(explication);
    m_contenu->addLayout(formulaire);
    resize(360, 180);
}

QString DialogueCodePin::code() const
{
    return m_code->text();
}

bool DialogueCodePin::valider()
{
    if (!CodePinService::estFormatValide(m_code->text())) {
        QMessageBox::warning(this, tr("Code trop court"),
                             tr("Le code doit contenir de %1 à %2 chiffres.")
                                 .arg(CodePinService::LONGUEUR_MIN)
                                 .arg(CodePinService::LONGUEUR_MAX));
        m_code->setFocus();
        return false;
    }
    if (m_code->text() != m_confirmation->text()) {
        QMessageBox::warning(this, tr("Codes différents"),
                             tr("Les deux saisies ne correspondent pas."));
        m_confirmation->clear();
        m_confirmation->setFocus();
        return false;
    }
    return true;
}
