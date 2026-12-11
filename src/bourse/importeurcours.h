#ifndef IMPORTEURCOURS_H
#define IMPORTEURCOURS_H

#include "bourse/pointcours.h"

#include <QString>

/**
 * @brief Lit un historique de cours au format CSV.
 *
 * Formats reconnus d'apres la ligne d'en-tete :
 *  - Stooq / Yahoo Finance : « Date,Open,High,Low,Close[,Adj Close],Volume » ;
 *  - tableur francais (BRVM...) : « Date;Cours » ou « Date;...;Clôture », virgule decimale.
 * La colonne de cours retenue est, par ordre de preference : Adj Close, Clôture,
 * Close, Cours, Dernier, Prix. Les dates peuvent etre en AAAA-MM-JJ ou JJ/MM/AAAA.
 */
class ImporteurCours
{
public:
    /** @throws ValidationException si le fichier est illisible ou ne contient aucun cours. */
    SerieCours lireFichier(const QString &chemin);
    /** @throws ValidationException si le texte ne contient aucun cours exploitable. */
    SerieCours lireTexte(const QString &texte);

    /** @brief Lignes ignorees lors de la derniere lecture (date ou cours illisible). */
    int lignesIgnorees() const { return m_ignorees; }

private:
    static QString normaliser(const QString &entete);
    static QDate lireDate(const QString &texte);
    static bool lireNombre(QString texte, bool virguleDecimale, double *valeur);

    int m_ignorees = 0;
};

#endif // IMPORTEURCOURS_H
