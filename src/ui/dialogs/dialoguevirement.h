#ifndef DIALOGUEVIREMENT_H
#define DIALOGUEVIREMENT_H

#include "models/compte.h"
#include "models/virement.h"
#include "ui/dialogs/dialoguebase.h"

#include <QVector>

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QSpinBox;
class TransactionService;

/** @brief Saisie d'un virement : de quel compte, vers quel compte, combien, quand. */
class DialogueVirement final : public DialogueBase
{
    Q_OBJECT

public:
    DialogueVirement(const QVector<ComptePtr> &comptes, const TransactionService *transactions,
                     QWidget *parent = nullptr);

    Virement virement() const;

protected:
    bool valider() override;

private:
    /** @brief Affiche le solde disponible du compte de depart. */
    void mettreAJourSolde();
    qint64 soldeSource() const;

    const TransactionService *m_transactions;
    QComboBox *m_source;
    QComboBox *m_destination;
    QSpinBox *m_montant;
    QDateEdit *m_date;
    QLineEdit *m_libelle;
    QLabel *m_solde;
};

#endif // DIALOGUEVIREMENT_H
