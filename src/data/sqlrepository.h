#ifndef SQLREPOSITORY_H
#define SQLREPOSITORY_H
#include "irepository.h"
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QtSql/QSqlRecord>
#include <QVariant>
#include "core/basededonneesexception.h"
#include "core/validationexception.h"
#include "core/entiteintrouvableexception.h"
/**
 * @brief SqlRepository implémente une seule fois l'algorithme commun du CRUD SQL
 * (patron Template Method). Les classes filles fournissent seulement le nom de la
 * table, les colonnes, la liaison des valeurs et la construction de l'entité.
 *
 * Toutes les requêtes sont préparées (aucune valeur n'est concaténée dans le SQL).
 * Les erreurs de contrainte SQLite (doublon, clé étrangère, CHECK) sont converties
 * en ValidationException avec un message en français ; les autres échecs
 * deviennent des BaseDeDonneesException.
 */
template <typename T>
class SqlRepository : public IRepository<T> {
public:
    /**
        * @brief trouverTous lit toutes les lignes de la table.
        * Une ligne que versEntite() ne sait pas convertir (pointeur nul ou valeur
        * invalide) provoque une BaseDeDonneesException : aucune ligne n'est ignorée en silence.
        * @return la liste des entités (vide s'il n'y en a aucune)
        * @throws BaseDeDonneesException en cas d'échec de la requête ou de ligne illisible
        */
    QVector<std::shared_ptr<T>> trouverTous() const override{
        QVector<std::shared_ptr<T>> listeEntite;
        {
            QSqlQuery trouver;
            QString table=nomTable();
            if(!trouver.exec("SELECT * FROM "+table+";")){
                throw BaseDeDonneesException("Affichage des éléments enregistrer",trouver.lastError().text());
            }
            while(trouver.next()){
                std::shared_ptr<T> entite = versEntite(trouver.record());
                if(entite==nullptr){
                    // Même règle que trouverParId : une ligne illisible est une erreur
                    // de données, on ne la masque pas (elle fausserait les soldes).
                    throw BaseDeDonneesException("Lecture des éléments enregistrés",
                        QObject::tr("une ligne de %1 ne peut pas être convertie").arg(table));
                }
                listeEntite.append(entite);
            }
        }
        return listeEntite;
    }
    /**
         * @brief trouverParId lit la ligne d'identifiant donné.
         * @param id identifiant recherché
         * @return l'entité, ou un pointeur nul si aucune ligne ne porte cet identifiant
         * @throws BaseDeDonneesException en cas d'échec de la requête, ou si la ligne
         * existe mais ne peut pas être convertie en entité
         */
    std::shared_ptr<T> trouverParId(int id) const override{
            std::shared_ptr<T> entite;
            {
                QSqlQuery trouver;
                if(!trouver.prepare("SELECT * FROM "+nomTable()+" WHERE id= :id;")){
                    throw BaseDeDonneesException("Affichage des éléments enregistrés",trouver.lastError().text());
                }
                trouver.bindValue(":id",id);
                if(!trouver.exec())
                    throw BaseDeDonneesException("Affichage des éléments enregistrés",trouver.lastError().text());
                if(trouver.next()){
                    entite = versEntite(trouver.record());
                    if(entite==nullptr){
                        // La ligne existe : répondre "introuvable" serait faux.
                        throw BaseDeDonneesException("Lecture d'un élément",
                            QObject::tr("la ligne %1 de %2 ne peut pas être convertie").arg(QString::number(id), nomTable()));
                    }
                }
                return entite;
            }       
    }
    /**
         * @brief sauvegarder valide l'entité puis fait un INSERT (identifiant 0) ou un UPDATE.
         * @param entite l'entité à enregistrer ; son identifiant est renseigné après un INSERT
         * @throws ValidationException si l'entité est invalide ou si une contrainte est violée
         * @throws EntiteIntrouvableException si l'UPDATE ne trouve aucune ligne
         * @throws BaseDeDonneesException pour tout autre échec SQL
         */
    void sauvegarder(T &entite) override{
        QString erreur;
        QString instruction;
        if(!entite.estValide(&erreur)){
            throw ValidationException(erreur);
        }
        {
            QSqlQuery sauve;
            if(!entite.estPersistee()){
                QStringList col=colonnes();
                QStringList marqueurs;
                for(int i=0;i<col.length();i++){
                     marqueurs.append("?");
                }
                 instruction=QString ("INSERT INTO %1 (%2) VALUES (%3)").arg(nomTable(),col.join(", "),marqueurs.join(", "));
                 if(!sauve.prepare(instruction)){
                     throw BaseDeDonneesException("Préparation de la sauvegarde des ajouts apportés",sauve.lastError().text());
                 }
                 lierValeurs(sauve,entite);
                 if(!sauve.exec()){
                     lancerErreur("Sauvegarde des ajouts apportés",sauve.lastError(),false);
                 }
                 QVariant id;
                 id=sauve.lastInsertId();
                 if(!id.isValid()){
                    throw BaseDeDonneesException("Insertion du nouvelle identifiant","aucun identifiant n'a été généré après l'insertion");
                 }
                 entite.setId(id.toInt());
            }
            else{
                QStringList col=colonnes();
                for(QString &colonne : col){
                      colonne.append("=?");
                 }
                 instruction=QString ("UPDATE %1 SET %2 WHERE id=?").arg(nomTable(),col.join(", "));
                 if(!sauve.prepare(instruction)){
                     throw BaseDeDonneesException("Préparation de la sauvegarde des modifications apportées",sauve.lastError().text());
                 }
                 lierValeurs(sauve,entite);
                 sauve.addBindValue(entite.id());
                 if(!sauve.exec()){
                     lancerErreur("Sauvegarde des modifications apportées",sauve.lastError(),false);
                 }
                 if(sauve.numRowsAffected()==0){
                    throw EntiteIntrouvableException(nomEntite(),entite.id());
                 }
            }
        }
    }
    /**
         * @brief supprimer efface la ligne d'identifiant donné.
         * @param id identifiant de l'entité
         * @throws EntiteIntrouvableException si aucune ligne n'est supprimée
         * @throws ValidationException si l'élément est encore référencé (clé étrangère)
         * @throws BaseDeDonneesException pour tout autre échec SQL
         */
    void supprimer(int id) override{
            QSqlQuery supp;
            if(!supp.prepare("DELETE FROM "+nomTable()+" WHERE id=:id;")){
                throw BaseDeDonneesException("Préparation de la suppression de l'entité",supp.lastError().text());
            }
            supp.bindValue(":id",id);
            if(!supp.exec()){
                lancerErreur("Suppression de l'entité",supp.lastError(),true);
            }
            if(supp.numRowsAffected()==0){
                throw EntiteIntrouvableException(nomEntite(),id);
            }
    }

protected:
    /**
        * @brief nomTable Donne le nom de la table sql
        * @return le nom de la table
        */
    virtual QString nomTable() const = 0;
    /**
         * @brief colonnes Donne la liste des colonnes hors identifiant, dans un ordre fixe
         * @return la liste des colonnes hors identifiant, dans un ordre fixe.
         */
    virtual QStringList colonnes() const = 0;
    /**
        * @brief lierValeurs copie les attributs de l'entité dans une requête préparée,
        * dans l'ordre exact de colonnes()
        * @param requete la requête SQL préparée
        * @param entite l'entité dont on copie les attributs
        */
    virtual void lierValeurs(QSqlQuery &requete, const T &entite) const = 0;
    /**
         * @brief versEntite construit une entité à partir d'une ligne de résultat
         * @param ligne la ligne lue en base
         * @return un pointeur vers l'entité créée
         * @throws BaseDeDonneesException si une valeur lue est invalide
         */
    virtual std::shared_ptr<T> versEntite(const QSqlRecord &ligne) const = 0;
    /**
     * @brief nomEntite Permet de récuperer le nom du type de l'entité
     * @return retourne le nom de l'entité
     */
    virtual QString nomEntite() const= 0;
    /**
         * @brief lancerErreur transforme l'échec d'une requête en exception.
         * Une violation de contrainte SQLite (code 19) devient une ValidationException
         * au message français ; tout autre échec devient une BaseDeDonneesException.
         * Cette méthode ne retourne jamais.
         * @param contexte description de l'opération qui a échoué
         * @param erreur l'erreur renvoyée par la requête
         * @param suppression vrai si l'opération était un DELETE (adapte le message de clé étrangère)
         */
        [[noreturn]] void lancerErreur(const QString &contexte, const QSqlError &erreur, bool suppression) const{
            const QString texte = erreur.text();
            const bool contrainte = (erreur.nativeErrorCode().toInt() & 0xFF) == 19
                    || texte.contains("constraint failed", Qt::CaseInsensitive);
            if(contrainte){
                if(texte.contains("UNIQUE", Qt::CaseInsensitive)){
                    throw ValidationException(QObject::tr("%1 : un élément portant le même nom existe déjà.").arg(nomEntite()));
                }
                if(texte.contains("FOREIGN KEY", Qt::CaseInsensitive)){
                    if(suppression){
                        throw ValidationException(QObject::tr("%1 : suppression impossible, l'élément est encore utilisé ailleurs.").arg(nomEntite()));
                    }
                    throw ValidationException(QObject::tr("%1 : une référence est invalide (compte, catégorie ou devise inexistant).").arg(nomEntite()));
                }
                if(texte.contains("CHECK", Qt::CaseInsensitive)){
                    throw ValidationException(QObject::tr("%1 : une valeur est refusée par la base (montant, plafond ou type invalide).").arg(nomEntite()));
                }
                if(texte.contains("NOT NULL", Qt::CaseInsensitive)){
                    throw ValidationException(QObject::tr("%1 : un champ obligatoire est manquant.").arg(nomEntite()));
                }
                throw ValidationException(QObject::tr("%1 : donnée refusée par la base.").arg(nomEntite()));
            }
            throw BaseDeDonneesException(contexte,texte);
        }
};
#endif // SQLREPOSITORY_H
