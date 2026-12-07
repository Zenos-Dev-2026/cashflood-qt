#ifndef DIALOGUECOMPTE_H
#define DIALOGUECOMPTE_H

#include "models/compte.h"
#include "ui/dialogs/dialoguebase.h"

class QComboBox;
class QLineEdit;
class QSpinBox;

/**
 * @brief Fenetre de saisie d'un compte (creation ou modification).
 *
 * Le dialogue ne fait que collecter les valeurs : c'est PageComptes
 * qui appelle le service pour enregistrer.
 */
class DialogueCompte : public DialogueBase
{
    Q_OBJECT

public:
    /** @brief Construit un dialogue de creation de compte. */
    explicit DialogueCompte(QWidget *parent = nullptr);

    /** @brief Pre-remplit le dialogue pour modifier un compte existant. */
    void charger(const ComptePtr &compte);

    QString nom() const;
    TypeCompte type() const;
    qint64 soldeInitial() const;

protected:
    /** @brief Refuse un nom vide avant de fermer le dialogue. */
    bool valider() override;

private:
    QLineEdit *m_nom;
    QComboBox *m_type;
    QSpinBox *m_solde;
};

#endif // DIALOGUECOMPTE_H
