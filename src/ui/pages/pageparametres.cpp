#include "ui/pages/pageparametres.h"

#include "core/cashfloodexception.h"
#include "data/databasemanager.h"
#include "ui/theme/thememanager.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

PageParametres::PageParametres(QWidget *parent)
    : PageBase(parent)
    , m_theme(new QComboBox(this))
{
    // Apparence : deux themes, tous deux aux couleurs de marque de Qt.
    auto *apparence = new QGroupBox(tr("Apparence"), this);
    m_theme->addItem(tr("Clair"));
    m_theme->addItem(tr("Sombre"));
    m_theme->setCurrentIndex(ThemeManager::instance().themeCourant() == Theme::Sombre ? 1 : 0);
    auto *dispositionApparence = new QFormLayout(apparence);
    dispositionApparence->addRow(tr("Thème"), m_theme);

    auto *groupe = new QGroupBox(tr("Réinitialisation"), this);
    auto *explication = new QLabel(
        tr("Supprime tous les comptes, transactions, catégories et budgets, "
           "puis recrée les catégories par défaut. Cette action est irréversible."),
        groupe);
    explication->setWordWrap(true);

    auto *bouton = new QPushButton(tr("Réinitialiser toutes les données"), groupe);
    bouton->setObjectName(QStringLiteral("boutonDanger"));

    auto *dispositionGroupe = new QVBoxLayout(groupe);
    dispositionGroupe->addWidget(explication);
    dispositionGroupe->addWidget(bouton, 0, Qt::AlignLeft);

    auto *apropos = new QLabel(
        tr("<b>Ca$hfl00d</b> — gestion de finances personnelles<br>"
           "C++ / Qt %1, base SQLite intégrée").arg(QString::fromLatin1(qVersion())),
        this);

    auto *disposition = new QVBoxLayout(this);
    disposition->addWidget(apparence);
    disposition->addWidget(groupe);
    disposition->addWidget(apropos);
    disposition->addStretch();

    connect(bouton, &QPushButton::clicked, this, &PageParametres::reinitialiser);
    connect(m_theme, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, &PageParametres::changerTheme);
}

QString PageParametres::titre() const
{
    return tr("Paramètres");
}

void PageParametres::rafraichir()
{
    // Rien a recharger : la page n'affiche pas de donnees.
}

void PageParametres::changerTheme(int index)
{
    ThemeManager::instance().appliquer(index == 1 ? Theme::Sombre : Theme::Clair);
}

void PageParametres::reinitialiser()
{
    const auto premiere = QMessageBox::warning(
        this, tr("Réinitialiser les données"),
        tr("Toutes vos données vont être supprimées définitivement.\nContinuer ?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (premiere != QMessageBox::Yes) {
        return;
    }

    const auto seconde = QMessageBox::critical(
        this, tr("Confirmation finale"),
        tr("Dernière confirmation : cette action ne peut pas être annulée.\n"
           "Réinitialiser maintenant ?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (seconde != QMessageBox::Yes) {
        return;
    }

    try {
        DatabaseManager::instance().reinitialiserDonnees();
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Réinitialisation impossible"),
                             QString::fromStdString(exception.what()));
        return;
    }

    emit donneesReinitialisees();
    QMessageBox::information(this, tr("Réinitialisation terminée"),
                             tr("Les données ont été réinitialisées."));
}
