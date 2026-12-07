#ifndef CARTEBUDGET_H
#define CARTEBUDGET_H

#include "budget.h"

#include <QLabel>
#include <QProgressBar>
#include <QWidget>

/** @brief Carte graphique d'un budget : titre, plafond et barre de progression coloree. */
class CarteBudget final : public QWidget
{
public:
    /** @brief Construit la carte vide. */
    explicit CarteBudget(QWidget *parent = nullptr);

    /** @brief Affiche le budget et le montant deja depense. */
    void afficher(const Budget &budget, qint64 depense);

private:
    QLabel *m_titre;
    QLabel *m_detail;
    QProgressBar *m_barre;
};

#endif // CARTEBUDGET_H
