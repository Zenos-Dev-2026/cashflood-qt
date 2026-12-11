#ifndef ICONESNAVIGATION_H
#define ICONESNAVIGATION_H

#include <QIcon>

/**
 * @brief Fabrique des icones de la barre laterale, dessinees en code avec QPainter.
 *
 * Aucune image externe : chaque icone est un trace vectoriel simple, rendu en
 * deux versions (normale et selectionnee) pour suivre l'etat de la navigation.
 */
class IconesNavigation final
{
public:
    enum class Forme { TableauDeBord, Comptes, Transactions, Categories, Budgets, Recurrences,
                       Objectifs, Bourse, Parametres };

    /** @brief Cree l'icone de la forme demandee. */
    static QIcon creer(Forme forme);

    /** @brief Icone de l'application : un « $ » Pine sur un carre arrondi vert Neon. */
    static QIcon logo();

    IconesNavigation() = delete;   // classe utilitaire : jamais instanciee

private:
    static QPixmap dessiner(Forme forme, const QColor &couleur);
};

#endif // ICONESNAVIGATION_H
