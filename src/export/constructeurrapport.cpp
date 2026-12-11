#include "export/constructeurrapport.h"

#include "models/categorie.h"
#include "models/filtretransaction.h"
#include "models/transaction.h"
#include "services/budgetservice.h"
#include "services/categorieservice.h"
#include "services/compteservice.h"
#include "services/transactionservice.h"

#include <QHash>
#include <QObject>

#include <memory>

namespace {
const QColor COULEUR_SANS_CATEGORIE(0x9E, 0x9E, 0x9E);
}

ConstructeurRapport::ConstructeurRapport(const CompteService *comptes,
                                         const TransactionService *transactions,
                                         const CategorieService *categories,
                                         const BudgetService *budgets)
    : m_comptes(comptes),
      m_transactions(transactions),
      m_categories(categories),
      m_budgets(budgets)
{
}

RapportMensuel ConstructeurRapport::construire(const QDate &mois) const
{
    RapportMensuel rapport(mois.isValid() ? mois : QDate::currentDate());
    ajouterOperations(rapport);
    ajouterMoisPrecedent(rapport);
    ajouterBudgets(rapport);
    ajouterComptes(rapport);
    rapport.ordonner();
    return rapport;
}

void ConstructeurRapport::ajouterOperations(RapportMensuel &rapport) const
{
    if (!m_categories) {
        return;
    }

    // Noms des comptes et des categories : le rapport les affiche en clair.
    QHash<int, QString> nomsComptes;
    if (m_comptes) {
        for (const ComptePtr &compte : m_comptes->comptes()) {
            if (compte) {
                nomsComptes.insert(compte->id(), compte->nom());
            }
        }
    }
    QHash<int, std::shared_ptr<Categorie> > categories;
    for (const std::shared_ptr<Categorie> &categorie : m_categories->categories()) {
        if (categorie) {
            categories.insert(categorie->id(), categorie);
        }
    }

    FiltreTransaction filtre;
    filtre.setDateDebut(rapport.debut());
    filtre.setDateFin(rapport.fin());

    qint64 revenus = 0;
    qint64 depenses = 0;
    QHash<int, qint64> depensesParCategorie;
    for (const std::shared_ptr<Transaction> &transaction : m_categories->transactions(filtre)) {
        if (!transaction) {
            continue;
        }
        const std::shared_ptr<Categorie> categorie = categories.value(transaction->categorieId());
        if (transaction->type() == TypeTransaction::Depense) {
            depenses += transaction->montant();
            depensesParCategorie[transaction->categorieId()] += transaction->montant();
        } else {
            revenus += transaction->montant();
        }

        LigneExport ligne;
        ligne.date = transaction->date();
        ligne.libelle = transaction->libelle();
        ligne.compte = nomsComptes.value(transaction->compteId(), QObject::tr("Compte supprimé"));
        ligne.categorie = categorie ? categorie->nom() : QObject::tr("Sans catégorie");
        ligne.type = transaction->type();
        ligne.montant = transaction->montant();
        rapport.ajouterTransaction(ligne);
    }
    rapport.definirTotaux(revenus, depenses);

    for (auto it = depensesParCategorie.constBegin(); it != depensesParCategorie.constEnd(); ++it) {
        const std::shared_ptr<Categorie> categorie = categories.value(it.key());
        rapport.ajouterCategorie(RapportMensuel::LigneCategorie(
            categorie ? categorie->nom() : QObject::tr("Sans catégorie"),
            categorie && categorie->couleur().isValid() ? categorie->couleur()
                                                        : COULEUR_SANS_CATEGORIE,
            it.value()));
    }
}

void ConstructeurRapport::ajouterMoisPrecedent(RapportMensuel &rapport) const
{
    if (!m_categories) {
        return;
    }
    FiltreTransaction filtre;
    filtre.setDateDebut(rapport.debut().addMonths(-1));
    filtre.setDateFin(rapport.debut().addDays(-1));

    qint64 revenus = 0;
    qint64 depenses = 0;
    for (const std::shared_ptr<Transaction> &transaction : m_categories->transactions(filtre)) {
        if (!transaction) {
            continue;
        }
        if (transaction->type() == TypeTransaction::Depense) {
            depenses += transaction->montant();
        } else {
            revenus += transaction->montant();
        }
    }
    rapport.definirMoisPrecedent(revenus, depenses);
}

void ConstructeurRapport::ajouterBudgets(RapportMensuel &rapport) const
{
    if (!m_budgets) {
        return;
    }
    // Pour un mois passe, on regarde les budgets a sa derniere journee ;
    // pour le mois en cours, a aujourd'hui.
    const QDate aujourdhui = QDate::currentDate();
    const QDate reference = (rapport.fin() < aujourdhui || rapport.debut() > aujourdhui)
                                ? rapport.fin()
                                : aujourdhui;
    for (const BudgetService::Suivi &suivi : m_budgets->suivi(reference)) {
        const std::shared_ptr<Budget> budget = m_budgets->budget(suivi.budgetId());
        if (!budget) {
            continue;
        }
        rapport.ajouterBudget(RapportMensuel::LigneBudget(budget->nom(), budget->plafond(),
                                                          suivi.depense(), suivi.taux(),
                                                          suivi.etat()));
    }
}

void ConstructeurRapport::ajouterComptes(RapportMensuel &rapport) const
{
    if (!m_comptes || !m_transactions) {
        return;
    }
    for (const ComptePtr &compte : m_comptes->comptes()) {
        if (compte) {
            rapport.ajouterCompte(RapportMensuel::LigneCompte(
                compte->nom(), m_transactions->solde(compte->id())));
        }
    }
}
