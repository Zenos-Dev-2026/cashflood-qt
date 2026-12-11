#ifndef PAGECOMPTES_H
#define PAGECOMPTES_H

#include "ui/pagebase.h"

class CompteService;
class TransactionService;
class VirementService;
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

    /** @brief Affiche le bouton « Virements… » qui ouvre l'historique des virements. */
    void activerVirements(VirementService *virements);
    QString titre() const override;

private slots:
    void ajouterCompte();
    void modifierCompte();
    void supprimerCompte();
    void monterCompte();
    void descendreCompte();
    void mettreAJourBoutons();
    void ouvrirVirements();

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
    QPushButton *m_boutonVirements;
    VirementService *m_virements = nullptr;
};

#endif // PAGECOMPTES_H
