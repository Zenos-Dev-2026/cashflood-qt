#ifndef IREPOSITORY_H
#define IREPOSITORY_H

#include <QVector>
#include <memory>

/**
 * @brief Contrat de stockage generique (plan, page 10).
 *
 * T designe l'entite stockee (Compte, Transaction...), pas son pointeur.
 * Le depot renvoie des pointeurs partages, et recoit l'entite par reference
 * afin de pouvoir lui attribuer son identifiant apres un INSERT.
 */
template <typename T>
class IRepository
{
public:
    virtual ~IRepository() = default;

    virtual QVector<std::shared_ptr<T>> trouverTous() const = 0;
    virtual std::shared_ptr<T> trouverParId(int id) const = 0;

    virtual void sauvegarder(T &entite) = 0;   // INSERT si id == 0, sinon UPDATE
    virtual void supprimer(int id) = 0;
};

#endif // IREPOSITORY_H
