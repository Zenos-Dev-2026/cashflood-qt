#ifndef SAUVEGARDESERVICE_H
#define SAUVEGARDESERVICE_H

#include <QString>

/**
 * @brief Sauvegarde et restauration du fichier de la base SQLite.
 *
 * Sauvegarder produit une copie coherente de la base ouverte (VACUUM INTO,
 * ou copie du fichier si la version de SQLite ne le permet pas).
 * Restaurer remplace la base par une sauvegarde apres l'avoir verifiee ;
 * la base actuelle est d'abord copiee a cote (« copie de securite ») et remise
 * en place si quoi que ce soit echoue. Toutes les erreurs sont signalees par
 * une ValidationException ou une BaseDeDonneesException.
 */
class SauvegardeService
{
public:
    /** @brief Chemin du fichier de la base actuellement ouverte. */
    QString cheminBase() const;

    /** @brief Nom propose pour une nouvelle sauvegarde : cashflood_sauvegarde_20261210_2315.db */
    static QString nomPropose();

    /**
     * @brief Ecrit une copie de la base dans le fichier destination (remplace s'il existe).
     * @throws BaseDeDonneesException ou ValidationException en cas d'echec.
     */
    void sauvegarder(const QString &destination) const;

    /**
     * @brief Remplace la base par la sauvegarde indiquee, puis la rouvre.
     * @throws ValidationException si le fichier n'est pas une sauvegarde Cashflood valide
     *         (la base actuelle n'est alors pas touchee) ; BaseDeDonneesException si le
     *         remplacement echoue (la base actuelle est alors remise en place).
     */
    void restaurer(const QString &source);

    /** @brief Chemin de la copie de securite faite par la derniere restauration. */
    QString copieSecurite() const { return m_copieSecurite; }

    /** @brief Nombre de copies de securite gardees a cote de la base (les plus recentes). */
    static constexpr int COPIES_CONSERVEES = 3;

private:
    /** @brief Verifie qu'un fichier est une base SQLite intacte contenant les tables de Cashflood. */
    void verifier(const QString &chemin) const;
    /** @brief Remplace le fichier de la base (fermee) par une copie de source. */
    static bool remplacerFichier(const QString &source, const QString &cible);

    QString m_copieSecurite;
};

#endif // SAUVEGARDESERVICE_H
