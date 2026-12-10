#ifndef BUDGETREPOSITORY_H
#define BUDGETREPOSITORY_H
#include "data/sqlrepository.h"
#include "models/budget.h"
#include "data/databasemanager.h"

class BudgetRepository final: public SqlRepository<Budget>
{
public:
    void chargerCategories(Budget &entite) const;
    /**
     * @brief trouverTous méthode virtuelle permettant de montrer tout les éléments enregistrer
     * @return Il retourne une liste de ponteur associé à chaque élément et renvoie une liste vide  dans le cas
     * ou il n'y a aucune entité.
     * En cas d'erreur envoie une BaseDeDonneesException
     */
     QVector<std::shared_ptr<Budget>> trouverTous() const override;
    /**
     * @brief trouverParId méthode virtuelle permettant de rechercher un élément avec un ID
     * @param id est l'identifiant de l'entité à rechercher
     * @return retourne un pointeur pointant sur l'adresse de l'élément rechercher
     * Renvoie un pointeur nul si rien n'est trouvée
     */
     std::shared_ptr<Budget> trouverParId(int id) const override;
    /**
     * @brief sauvegarder méthode virtuelle Permettant d'enregistrer les modifications apporter
     * à une entité après que celle-ci soit valider. Elle effectue une insertion avec un identifiant mis à zéro
     *  sinon fait un update. Elle lance soit une exception en fonction du type de problème rencontré
     * @param entite est l'entité à qui on a fait les modification
     */
     void sauvegarder(Budget &entite) override;
    /**
     * @brief supprimer méthode virtuelle permettant de supprimer une entité
     * à partir de son identifiant si celle-ci est trouvée sinon elle lance
     * une exception
     * @param id est l'identifiant de l'entité
     */
     void supprimer(int id) override;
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
     * @brief versEntite construit une entité à partir d'une ligne de résultat
     * envoie un basededonnesexception en cas d'erreur
     * @param ligne est le paramètre utilisé pour la construction
     * @return retourne un pointeur vers l'entité créé-
     */
    std::shared_ptr<Budget> versEntite(const QSqlRecord &ligne) const override;
    /**
     * @brief lierValeurs copie les attributs de l'entité dans une requête préparée; envoie un basededonnesexception en cas d'erreur
     * @param requete le paramètre permettant de lancer la requête Sql préparée
     * @param entite le paramètre correspondant à l'entité dont on veut copier l'attribut
     */
    void lierValeurs(QSqlQuery &requete, const Budget &entite) const override;
    /**
     * @brief nomEntite Permet de récuperer le nom du type de l'entité
     * @return retourne le nom de l'entité
     */
    QString nomEntite() const override;
};

#endif // BUDGETREPOSITORY_H
