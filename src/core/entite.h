#ifndef ENTITE_H
#define ENTITE_H

#include <QString>
#include <memory>

/**
 * @brief Base commune a tous les objets persistes.
 *
 * Une entite possede un identifiant, egal a 0 tant qu'elle n'est pas
 * enregistree. Elle herite de std::enable_shared_from_this pour qu'un
 * depot puisse retrouver le pointeur partage qui la possede deja, au lieu
 * d'en fabriquer un second qui la detruirait deux fois.
 */
class Entite : public std::enable_shared_from_this<Entite>
{
public:
    virtual ~Entite() = default;

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }
    bool estPersistee() const { return m_id > 0; }

    virtual bool estValide(QString *erreur = nullptr) const = 0;
    virtual QString description() const = 0;

protected:
    explicit Entite(int id = 0) : m_id(id) {}

private:
    int m_id;
};

#endif // ENTITE_H
