#ifndef REVENU_H
#define REVENU_H

#include "models/transaction.h"

/**
 * @brief Une entree d'argent : salaire, vente, interet...
 *
 * impactSur() renvoie un montant positif pour le compte concerne.
 */
class Revenu final : public Transaction
{
public:
    Revenu(int id, int compteId, int categorieId, qint64 montant,
           const QDate &date, const QString &libelle)
        : Transaction(id, compteId, categorieId, montant, date, libelle)
    {
    }

    qint64 impactSur(int compteId) const override;
    TypeTransaction type() const override { return TypeTransaction::Revenu; }
    QString libelleType() const override;
};

#endif // REVENU_H
