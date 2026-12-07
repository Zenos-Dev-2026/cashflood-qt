#ifndef TYPES_H
#define TYPES_H

/**
 * @file types.h
 * @brief Enumerations partagees par toutes les couches du projet.
 */

/**
 * @brief Nature d'un compte, telle qu'elle est stockee en base.
 */
enum class TypeCompte {
    MobileMoney  = 0,
    Epargne      = 1,
    Portefeuille = 2,
    Banque       = 3,
    Autre        = 4
};

/**
 * @brief Sens d'un mouvement d'argent : entree ou sortie.
 */
enum class TypeTransaction {
    Revenu  = 0,
    Depense = 1
};

#endif // TYPES_H
