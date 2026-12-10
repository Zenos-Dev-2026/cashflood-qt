#include "models/transactionfactory.h"

#include "models/depense.h"
#include "models/revenu.h"
#include "models/transaction.h"

std::shared_ptr<Transaction> TransactionFactory::creer(TypeTransaction type,
                                                       int id,
                                                       int compteId,
                                                       int categorieId,
                                                       qint64 montant,
                                                       const QDate &date,
                                                       const QString &libelle)
{
    switch (type) {
    case TypeTransaction::Revenu:
        return std::make_shared<Revenu>(id, compteId, categorieId, montant, date, libelle);
    case TypeTransaction::Depense:
        return std::make_shared<Depense>(id, compteId, categorieId, montant, date, libelle);
    }
    return nullptr;
}

TypeTransaction TransactionFactory::typeDepuisInt(int valeur)
{
    return (valeur == static_cast<int>(TypeTransaction::Depense))
               ? TypeTransaction::Depense
               : TypeTransaction::Revenu;
}

int TransactionFactory::typeVersInt(TypeTransaction type)
{
    return static_cast<int>(type);
}
