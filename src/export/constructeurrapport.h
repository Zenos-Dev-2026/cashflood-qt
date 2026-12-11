#ifndef CONSTRUCTEURRAPPORT_H
#define CONSTRUCTEURRAPPORT_H

#include "export/rapportmensuel.h"

#include <QDate>

class BudgetService;
class CategorieService;
class CompteService;
class TransactionService;

/**
 * @brief Construit le RapportMensuel d'un mois a partir des services (patron Builder).
 *
 * Il interroge les services sans rien modifier et rassemble, pour le mois voulu :
 * totaux, comparaison avec le mois precedent, depenses par categorie, suivi des
 * budgets, soldes des comptes et liste des operations.
 */
class ConstructeurRapport
{
public:
    ConstructeurRapport(const CompteService *comptes, const TransactionService *transactions,
                        const CategorieService *categories, const BudgetService *budgets);

    /**
     * @param mois n'importe quel jour du mois voulu.
     * @throws CashfloodException si la lecture des donnees echoue.
     */
    RapportMensuel construire(const QDate &mois) const;

private:
    void ajouterOperations(RapportMensuel &rapport) const;
    void ajouterMoisPrecedent(RapportMensuel &rapport) const;
    void ajouterBudgets(RapportMensuel &rapport) const;
    void ajouterComptes(RapportMensuel &rapport) const;

    const CompteService *m_comptes;
    const TransactionService *m_transactions;
    const CategorieService *m_categories;
    const BudgetService *m_budgets;
};

#endif // CONSTRUCTEURRAPPORT_H
