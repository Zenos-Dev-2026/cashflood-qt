#ifndef DIALOGUEVIREMENTS_H
#define DIALOGUEVIREMENTS_H

#include <QDialog>

class CompteService;
class QPushButton;
class QTableWidget;
class TransactionService;
class VirementService;

/** @brief Historique des virements, avec « Nouveau virement » et « Annuler le virement ». */
class DialogueVirements final : public QDialog
{
    Q_OBJECT

public:
    DialogueVirements(VirementService *virements, CompteService *comptes,
                      const TransactionService *transactions, QWidget *parent = nullptr);

private slots:
    void nouveau();
    void annuler();

private:
    void rafraichir();

    VirementService *m_virements;
    CompteService *m_comptes;
    const TransactionService *m_transactions;
    QTableWidget *m_table;
    QPushButton *m_boutonAnnuler;
};

#endif // DIALOGUEVIREMENTS_H
