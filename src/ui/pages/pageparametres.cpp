#include "ui/pages/pageparametres.h"

#include "core/cashfloodexception.h"
#include "data/databasemanager.h"

#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

PageParametres::PageParametres(QWidget *parent)
    : PageBase(parent)
{
    auto *groupe = new QGroupBox(tr("Réinitialisation"), this);
    auto *explication = new QLabel(
        tr("Supprime tous les comptes, transactions, catégories et budgets, "
           "puis recrée les catégories par défaut. Cette action est irréversible."),
        groupe);
    explication->setWordWrap(true);

    auto *bouton = new QPushButton(tr("Réinitialiser toutes les données"), groupe);
    bouton->setStyleSheet(QStringLiteral("QPushButton { color: #b00000; font-weight: bold; }"));

    auto *dispositionGroupe = new QVBoxLayout(groupe);
    dispositionGroupe->addWidget(explication);
    dispositionGroupe->addWidget(bouton, 0, Qt::AlignLeft);

    auto *apropos = new QLabel(
        tr("<b>Ca$hfl00d</b> — gestion de finances personnelles<br>"
           "C++ / Qt %1, base SQLite intégrée").arg(QString::fromLatin1(qVersion())),
        this);

    auto *disposition = new QVBoxLayout(this);
    disposition->addWidget(groupe);
    disposition->addWidget(apropos);
    disposition->addStretch();

    connect(bouton, &QPushButton::clicked, this, &PageParametres::reinitialiser);
}

QString PageParametres::titre() const
{
    return tr("Paramètres");
}

void PageParametres::rafraichir()
{
    // Rien a recharger : la page n'affiche pas de donnees.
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
