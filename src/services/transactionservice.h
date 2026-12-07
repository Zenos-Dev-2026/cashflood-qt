#ifndef TRANSACTIONSERVICE_H
#define TRANSACTIONSERVICE_H

#include "data/irepository.h"
#include "models/compte.h"
#include "models/transaction.h"

#include <QVector>

/**
 * @brief Regles metier autour des transactions et des soldes.
 *
 * Le service ne calcule jamais un solde a la main : il demande a chaque
 * transaction son impact. C'est le polymorphisme de Transaction qui decide
 * du signe, pas une condition sur le type.
 */
class TransactionService
{
public:
    /**
     * @brief Construit le service sur deux depots existants.
     * @param transactions Depot des transactions, non nul.
     * @param comptes Depot des comptes, non nul.
     *
     * Le service ne possede aucun des deux depots.
     */
    TransactionService(IRepository<Transaction> *transactions,
                       IRepository<Compte> *comptes);

    /** @brief Toutes les transactions, de la plus recente a la plus ancienne. */
    QVector<TransactionPtr> transactions() const;

    /** @brief Les transactions d'un compte, triees de la plus recente a la plus ancienne. */
    QVector<TransactionPtr> transactionsDuCompte(int compteId) const;

    /** @brief La transaction d'identifiant donne, ou nullptr. */
    TransactionPtr transaction(int id) const;

    /**
     * @brief Solde d'un compte : solde initial plus somme des impacts.
     * @return 0 si le compte est introuvable.
     */
    qint64 solde(int compteId) const;

    /** @brief Somme des soldes de tous les comptes. */
    qint64 soldeTotal() const;

    /** @brief Somme des revenus de tous les comptes. */
    qint64 totalRevenus() const;

    /** @brief Somme des depenses de tous les comptes, en valeur positive. */
    qint64 totalDepenses() const;

    /**
     * @brief Enregistre une transaction apres validation.
     * @param transaction Transaction a enregistrer, non nulle.
     * @param erreur Message d'erreur si la transaction est refusee.
     * @return true si la transaction a ete enregistree.
     */
    bool ajouter(TransactionPtr transaction, QString *erreur = nullptr);

    /**
     * @brief Enregistre les modifications d'une transaction deja stockee.
     * @param transaction Transaction modifiee, non nulle.
     * @param erreur Message d'erreur si la transaction est refusee.
     * @return true si l'enregistrement a reussi.
     */
    bool modifier(const TransactionPtr &transaction, QString *erreur = nullptr);

    /**
     * @brief Supprime toutes les transactions rattachees a un compte.
     * @return Le nombre de transactions supprimees.
     */
    int supprimerDuCompte(int compteId);

    /** @brief Supprime une transaction. @return true si elle existait. */
    bool supprimer(int id);

private:
    /** @brief Verifie que le compte de la transaction existe. */
    bool compteExiste(int compteId) const;

    IRepository<Transaction> *m_transactions;
    IRepository<Compte> *m_comptes;
};

#endif // TRANSACTIONSERVICE_H
