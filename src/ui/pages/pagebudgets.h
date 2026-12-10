#ifndef PAGEBUDGETS_H
#define PAGEBUDGETS_H

#include "budgetservice.h"
#include "categorieservice.h"
#include "pagebase.h"

#include <QProgressBar>
#include <QTableWidget>

/** @brief Page de suivi des budgets avec barres de progression et alertes. */
class PageBudgets final : public PageBase
{
    Q_OBJECT

public:
    /** @brief Construit la page et injecte les services budgets et categories. */
    explicit PageBudgets(BudgetService *service,
                         CategorieService *categories,
                         QWidget *parent = nullptr);

    /** @brief Titre affiche dans la navigation. */
    QString titre() const override;

    /** @brief Recalcule les depenses et recharge le tableau. */
    void rafraichir() override;

private slots:
    /** @brief Ouvre le dialogue de creation d'un budget. */
    void ajouter();

    /** @brief Ouvre le dialogue de modification du budget selectionne. */
    void modifier();

    /** @brief Supprime le budget selectionne apres confirmation. */
    void supprimer();

private:
    /** @brief Identifiant du budget selectionne, ou 0. */
    int budgetSelectionne() const;

    BudgetService *m_service;
    CategorieService *m_serviceCategories;
    QTableWidget *m_tableau;
};

#endif // PAGEBUDGETS_H
