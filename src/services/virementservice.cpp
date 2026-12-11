#include "services/virementservice.h"

#include "core/validationexception.h"

#include <algorithm>

VirementService::VirementService(IRepository<Virement> *depot, QObject *parent)
    : QObject(parent), m_depot(depot)
{
}

QVector<VirementPtr> VirementService::virements() const
{
    QVector<VirementPtr> liste = m_depot ? m_depot->trouverTous() : QVector<VirementPtr>();
    std::stable_sort(liste.begin(), liste.end(), [](const VirementPtr &a, const VirementPtr &b) {
        return a->date() != b->date() ? a->date() > b->date() : a->id() > b->id();
    });
    return liste;
}

void VirementService::ajouter(Virement &virement)
{
    QString erreur;
    if (!virement.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    if (m_depot) {
        m_depot->sauvegarder(virement);
        emit donneesModifiees();
    }
}

void VirementService::supprimer(int id)
{
    if (m_depot) {
        m_depot->supprimer(id);
        emit donneesModifiees();
    }
}
