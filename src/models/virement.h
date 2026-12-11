#ifndef VIREMENT_H
#define VIREMENT_H

#include "core/entite.h"

#include <QDate>
#include <QString>

#include <memory>

/**
 * @brief Argent deplace d'un compte a un autre (retrait mobile money, mise en epargne...).
 *
 * Un virement change le solde des deux comptes mais n'est ni un revenu ni une
 * depense : il n'apparait donc ni dans les totaux du mois ni dans les budgets.
 */
class Virement final : public Entite
{
public:
    Virement(int id, int compteSource, int compteDestination, qint64 montant, const QDate &date,
             const QString &libelle = QString());

    int compteSource() const { return m_compteSource; }
    int compteDestination() const { return m_compteDestination; }
    qint64 montant() const { return m_montant; }
    QDate date() const { return m_date; }
    QString libelle() const { return m_libelle; }

    /** @brief Effet sur le solde d'un compte : -montant au depart, +montant a l'arrivee, 0 sinon. */
    qint64 impactSur(int compteId) const;

    bool estValide(QString *erreur = nullptr) const override;
    QString description() const override;

private:
    int m_compteSource;
    int m_compteDestination;
    qint64 m_montant;
    QDate m_date;
    QString m_libelle;
};

using VirementPtr = std::shared_ptr<Virement>;

#endif // VIREMENT_H
