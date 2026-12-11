#ifndef OBJECTIFEPARGNE_H
#define OBJECTIFEPARGNE_H

#include "core/entite.h"

#include <QDate>
#include <QString>

#include <memory>

/**
 * @brief Somme a reunir sur un compte, eventuellement avant une date : une moto,
 * la rentree scolaire, un fonds d'urgence...
 *
 * L'objectif est rattache a un compte : l'argent deja reuni est le solde de ce
 * compte, il n'y a rien a saisir en plus. La progression est calculee par
 * ObjectifService.
 */
class ObjectifEpargne final : public Entite
{
public:
    ObjectifEpargne(int id, const QString &nom, qint64 montantCible, int compteId,
                    const QDate &dateLimite = QDate());

    QString nom() const { return m_nom; }
    qint64 montantCible() const { return m_montantCible; }
    int compteId() const { return m_compteId; }
    /** @brief Date a laquelle l'objectif doit etre atteint ; invalide = sans echeance. */
    QDate dateLimite() const { return m_dateLimite; }

    bool estValide(QString *erreur = nullptr) const override;
    QString description() const override;

private:
    QString m_nom;
    qint64 m_montantCible;
    int m_compteId;
    QDate m_dateLimite;
};

using ObjectifPtr = std::shared_ptr<ObjectifEpargne>;

#endif // OBJECTIFEPARGNE_H
