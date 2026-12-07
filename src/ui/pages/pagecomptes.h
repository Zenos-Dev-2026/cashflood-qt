#ifndef PAGECOMPTES_H
#define PAGECOMPTES_H

#include "ui/pagebase.h"

class CompteService;
class TransactionService;
class QPushButton;
class QTableWidget;

/**
 * @brief Page de gestion des comptes.
 *
 * Affiche la liste des comptes avec leur solde calcule par
 * TransactionService, et permet de les ajouter, modifier,
 * supprimer et reorganiser.
 */
class PageComptes : public PageBase
{
    Q_OBJECT

public:
    PageComptes(CompteService *comptes,
                TransactionService *transactions,
                QWidget *parent = nullptr);

    void rafraichir() override;
    QString titre() const override;

private slots:
    void ajouterCompte();
    void modifierCompte();
    void supprimerCompte();
    void monterCompte();
    void descendreCompte();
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
    QPushButton *m_boutonMonter;
    QPushButton *m_boutonDescendre;
};

#endif // PAGECOMPTES_H
