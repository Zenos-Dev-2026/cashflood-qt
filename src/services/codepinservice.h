#ifndef CODEPINSERVICE_H
#define CODEPINSERVICE_H

#include <QString>

/**
 * @brief Code PIN qui protege l'ouverture de l'application.
 *
 * Le code n'est jamais enregistre en clair : seule son empreinte SHA-256,
 * calculee avec un sel aleatoire propre a l'installation, est gardee dans
 * les reglages (QSettings). Le PIN protege l'acces a l'interface ; il ne
 * chiffre pas le fichier de la base.
 */
class CodePinService
{
public:
    static constexpr int LONGUEUR_MIN = 4;
    static constexpr int LONGUEUR_MAX = 8;

    /** @brief Vrai si un code PIN est defini. */
    bool estActive() const;

    /** @brief Vrai si le texte est un PIN acceptable : 4 a 8 chiffres. */
    static bool estFormatValide(const QString &pin);

    /**
     * @brief Definit (ou remplace) le code PIN.
     * @throws ValidationException si le format est invalide.
     */
    void definir(const QString &pin);

    /** @brief Compare le texte saisi au code enregistre (faux si aucun code). */
    bool verifier(const QString &pin) const;

    /** @brief Supprime le code PIN : l'application s'ouvre de nouveau sans code. */
    void desactiver();

    /** @brief Nombre de tours de hachage : rend l'essai des 10^4 a 10^8 codes possibles tres lent. */
    static constexpr int ITERATIONS = 100000;

private:
    /** @brief Empreinte des PIN definis avant la version 2 (un seul tour), encore reconnue. */
    static QString empreinte(const QString &sel, const QString &pin);
    /** @brief Empreinte actuelle : SHA-256 sale, repete ITERATIONS fois. */
    static QString empreinteRenforcee(const QString &sel, const QString &pin);
};

#endif // CODEPINSERVICE_H
