#ifndef PAGETRANSACTIONS_H
#define PAGETRANSACTIONS_H

#include "ui/pagebase.h"

#include "models/filtretransaction.h"

class CompteService;
class TransactionService;
class CategorieService;
class PanneauRecherche;
class QLabel;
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
                     CategorieService *categories,
                     QWidget *parent = nullptr);

    void rafraichir() override;
    QString titre() const override;

signals:
    /** @brief Emis apres un ajout, une modification, une suppression ou un import. */
    void transactionsModifiees();

private slots:
    void ajouterTransaction();
    void modifierTransaction();
    void supprimerTransaction();
    /** @brief Exporte les transactions affichees (filtre compris) en CSV, JSON ou XML. */
    void exporterTransactions();
    /** @brief Importe des transactions depuis un CSV, apres validation de tout le fichier. */
    void importerTransactions();
    void mettreAJourBoutons();
    /** @brief Recoit le filtre du panneau de recherche et met la table a jour. */
    void appliquerFiltre(const FiltreTransaction &filtre);

private:
    int idSelectionne() const;
    void selectionnerId(int id);
    /** @brief Remplit la table avec les transactions qui correspondent au filtre. */
    void remplirTable();

    CompteService *m_comptes;
    TransactionService *m_transactions;
    CategorieService *m_categories;

    PanneauRecherche *m_recherche;
    QLabel *m_messageFiltre;
    FiltreTransaction m_filtre;

    QTableWidget *m_table;
    QPushButton *m_boutonAjouter;
    QPushButton *m_boutonModifier;
    QPushButton *m_boutonSupprimer;
    QPushButton *m_boutonFiltres;
    QPushButton *m_boutonExporter;
    QPushButton *m_boutonImporter;
};

#endif // PAGETRANSACTIONS_H
