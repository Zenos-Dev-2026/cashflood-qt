#ifndef COURSREPOSITORY_H
#define COURSREPOSITORY_H

#include "bourse/pointcours.h"

/**
 * @brief Historique des cours (table « cours », cle (titre, date)).
 * Une serie se lit et s'ecrit d'un bloc : ce n'est pas une entite, d'ou une
 * classe dediee plutot qu'un IRepository<T>.
 */
class CoursRepository
{
public:
    /** @brief Cours du titre, du plus ancien au plus recent. */
    SerieCours cours(int instrumentId) const;

    /**
     * @brief Ajoute les points (un point a une date deja connue est remplace).
     * Tout est ecrit dans une seule transaction SQL.
     * @return nombre de points enregistres.
     * @throws BaseDeDonneesException en cas d'echec (rien n'est alors ecrit).
     */
    int enregistrer(int instrumentId, const SerieCours &points);
};

#endif // COURSREPOSITORY_H
