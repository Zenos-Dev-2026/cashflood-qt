#include "ui/dialogs/dialogueverrouillage.h"

#include "services/codepinservice.h"
#include "ui/theme/iconesnavigation.h"
#include "ui/theme/thememanager.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QTimer>
#include <QVBoxLayout>

DialogueVerrouillage::DialogueVerrouillage(const CodePinService *pins, Mode mode, QWidget *parent)
    : QDialog(parent),
      m_pins(pins),
      m_champ(new QLineEdit(this)),
      m_message(new QLabel(this)),
      m_valider(new QPushButton(this)),
      m_minuterie(new QTimer(this))
{
    const bool ouverture = mode == Mode::Ouverture;
    setWindowTitle(ouverture ? tr("Ca$hfl00d est verrouillé") : tr("Confirmez votre code PIN"));
    setWindowIcon(IconesNavigation::logo());
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setMinimumWidth(380);

    // Logo aux couleurs de Qt, puis consigne.
    auto *logo = new QLabel(this);
    logo->setTextFormat(Qt::RichText);
    logo->setAlignment(Qt::AlignCenter);
    QFont policeLogo = logo->font();
    policeLogo.setPointSize(24);
    policeLogo.setBold(true);
    logo->setFont(policeLogo);
    logo->setText(QStringLiteral("<span style=\"color:%1\">Ca<span style=\"color:%2\">$</span>hfl"
                                 "<span style=\"color:%2\">00</span>d</span>")
                      .arg(ThemeManager::instance().couleurTexte().name(), ThemeManager::NEON));

    auto *consigne = new QLabel(ouverture ? tr("Entrez votre code PIN pour ouvrir vos comptes.")
                                          : tr("Entrez votre code PIN actuel pour continuer."),
                                this);
    consigne->setAlignment(Qt::AlignCenter);
    consigne->setWordWrap(true);

    // Champ masque, chiffres uniquement, gros caracteres espaces.
    m_champ->setEchoMode(QLineEdit::Password);
    m_champ->setMaxLength(CodePinService::LONGUEUR_MAX);
    m_champ->setAlignment(Qt::AlignCenter);
    m_champ->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("\\d{0,%1}").arg(CodePinService::LONGUEUR_MAX)), m_champ));
    QFont policeChamp = m_champ->font();
    policeChamp.setPointSize(20);
    policeChamp.setLetterSpacing(QFont::AbsoluteSpacing, 8);
    m_champ->setFont(policeChamp);
    m_champ->setPlaceholderText(QStringLiteral("••••"));

    m_message->setObjectName(QStringLiteral("messageErreur"));
    m_message->setAlignment(Qt::AlignCenter);
    m_message->setWordWrap(true);

    m_valider->setText(ouverture ? tr("Déverrouiller") : tr("Valider"));
    m_valider->setProperty("role", QStringLiteral("principal"));
    m_valider->setDefault(true);
    auto *annuler = new QPushButton(ouverture ? tr("Quitter") : tr("Annuler"), this);

    auto *boutons = new QHBoxLayout();
    boutons->addWidget(annuler);
    boutons->addStretch();
    boutons->addWidget(m_valider);

    auto *disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(32, 28, 32, 24);
    disposition->setSpacing(12);
    disposition->addWidget(logo);
    disposition->addWidget(consigne);
    disposition->addSpacing(6);
    disposition->addWidget(m_champ);
    disposition->addWidget(m_message);
    disposition->addSpacing(6);
    disposition->addLayout(boutons);

    connect(m_valider, &QPushButton::clicked, this, &DialogueVerrouillage::verifier);
    connect(annuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_minuterie, &QTimer::timeout, this, &DialogueVerrouillage::decompter);
    m_champ->setFocus();
}

void DialogueVerrouillage::verifier()
{
    if (m_secondesRestantes > 0) {
        return;
    }
    if (m_pins && m_pins->verifier(m_champ->text())) {
        accept();
        return;
    }

    ++m_erreurs;
    m_champ->clear();
    secouer();
    if (m_erreurs % ESSAIS_AVANT_BLOCAGE == 0) {
        // Trop d'essais : on ralentit les tentatives au hasard.
        m_secondesRestantes = SECONDES_BLOCAGE;
        m_champ->setEnabled(false);
        m_valider->setEnabled(false);
        decompter();
        m_minuterie->start(1000);
    } else {
        const int restants = ESSAIS_AVANT_BLOCAGE - m_erreurs % ESSAIS_AVANT_BLOCAGE;
        m_message->setText(restants == 1
                               ? tr("Code incorrect. Dernier essai avant un blocage de %1 s.")
                                     .arg(SECONDES_BLOCAGE)
                               : tr("Code incorrect. Encore %1 essais.").arg(restants));
    }
}

void DialogueVerrouillage::decompter()
{
    if (m_secondesRestantes <= 0) {
        m_minuterie->stop();
        m_champ->setEnabled(true);
        m_valider->setEnabled(true);
        m_message->clear();
        m_champ->setFocus();
        return;
    }
    m_message->setText(tr("Trop d'essais. Réessayez dans %1 s.").arg(m_secondesRestantes));
    --m_secondesRestantes;
}

void DialogueVerrouillage::secouer()
{
    // Petit tremblement horizontal du champ, comme sur un telephone.
    auto *animation = new QPropertyAnimation(m_champ, "pos", this);
    const QPoint depart = m_champ->pos();
    animation->setDuration(360);
    animation->setStartValue(depart);
    for (int i = 1; i < 6; ++i) {
        animation->setKeyValueAt(i / 6.0, depart + QPoint(i % 2 ? 10 : -10, 0));
    }
    animation->setEndValue(depart);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}
