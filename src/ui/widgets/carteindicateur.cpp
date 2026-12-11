#include "ui/widgets/carteindicateur.h"

#include <QEasingCurve>
#include <QLabel>
#include <QLocale>
#include <QtMath>
#include <QStyle>
#include <QVariantAnimation>
#include <QVBoxLayout>

CarteIndicateur::CarteIndicateur(const QString &titre, const QString &suffixe, QWidget *parent)
    : QFrame(parent)
    , m_titre(new QLabel(titre, this))
    , m_valeur(new QLabel(this))
    , m_detail(new QLabel(this))
    , m_suffixe(suffixe)
    , m_animation(new QVariantAnimation(this))
{
    setObjectName(QStringLiteral("carteIndicateur"));
    m_titre->setObjectName(QStringLiteral("titreIndicateur"));
    m_valeur->setObjectName(QStringLiteral("valeurIndicateur"));
    m_detail->setObjectName(QStringLiteral("detailIndicateur"));
    // Sur une fenetre etroite, le detail passe a la ligne au lieu d'etre coupe.
    m_detail->setWordWrap(true);
    setMinimumHeight(118);

    auto *disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(20, 16, 20, 16);
    disposition->setSpacing(4);
    disposition->addWidget(m_titre);
    disposition->addWidget(m_valeur);
    disposition->addWidget(m_detail);
    disposition->addStretch();

    m_animation->setDuration(900);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &valeur) {
        afficher(qRound64(valeur.toDouble()));
    });

    definirAccent(Accent::Neon);
    afficher(0);
}

void CarteIndicateur::definirValeur(qint64 valeur)
{
    m_animation->stop();
    // QVariantAnimation sait interpoler des double, pas des entiers 64 bits.
    m_animation->setStartValue(static_cast<double>(m_valeurAffichee));
    m_animation->setEndValue(static_cast<double>(valeur));
    m_animation->start();
}

void CarteIndicateur::definirDetail(const QString &detail)
{
    m_detail->setText(detail);
}

void CarteIndicateur::definirAccent(Accent accent)
{
    static const char *const noms[] = {"neon", "pine", "alerte", "danger"};
    setProperty("accent", QString::fromLatin1(noms[static_cast<int>(accent)]));
    // La feuille de style ne relit une propriete dynamique qu'apres un nouveau polissage.
    for (QWidget *widget : {static_cast<QWidget *>(this), static_cast<QWidget *>(m_valeur)}) {
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
    }
}

void CarteIndicateur::afficher(qint64 valeur)
{
    m_valeurAffichee = valeur;
    const QString nombre = QLocale().toString(valeur);
    m_valeur->setText(m_suffixe.isEmpty() ? nombre
                                          : QStringLiteral("%1 %2").arg(nombre, m_suffixe));
}
