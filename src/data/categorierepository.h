#ifndef CATEGORIEREPOSITORY_H
#define CATEGORIEREPOSITORY_H
#include "data/sqlrepository.h"
#include "models/categorie.h"
/**
 * @brief CategorieRepository classe final utilisé pour les différentes interactions sql avec les catégories
 */
class CategorieRepository final:public SqlRepository<Categorie>
{
private:
    /**
     * @brief nomTable Donne le nom de la table sql; envoie un basededonnesexception en cas d'erreur
     * @return le nom de la table
     */
    QString nomTable() const override;
    /**
     * @brief colonnes Donne la liste des colonnes hors identifiant, dans un ordre fixe; envoie un basededonnesexception en cas d'erreur
     * @return la liste des colonnes hors identifiant, dans un ordre fixe.
     */
    QStringList colonnes() const override;
    /**
     * @brief lierValeurs copie les attributs de l'entité dans une requête préparée; envoie un basededonnesexception en cas d'erreur
     * @param requete le paramètre permettant de lancer la requête Sql préparée
     * @param entite le paramètre correspondant à l'entité dont on veut copier l'attribut
     */
    void lierValeurs(QSqlQuery &requete, const Categorie &entite) const override;
    /**
     * @brief versEntite construit une entité à partir d'une ligne de résultat
     * envoie un basededonnesexception en cas d'erreur
     * @param ligne est le paramètre utilisé pour la construction
     * @return retourne un pointeur vers l'entité créé-
     */
    std::shared_ptr<Categorie> versEntite(const QSqlRecord &ligne) const override;
    /**
     * @brief nomEntite Permet de récuperer le nom du type de l'entité
     * @return retourne le nom de l'entité
     */
    QString nomEntite() const override;
};

#endif // CATEGORIEREPOSITORY_H
