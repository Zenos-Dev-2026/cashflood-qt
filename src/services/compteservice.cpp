#include "services/compteservice.h"

#include "core/cashfloodexception.h"

#include <QObject>
#include <algorithm>
#include <utility>

namespace {

/**
 * @brief Execute une sauvegarde et traduit les exceptions de la couche data
 * (doublon, contrainte SQL, base indisponible) en message d'erreur.
 * @return true si la sauvegarde a reussi.
 */
template <typename Action>
bool sauvegarderSansPlanter(Action action, QString *erreur)
{
    try {
        action();
        return true;
    } catch (const CashfloodException &exception) {
        if (erreur) {
            *erreur = QString::fromStdString(exception.what());
        }
        return false;
    }
}

} // namespace

CompteService::CompteService(IRepository<Compte> *depot)
    : m_depot(depot)
{
}

QVector<ComptePtr> CompteService::comptes() const
{
    if (!m_depot) {
        return QVector<ComptePtr>();
    }

    QVector<ComptePtr> liste = m_depot->trouverTous();

    std::stable_sort(liste.begin(), liste.end(),
                     [](const ComptePtr &a, const ComptePtr &b) {
                         return a->position() < b->position();
                     });

    return liste;
}

ComptePtr CompteService::compte(int id) const
{
    if (!m_depot) {
        return ComptePtr();
    }
    return m_depot->trouverParId(id);
}

bool CompteService::ajouter(const QString &nom,
                            TypeCompte type,
                            qint64 soldeInitial,
                            QString *erreur)
{
    if (!m_depot) {
        if (erreur) {
            *erreur = QObject::tr("Aucun depot de comptes disponible.");
        }
        return false;
    }

    ComptePtr nouveau = std::make_shared<Compte>();
    nouveau->setNom(nom);
    nouveau->setType(type);
    nouveau->setSoldeInitial(soldeInitial);
    nouveau->setPosition(prochainePosition());

    if (!nouveau->estValide(erreur)) {
        return false;
    }

    return sauvegarderSansPlanter([&] { m_depot->sauvegarder(*nouveau); }, erreur);
}

bool CompteService::modifier(const ComptePtr &compte, QString *erreur)
{
    if (!m_depot) {
        if (erreur) {
            *erreur = QObject::tr("Aucun depot de comptes disponible.");
        }
        return false;
    }
    if (!compte) {
        if (erreur) {
            *erreur = QObject::tr("Le compte a modifier est introuvable.");
        }
        return false;
    }
    if (!compte->estPersistee()) {
        if (erreur) {
            *erreur = QObject::tr("Ce compte n'a pas encore ete enregistre.");
        }
        return false;
    }
    if (!compte->estValide(erreur)) {
        return false;
    }

    return sauvegarderSansPlanter([&] { m_depot->sauvegarder(*compte); }, erreur);
}

bool CompteService::supprimer(int id)
{
    if (!m_depot || !m_depot->trouverParId(id)) {
        return false;
    }
    m_depot->supprimer(id);
    return true;
}

bool CompteService::monter(int id)
{
    return deplacer(id, -1);
}

bool CompteService::descendre(int id)
{
    return deplacer(id, +1);
}

bool CompteService::deplacer(int id, int sens)
{
    if (!m_depot || sens == 0) {
        return false;
    }

    QVector<ComptePtr> liste = comptes();

    int index = -1;
    for (int i = 0; i < liste.size(); ++i) {
        if (liste.at(i) && liste.at(i)->id() == id) {
            index = i;
            break;
        }
    }
    if (index < 0) {
        return false;
    }

    const int cible = index + sens;
    if (cible < 0 || cible >= liste.size()) {
        return false;
    }

    std::swap(liste[index], liste[cible]);

    for (int i = 0; i < liste.size(); ++i) {
        if (liste.at(i) && liste.at(i)->position() != i) {
            liste[i]->setPosition(i);
            m_depot->sauvegarder(*liste[i]);
        }
    }

    return true;
}

int CompteService::prochainePosition() const
{
    if (!m_depot) {
        return 0;
    }

    int maximum = -1;
    const QVector<ComptePtr> existants = m_depot->trouverTous();
    for (const ComptePtr &compte : existants) {
        if (compte && compte->position() > maximum) {
            maximum = compte->position();
        }
    }
    return maximum + 1;
}
