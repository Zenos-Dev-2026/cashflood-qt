#include "services/objectifservice.h"

#include "core/validationexception.h"
#include "services/transactionservice.h"

#include <algorithm>

ObjectifService::Progression::Progression(qint64 reuni, qint64 cible, int moisRestants)
    : m_reuni(std::max<qint64>(0, reuni)), m_cible(cible), m_moisRestants(moisRestants)
{
}

qint64 ObjectifService::Progression::reste() const
{
    return std::max<qint64>(0, m_cible - m_reuni);
}

double ObjectifService::Progression::taux() const
{
    if (m_cible <= 0) {
        return 0.0;
    }
    return std::min(1.0, static_cast<double>(m_reuni) / static_cast<double>(m_cible));
}

qint64 ObjectifService::Progression::effortMensuel() const
{
    if (m_moisRestants <= 0 || reste() == 0) {
        return 0;
    }
    // Arrondi au-dessus : on ne propose jamais un effort qui laisse un manque.
    return (reste() + m_moisRestants - 1) / m_moisRestants;
}

ObjectifService::ObjectifService(IRepository<ObjectifEpargne> *depot,
                                 const TransactionService *transactions, QObject *parent)
    : QObject(parent), m_depot(depot), m_transactions(transactions)
{
}

QVector<ObjectifPtr> ObjectifService::objectifs() const
{
    return m_depot ? m_depot->trouverTous() : QVector<ObjectifPtr>();
}

ObjectifPtr ObjectifService::objectif(int id) const
{
    return m_depot ? m_depot->trouverParId(id) : ObjectifPtr();
}

void ObjectifService::ajouter(ObjectifEpargne &objectif)
{
    QString erreur;
    if (!objectif.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    if (m_depot) {
        m_depot->sauvegarder(objectif);
        emit donneesModifiees();
    }
}

void ObjectifService::modifier(ObjectifEpargne &objectif)
{
    if (!objectif.estPersistee()) {
        throw ValidationException(tr("Cet objectif n'est pas encore enregistré."));
    }
    ajouter(objectif);
}

void ObjectifService::supprimer(int id)
{
    if (m_depot) {
        m_depot->supprimer(id);
        emit donneesModifiees();
    }
}

ObjectifService::Progression ObjectifService::progression(const ObjectifEpargne &objectif,
                                                          const QDate &reference) const
{
    const qint64 reuni = m_transactions ? m_transactions->solde(objectif.compteId()) : 0;
    int mois = -1;
    if (objectif.dateLimite().isValid()) {
        // Mois restants arrondis au-dessus : 7 mois pile -> 7, 7 mois et 3 jours -> 8 ; au moins un.
        const QDate limite = objectif.dateLimite();
        mois = (limite.year() - reference.year()) * 12 + (limite.month() - reference.month());
        if (limite.day() > reference.day()) {   // mois entame au-dela du dernier mois plein
            ++mois;
        }
        mois = std::max(1, mois);
    }
    return Progression(reuni, objectif.montantCible(), mois);
}
