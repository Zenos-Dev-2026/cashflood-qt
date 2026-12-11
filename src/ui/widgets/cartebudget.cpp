#include "cartebudget.h"

#include "ui/theme/thememanager.h"

#include <QHBoxLayout>
#include <QLocale>
#include <QVBoxLayout>

/** @brief Cree les widgets de la carte avec une hauteur compacte. */
CarteBudget::CarteBudget(QWidget *parent)
    : QWidget(parent),
      m_titre(new QLabel(this)),
      m_detail(new QLabel(this)),
      m_barre(new QProgressBar(this))
{
    m_barre->setRange(0, 100);
    m_barre->setTextVisible(true);
    m_barre->setFixedHeight(18);

    auto *haut = new QHBoxLayout();
    haut->addWidget(m_titre);
    haut->addStretch();
    haut->addWidget(m_detail);

    auto *principal = new QVBoxLayout(this);
    principal->addLayout(haut);
    principal->addWidget(m_barre);
}

void CarteBudget::afficher(const Budget &budget, qint64 depense)
{
    const int pourcentage = static_cast<int>(budget.taux(depense) * 100.0 + 0.5);
    m_titre->setText(budget.description());
    m_detail->setText(tr("%1 / %2").arg(QLocale().toString(depense),
                                        QLocale().toString(budget.plafond())));

    const EtatBudget etat = budget.etat(depense);
    const ThemeManager &theme = ThemeManager::instance();
    QString couleur = ThemeManager::NEON;
    if (etat == EtatBudget::Depasse) {
        couleur = theme.couleurDanger().name();
    } else if (etat == EtatBudget::Alerte) {
        couleur = theme.couleurAlerte().name();
    }
    m_barre->setStyleSheet(QStringLiteral("QProgressBar::chunk { background-color: %1; }")
                               .arg(couleur));
    m_barre->setValue(qMin(pourcentage, 100));
    m_barre->setFormat(tr("%1 % - %2").arg(QString::number(pourcentage),
                                         Budget::etatVersTexte(etat)));
}
