#ifndef REPOSITORYMEMOIRE_H
#define REPOSITORYMEMOIRE_H

#include "data/irepository.h"

/**
 * @brief Implementation en memoire de IRepository.
 *
 * Les objets sont gardes dans un QVector : rien n'est ecrit sur le disque.
 * Sert a developper et tester sans base de donnees.
 *
 * Le depot ne recoit qu'une reference dans sauvegarder(). Pour la ranger,
 * il demande a l'entite le pointeur partage qui la possede deja
 * (Entite::shared_from_this) : l'objet doit donc avoir ete cree avec
 * std::make_shared, ce qui est le cas dans les services.
 */
template <typename T>
class RepositoryMemoire : public IRepository<T>
{
public:
    /** @brief Renvoie une copie de la liste des objets stockes. */
    QVector<std::shared_ptr<T>> trouverTous() const override
    {
        return m_donnees;
    }

    /** @brief Renvoie l'objet d'identifiant donne, ou nullptr s'il est absent. */
    std::shared_ptr<T> trouverParId(int id) const override
    {
        for (const std::shared_ptr<T> &element : m_donnees) {
            if (element && element->id() == id) {
                return element;
            }
        }
        return std::shared_ptr<T>();
    }

    /** @brief Enregistre un objet : creation si id <= 0, mise a jour sinon. */
    void sauvegarder(T &entite) override
    {
        if (entite.id() <= 0) {
            entite.setId(prochainId());
        }

        const std::shared_ptr<T> pointeur =
            std::static_pointer_cast<T>(entite.shared_from_this());

        for (int i = 0; i < m_donnees.size(); ++i) {
            if (m_donnees.at(i) && m_donnees.at(i)->id() == entite.id()) {
                m_donnees[i] = pointeur;
                return;
            }
        }

        m_donnees.append(pointeur);
    }

    /** @brief Supprime l'objet d'identifiant donne, s'il existe. */
    void supprimer(int id) override
    {
        for (int i = 0; i < m_donnees.size(); ++i) {
            if (m_donnees.at(i) && m_donnees.at(i)->id() == id) {
                m_donnees.remove(i);
                return;
            }
        }
    }

private:
    /** @brief Calcule le plus grand identifiant existant, plus un. */
    int prochainId() const
    {
        int maximum = 0;
        for (const std::shared_ptr<T> &element : m_donnees) {
            if (element && element->id() > maximum) {
                maximum = element->id();
            }
        }
        return maximum + 1;
    }

    QVector<std::shared_ptr<T>> m_donnees;
};

#endif // REPOSITORYMEMOIRE_H
