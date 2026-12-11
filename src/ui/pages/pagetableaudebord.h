#ifndef PAGETABLEAUDEBORD_H
#define PAGETABLEAUDEBORD_H

#include "budgetservice.h"
#include "categorieservice.h"
#include "pagebase.h"

#include <QLabel>
#include <QScrollArea>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include <QtGlobal>

// Qt 5 place les classes Charts dans l'espace de noms QtCharts, Qt 6 non.
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
class QChartView;
using VueGraphique = QChartView;
#else
namespace QtCharts {
class QChartView;
}
using VueGraphique = QtCharts::QChartView;
#endif

class CarteBudget;
class CarteIndicateur;

/**
 * @brief Bonus de la partie C : tableau de bord.
 * Deux graphiques (depenses par categorie et suivi des budgets) et une carte par budget.
 * Fichier isole dans bonus_c.pri : retirer l'include suffit a desactiver le bonus.
 */
class PageTableauDeBord final : public PageBase
{
public:
    /** @brief Construit les graphiques et injecte les services budgets et categories. */
    explicit PageTableauDeBord(BudgetService *budgets,
                               CategorieService *categories,
                               QWidget *parent = nullptr);

    /** @brief Titre affiche dans la navigation. */
    QString titre() const override;

    /** @brief Recalcule le resume, les graphiques et les cartes. */
    void rafraichir() override;

private:
    /** @brief Reconstruit le camembert des depenses du mois par categorie. */
    void rafraichirCamembert();

    /** @brief Reconstruit l'histogramme de consommation des budgets. */
    void rafraichirBudgets();

    /** @brief Reconstruit la liste des cartes de budget. */
    void rafraichirCartes();

    /** @brief Applique les couleurs du theme courant (fond, textes, axes) a un graphique. */
    void habillerGraphique(VueGraphique *vue);

    BudgetService *m_serviceBudgets;
    CategorieService *m_serviceCategories;
    CarteIndicateur *m_carteRevenus;
    CarteIndicateur *m_carteDepenses;
    CarteIndicateur *m_carteSolde;
    CarteIndicateur *m_carteBudgets;
    QTabWidget *m_onglets;
    VueGraphique *m_vueCamembert;
    VueGraphique *m_vueBudgets;
    QScrollArea *m_defilement;
    QWidget *m_conteneurCartes;
    QVBoxLayout *m_dispositionCartes;
    QVector<CarteBudget *> m_cartes;
    /** @brief Message affiche a la place des cartes quand aucun budget n'existe. */
    QLabel *m_aucunBudget = nullptr;
};

#endif // PAGETABLEAUDEBORD_H
