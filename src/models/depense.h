#ifndef DEPENSE_H
#define DEPENSE_H

#include "models/transaction.h"

/**
 * @brief Une sortie d'argent : courses, transport, achat de bonbons...
 *
 * impactSur() renvoie un montant negatif pour le compte concerne.
 */
class Depense final : public Transaction
{
public:
    Depense(int id, int compteId, int categorieId, qint64 montant,
            const QDate &date, const QString &libelle)
        : Transaction(id, compteId, categorieId, montant, date, libelle)
    {
    }

    qint64 impactSur(int compteId) const override;
    TypeTransaction type() const override { return TypeTransaction::Depense; }
    QString libelleType() const override;
};

#endif // DEPENSE_H
