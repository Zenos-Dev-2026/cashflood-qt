#ifndef TRANSACTIONFACTORY_H
#define TRANSACTIONFACTORY_H

#include "core/types.h"

#include <QDate>
#include <QString>
#include <memory>

class Transaction;

/**
 * @brief Fabrique les transactions concretes a partir d'un type.
 *
 * Le depot SQL ne connait que des identifiants : la factory traduit
 * l'entier lu en base vers Revenu ou Depense. Ni l'interface ni les
 * services n'ecrivent de new sur une transaction.
 */
class TransactionFactory
{
public:
    static std::shared_ptr<Transaction> creer(TypeTransaction type,
                                              int id,
                                              int compteId,
                                              int categorieId,
                                              qint64 montant,
                                              const QDate &date,
                                              const QString &libelle);

    static TypeTransaction typeDepuisInt(int valeur);
    static int typeVersInt(TypeTransaction type);

private:
    TransactionFactory() = delete;
};

#endif // TRANSACTIONFACTORY_H
