#include "pagecategories.h"

#include "dialoguecategorie.h"
#include "exceptions.h"

#include <QBrush>
#include <QDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

/** @brief Construit le tableau, les boutons et la connexion au signal du service. */
PageCategories::PageCategories(CategorieService *service, QWidget *parent)
    : PageBase(parent),
      m_service(service),
      m_tableau(new QTableWidget(this))
{
    m_tableau->setColumnCount(4);
    m_tableau->setHorizontalHeaderLabels(
        QStringList() << tr("Nom") << tr("Nature") << tr("Couleur") << tr("Icône"));
    m_tableau->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tableau->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableau->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableau->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *boutonAjouter = new QPushButton(tr("Ajouter"), this);
    auto *boutonModifier = new QPushButton(tr("Modifier"), this);
    auto *boutonSupprimer = new QPushButton(tr("Supprimer"), this);
    connect(boutonAjouter, &QPushButton::clicked, this, &PageCategories::ajouter);
    connect(boutonModifier, &QPushButton::clicked, this, &PageCategories::modifier);
    connect(boutonSupprimer, &QPushButton::clicked, this, &PageCategories::supprimer);

    auto *actions = new QHBoxLayout();
    actions->addWidget(boutonAjouter);
    actions->addWidget(boutonModifier);
    actions->addWidget(boutonSupprimer);
    actions->addStretch();

    auto *principal = new QVBoxLayout(this);
    principal->addLayout(actions);
    principal->addWidget(m_tableau);

    if (m_service) {
        connect(m_service, &CategorieService::donneesModifiees, this, &PageCategories::rafraichir);
    }
    rafraichir();
}

QString PageCategories::titre() const
{
    return tr("Catégories");
}

void PageCategories::rafraichir()
{
    if (!m_service) {
        return;
    }
    try {
        const QVector<std::shared_ptr<Categorie> > liste = m_service->categories();
        m_tableau->setRowCount(liste.size());
        for (int i = 0; i < liste.size(); ++i) {
            if (!liste.at(i)) {
                continue;
            }
            const Categorie &categorie = *liste.at(i);
            auto *nom = new QTableWidgetItem(categorie.nom());
            auto *nature = new QTableWidgetItem(Categorie::natureVersTexte(categorie.nature()));
            auto *couleur = new QTableWidgetItem(categorie.couleur().isValid()
                                                     ? categorie.couleur().name()
                                                     : QString());
            auto *icone = new QTableWidgetItem(categorie.icone());
            nom->setData(Qt::UserRole, categorie.id());
            if (categorie.couleur().isValid()) {
                couleur->setBackground(QBrush(categorie.couleur()));
                couleur->setForeground(QBrush(categorie.couleur().lightness() < 128
                                                  ? Qt::white : Qt::black));
            }
            m_tableau->setItem(i, 0, nom);
            m_tableau->setItem(i, 1, nature);
            m_tableau->setItem(i, 2, couleur);
            m_tableau->setItem(i, 3, icone);
        }
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Chargement impossible"),
                             QString::fromUtf8(erreur.what()));
    }
}

void PageCategories::ajouter()
{
    if (!m_service) {
        return;
    }
    DialogueCategorie dialogue(Categorie(), this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }
    try {
        Categorie categorie = dialogue.categorie();
        m_service->ajouter(categorie);
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Ajout impossible"), QString::fromUtf8(erreur.what()));
    }
}

void PageCategories::modifier()
{
    if (!m_service || categorieSelectionnee() <= 0) {
        return;
    }
    try {
        const std::shared_ptr<Categorie> actuelle = m_service->categorie(categorieSelectionnee());
        DialogueCategorie dialogue(*actuelle, this);
        if (dialogue.exec() != QDialog::Accepted) {
            return;
        }
        Categorie modifiee = dialogue.categorie();
        m_service->modifier(modifiee);
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Modification impossible"), QString::fromUtf8(erreur.what()));
    }
}

void PageCategories::supprimer()
{
    if (!m_service || categorieSelectionnee() <= 0) {
        return;
    }
    const int id = categorieSelectionnee();
    try {
        const std::shared_ptr<Categorie> cible = m_service->categorie(id);
        int nombre = 0;
        m_service->estUtilisee(id, &nombre);
        if (nombre > 0) {
            const QVector<std::shared_ptr<Categorie> > toutes = m_service->categories();
            QStringList libelles;
            QVector<int> identifiants;
            for (const std::shared_ptr<Categorie> &categorie : toutes) {
                if (categorie && categorie->id() != id
                    && categorie->nature() == cible->nature()) {
                    libelles.append(categorie->nom());
                    identifiants.append(categorie->id());
                }
            }
            if (libelles.isEmpty()) {
                QMessageBox::warning(
                    this, tr("Suppression impossible"),
                    tr("La catégorie « %1 » est utilisée par %2 transaction(s) et aucune "
                       "catégorie de même nature ne peut la remplacer.")
                        .arg(cible->nom())
                        .arg(nombre));
                return;
            }
            bool valide = false;
            const QString choix = QInputDialog::getItem(
                this, tr("Réaffectation des transactions"),
                tr("La catégorie « %1 » est utilisée par %2 transaction(s).\n"
                   "Choisissez la catégorie qui les recevra :")
                    .arg(cible->nom())
                    .arg(nombre),
                libelles, 0, false, &valide);
            if (!valide) {
                return;
            }
            const int position = libelles.indexOf(choix);
            if (position < 0) {
                return;
            }
            if (QMessageBox::question(
                    this, tr("Confirmation"),
                    tr("Réaffecter les transactions de « %1 » vers « %2 », puis supprimer « %1 » ?")
                        .arg(cible->nom(), choix))
                != QMessageBox::Yes) {
                return;
            }
            m_service->supprimer(id, identifiants.at(position));
            return;
        }
        if (QMessageBox::question(this, tr("Confirmation"),
                                  tr("Supprimer la catégorie « %1 » ?").arg(cible->nom()))
            != QMessageBox::Yes) {
            return;
        }
        m_service->supprimer(id);
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Suppression impossible"), QString::fromUtf8(erreur.what()));
    }
}

int PageCategories::categorieSelectionnee() const
{
    const int ligne = m_tableau->currentRow();
    if (ligne < 0) {
        return 0;
    }
    const QTableWidgetItem *item = m_tableau->item(ligne, 0);
    return item ? item->data(Qt::UserRole).toInt() : 0;
}
