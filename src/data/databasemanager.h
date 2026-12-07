#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H
#include <QString>
/**
 * @brief DatabaseManager classe chargée des différentes interactions avec
 * la base de données (singleton de Meyers, non copiable)
 */
class DatabaseManager
{
private:
    /**
     * @brief DatabaseManager Constructeur sans paramètre
     */
    DatabaseManager();
    /**
     * @brief Empêche la copie à l'initialisation
     */
    DatabaseManager(const DatabaseManager&) = delete;
    /**
     * @brief Empêche l'affectation par copie
     */
    DatabaseManager& operator=(const DatabaseManager&) = delete;
    /**
     * @brief Destructeur : ferme la base seulement si l'application Qt existe encore.
     * Pendant la destruction des objets statiques, après la fin de QApplication, les
     * structures internes de QtSql peuvent déjà être détruites : on n'y touche plus.
     * La fermeture propre doit donc être demandée explicitement avec fermer().
     */
    ~DatabaseManager();
    /**
     * @brief cheminParDefaut renvoie le chemin complet du fichier
     * dans le dossier application
     * @return retourne un chemin vers le fichier de l'application
     */
    QString cheminParDefaut() const;
    /**
     * @brief creerSchema permet la création de toutes les tables
     * avec leur index
     */
    void creerSchema();
    /**
     * @brief insererDonneesInitiales permet d'insérer les données initiales des catégories
     * par défaut, des devises et du taux fixe XOF/EUR
     */
    void insererDonneesInitiales();
    /**
     * @brief executer permet d'exécuter les instructions sql fixes sans variables.
     * @param instruction contient l'instruction sql
     * @param contexte décrit le contexte d'exécution
     */
    void executer(const QString &instruction, const QString &contexte);
    /**
     * @brief ouvrirConnexion permet d'ouvrir la connexion à la base de données SQL. Lance une BaseDeDonneesException en cas d'échec.
     * @param chemin est le chemin du fichier de base
     */
    void ouvrirConnexion(const QString &chemin="");
    /**
     * @brief activerClesEtrangeres elle permet l'activation des différentes clés étrangères
     */
    void activerClesEtrangeres();
    /**
     * @brief m_ouverte booléen utilisé pour vérifier
     * si la base est ouverte
     */
    bool m_ouverte = false;
    /**
     * @brief m_baseRecreee utilisé en cas de recréation de base de données
     * pour affirmer que cela est fait convenablement
     */
    bool m_baseRecreee = false;
    /**
     * @brief m_copieSauvegarde utilisée dans le but d'avoir une copie du chemin vers la base recréée
     */
    QString m_copieSauvegarde;
    /**
     * @brief m_profondeurTransaction nombre de commencerTransaction() non encore
     * terminés. Seul le niveau 0 ouvre et ferme réellement la transaction SQL.
     */
    int m_profondeurTransaction = 0;
    /**
     * @brief m_annulationDemandee vrai si un niveau interne a été annulé :
     * le niveau le plus extérieur annulera alors toute la transaction.
     */
    bool m_annulationDemandee = false;
    /**
     * @brief VERSION_SCHEMA version écrite dans PRAGMA user_version à la création
     * (2 : le schéma contient les contraintes CHECK sur les types énumérés)
     */
    static constexpr int VERSION_SCHEMA = 2;
public:
    /**
     * @brief baseRecreee permet de vérifier si une base a été recréée ou non
     * @return renvoie un booléen affirmant ou non la recréation de la base
     */
    bool baseRecreee() const{
        return m_baseRecreee;
    }
    /**
     * @brief copieSauvegarde donne le chemin du fichier renommé après la recréation de la base
     * @return un chemin vers l'ancienne base corrompue
     */
    QString copieSauvegarde() const{
        return m_copieSauvegarde;
    }
    /**
     * @brief instance Méthode statique qui renvoie une référence vers le gestionnaire
     * @return retourne une référence vers l'unique instance du gestionnaire
     */
    static DatabaseManager& instance() ;

    /**
     * @brief ouvrir Permet d'ouvrir la base de données et lance une exception BaseDeDonneesException si le processus échoue.
     * Elle ne doit être appelée qu'une fois au démarrage.
     * Lance un mécanisme de récupération lorsque les trois conditions suivantes sont réunies:
     * @li l'appelant n'a pas fourni de chemin, donc c'est le fichier par défaut ;
     * @li SQLite signale que le fichier n'est pas une base ou qu'elle est corrompue
     *     (codes 26 et 11), à la lecture de l'en-tête ou lors de PRAGMA quick_check ;
     * @li la récupération n'a lieu qu'une seule fois par ouverture.
     * @param chemin le chemin du fichier de la base, optionnel. Il est mis à vide pour désigner le fichier
     * par défaut
     * @throws Lance une BaseDeDonneesException en cas d'échec d'opération sur la base de données
     */
    void ouvrir(const QString &chemin="");

    /**
     * @brief fermer permet de fermer la base de données. Sans effet si elle est déjà
     * fermée (appel répétable). Ne lance aucune exception.
     * À appeler explicitement avant la fin de l'application.
     */
    void fermer();
    /**
     * @brief commencerTransaction ouvre une transaction, ou entre dans un niveau
     * imbriqué si une transaction est déjà en cours (pas de second BEGIN).
     * En cas d'échec lance une BaseDeDonneesException
     */
    void commencerTransaction();
    /**
     * @brief validerTransaction termine un niveau. Le COMMIT n'a lieu qu'en sortant du
     * niveau le plus extérieur ; si un niveau interne a été annulé, tout est annulé et
     * une BaseDeDonneesException est lancée. En cas d'échec lance une BaseDeDonneesException
     */
    void validerTransaction();
    /**
     * @brief annulerTransaction termine un niveau en l'annulant. À un niveau imbriqué,
     * l'annulation est mémorisée et le ROLLBACK a lieu au niveau le plus extérieur.
     * En cas d'échec lance une BaseDeDonneesException
     */
    void annulerTransaction();
    /**
     * @brief annulerTransactionSecurise comme annulerTransaction() mais n'envoie jamais
     * d'exception : à utiliser dans les blocs catch pour ne pas masquer l'erreur d'origine.
     */
    void annulerTransactionSecurise();
    /**
     * @brief reinitialiserDonnees vide toutes les tables, remet les identifiants à zéro puis
     * réinsère les données initiales (catégories par défaut, devises, taux fixe), le tout dans
     * une seule transaction : en cas d'échec rien n'est modifié.
     * Utilisable à l'intérieur d'une transaction déjà ouverte.
     * @throws BaseDeDonneesException si la base est fermée ou en cas d'échec
     */
    void reinitialiserDonnees();
    /**
     * @brief estOuverte permet de vérifier si la base est ouverte
     * @return vrai si la connexion est ouverte et faux si elle est fermée
     */
    bool estOuverte() const;
};

#endif // DATABASEMANAGER_H
