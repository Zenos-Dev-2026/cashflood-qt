#ifndef PAGETRANSACTIONS_H
#define PAGETRANSACTIONS_H

#include "ui/pagebase.h"

class CompteService;
class TransactionService;
class QPushButton;
class QTableWidget;

/**
 * @brief Page de gestion des transactions.
 *
 * Affiche toutes les transactions, la plus recente en haut. Le montant
 * affiche vient de impactSur() : le signe depend du type reel de l'objet,
 * pas d'un test dans l'interface.
 */
class PageTransactions : public PageBase
{
    Q_OBJECT

public:
    PageTransactions(CompteService *comptes,
                     TransactionService *transactions,
                     QWidget *parent = nullptr);

    void rafraichir() override;
    QString titre() const override;

private slots:
    void ajouterTransaction();
    void modifierTransaction();
    void supprimerTransaction();
    void mettreAJourBoutons();

private:
    int idSelectionne() const;
    void selectionnerId(int id);

    CompteService *m_comptes;
    TransactionService *m_transactions;

    QTableWidget *m_table;
    QPushButton *m_boutonAjouter;
    QPushButton *m_boutonModifier;
    QPushButton *m_boutonSupprimer;
};

#endif // PAGETRANSACTIONS_H
