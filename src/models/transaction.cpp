#include "models/transaction.h"

#include <QObject>

Transaction::Transaction(int id,
                         int compteId,
                         int categorieId,
                         qint64 montant,
                         const QDate &date,
                         const QString &libelle)
    : Entite(id)
    , m_compteId(compteId)
    , m_categorieId(categorieId)
    , m_montant(montant < 0 ? 0 : montant)
    , m_date(date)
    , m_libelle(libelle.trimmed())
{
}

void Transaction::setMontant(qint64 montant)
{
    m_montant = (montant < 0) ? 0 : montant;
}

bool Transaction::estValide(QString *erreur) const
{
    if (m_montant <= 0) {
        if (erreur) {
            *erreur = QObject::tr("Le montant doit être supérieur à zéro.");
        }
        return false;
    }
    if (m_compteId <= 0) {
        if (erreur) {
            *erreur = QObject::tr("La transaction doit être rattachée à un compte.");
        }
        return false;
    }
    if (!m_date.isValid()) {
        if (erreur) {
            *erreur = QObject::tr("La date de la transaction est invalide.");
        }
        return false;
    }
    if (m_categorieId <= 0) {
        if (erreur) {
            *erreur = QObject::tr("La transaction doit avoir une catégorie.");
        }
        return false;
    }
    return true;
}

QString Transaction::description() const
{
    return QObject::tr("%1 — %2 FCFA — %3")
        .arg(libelleType(), QString::number(m_montant), m_libelle);
}
