#ifndef BUDGETSERVICE_H
#define BUDGETSERVICE_H

#include "budget.h"
#include "irepository.h"
#include "transaction.h"

#include <QDate>
#include <QObject>
#include <QVector>

#include <memory>

/**
 * @brief Service de suivi des budgets : validation, CRUD et calcul des depenses.
 * Le service recoit ses repositories par injection et n'appelle ni SQL ni widget.
 * Les montants sont exprimes en unite mineure de la devise du budget ; la conversion
 * depuis la devise des comptes est faite en amont par le convertisseur de la partie B.
 */
class BudgetService final : public QObject
{
    Q_OBJECT

public:
    /** @brief Objet valeur : resultat du suivi d'un budget. */
    class Suivi
    {
    public:
        /** @brief Construit un resultat de suivi. */
        explicit Suivi(int budgetId = 0, qint64 depense = 0, double taux = 0.0,
                       EtatBudget etat = EtatBudget::Ok);

        /** @brief Identifiant du budget suivi. */
        int budgetId() const;

        /** @brief Depense cumulee sur la periode courante. */
        qint64 depense() const;

        /** @brief Ratio depense / plafond. */
        double taux() const;

        /** @brief Etat calcule du budget. */
        EtatBudget etat() const;

    private:
        int m_budgetId;
        qint64 m_depense;
        double m_taux;
        EtatBudget m_etat;
    };

    /** @brief Injecte les depots de budgets et de transactions. */
    explicit BudgetService(IRepository<Budget> *depotBudgets,
                           IRepository<Transaction> *depotTransactions,
                           QObject *parent = nullptr);

    /** @brief Tous les budgets persistes. */
    QVector<std::shared_ptr<Budget> > budgets() const;

    /** @brief Budget d'identifiant donne ; leve une exception si absent. */
    std::shared_ptr<Budget> budget(int id) const;

    /** @brief Valide, controle l'unicite puis persiste un nouveau budget. */
    void ajouter(Budget &budget);

    /** @brief Valide, controle l'unicite puis met a jour un budget existant. */
    void modifier(Budget &budget);

    /** @brief Supprime un budget existant. */
    void supprimer(int id);

    /** @brief Total des depenses des categories couvertes sur la periode courante. */
    qint64 depenses(const Budget &budget, const QDate &reference = QDate::currentDate()) const;

    /** @brief Total des depenses d'un budget donne sur la periode courante. */
    qint64 depenses(int budgetId, const QDate &reference = QDate::currentDate()) const;

    /** @brief Suivi de tous les budgets, utile au tableau de bord. */
    QVector<Suivi> suivi(const QDate &reference = QDate::currentDate()) const;

signals:
    /** @brief Emis apres toute modification persistante des donnees. */
    void donneesModifiees();

private:
    /** @brief Refuse un budget portant un nom deja utilise. */
    void verifierUnicite(const Budget &budget) const;

    IRepository<Budget> *m_depotBudgets;
    IRepository<Transaction> *m_depotTransactions;
};

#endif // BUDGETSERVICE_H
