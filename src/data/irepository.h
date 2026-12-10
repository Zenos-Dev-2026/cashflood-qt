#ifndef IREPOSITORY_H
#define IREPOSITORY_H
#include <memory>
#include <QVector>
/**
 * @brief Interface générique d'accès aux données d'un type d'entité
 */
template<typename T>
class IRepository
{
public:
    /** @brief Destructeur Virtuel de la classe
     */
    virtual ~IRepository() = default;
    /**
     * @brief trouverTous méthode virtuelle permettant de montrer tout les éléments enregistrer
     * @return Il retourne une liste de ponteur associé à chaque élément et renvoie une liste vide  dans le cas
     * ou il n'y a aucune entité.
     * En cas d'erreur envoie une BaseDeDonneesException
     */
    virtual QVector<std::shared_ptr<T>> trouverTous() const=0;
    /**
     * @brief trouverParId méthode virtuelle permettant de rechercher un élément avec un ID
     * @param id est l'identifiant de l'entité à rechercher
     * @return retourne un pointeur pointant sur l'adresse de l'élément rechercher
     * Renvoie un pointeur nul si rien n'est trouvée
     */
    virtual std::shared_ptr<T> trouverParId(int id) const =0;
    /**
     * @brief sauvegarder méthode virtuelle Permettant d'enregistrer les modifications apporter
     * à une entité après que celle-ci soit valider. Elle effectue une insertion avec un identifiant mis à zéro
     *  sinon fait un update. Elle lance soit une exception en fonction du type de problème rencontré
     * @param entite est l'entité à qui on a fait les modification
     */
    virtual void sauvegarder(T &entite) = 0;
    /**
     * @brief supprimer méthode virtuelle permettant de supprimer une entité
     * à partir de son identifiant si celle-ci est trouvée sinon elle lance
     * une exception
     * @param id est l'identifiant de l'entité
     */
    virtual void supprimer(int id) = 0;
};

#endif // IREPOSITORY_H
