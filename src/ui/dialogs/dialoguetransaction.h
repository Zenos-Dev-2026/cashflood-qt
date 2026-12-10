#ifndef DIALOGUETRANSACTION_H
#define DIALOGUETRANSACTION_H

#include "models/categorie.h"
#include "core/types.h"
#include "models/compte.h"
#include "models/transaction.h"
#include "ui/dialogs/dialoguebase.h"

#include <QDate>
#include <QVector>

class QComboBox;
class QDateEdit;
class QLineEdit;
class QSpinBox;

/**
 * @brief Fenetre de saisie d'une transaction.
 *
 * Le type (Revenu / Depense) est fige a la creation : Revenu et Depense
 * sont deux classes differentes, on ne transforme pas l'une en l'autre.
 */
class DialogueTransaction : public DialogueBase
{
    Q_OBJECT

public:
    /**
     * @brief Construit le dialogue avec la liste des comptes disponibles.
     * @param comptes Comptes proposes dans la liste deroulante.
     */
    explicit DialogueTransaction(const QVector<ComptePtr> &comptes,
                                 QWidget *parent = nullptr);

    /**
     * @brief Fournit les categories enregistrees. Seules celles dont la nature
     * correspond au type choisi (Revenu ou Depense) sont proposees.
     */
    void definirCategories(const QVector<std::shared_ptr<Categorie>> &categories);

    /** @brief Pre-remplit le dialogue pour modifier une transaction. */
    void charger(const TransactionPtr &transaction);

    TypeTransaction type() const;
    int compteId() const;
    int categorieId() const;
    qint64 montant() const;
    QDate date() const;
    QString libelle() const;

protected:
    /** @brief Refuse un montant nul et un libelle vide. */
    bool valider() override;

private:
    /** @brief Remplit la liste des categories selon le type selectionne. */
    void remplirCategories();

    QVector<std::shared_ptr<Categorie>> m_categories;
    QComboBox *m_type;
    QComboBox *m_compte;
    QComboBox *m_categorie;
    QSpinBox *m_montant;
    QDateEdit *m_date;
    QLineEdit *m_libelle;
};

#endif // DIALOGUETRANSACTION_H
