#ifndef DIALOGUEOBJECTIF_H
#define DIALOGUEOBJECTIF_H

#include "models/compte.h"
#include "models/objectifepargne.h"
#include "ui/dialogs/dialoguebase.h"

#include <QVector>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QSpinBox;

/** @brief Saisie d'un objectif d'epargne : nom, montant, compte et date limite facultative. */
class DialogueObjectif final : public DialogueBase
{
    Q_OBJECT

public:
    explicit DialogueObjectif(const QVector<ComptePtr> &comptes, QWidget *parent = nullptr);

    void charger(const ObjectifPtr &objectif);
    ObjectifEpargne objectif(int id = 0) const;

protected:
    bool valider() override;

private:
    QLineEdit *m_nom;
    QSpinBox *m_montant;
    QComboBox *m_compte;
    QCheckBox *m_avecDate;
    QDateEdit *m_date;
};

#endif // DIALOGUEOBJECTIF_H
