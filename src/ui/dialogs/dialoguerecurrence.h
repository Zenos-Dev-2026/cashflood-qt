#ifndef DIALOGUERECURRENCE_H
#define DIALOGUERECURRENCE_H

#include "core/types.h"
#include "models/categorie.h"
#include "models/compte.h"
#include "models/recurrence.h"
#include "ui/dialogs/dialoguebase.h"

#include <QVector>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QSpinBox;

/**
 * @brief Saisie d'une operation recurrente : quoi, combien, sur quel compte, a quel rythme.
 *
 * Un apercu en bas du formulaire annonce la prochaine echeance et, si la date
 * de debut est passee, le nombre d'operations qui seront rattrapees.
 */
class DialogueRecurrence final : public DialogueBase
{
    Q_OBJECT

public:
    DialogueRecurrence(const QVector<ComptePtr> &comptes,
                       const QVector<std::shared_ptr<Categorie>> &categories,
                       QWidget *parent = nullptr);

    /** @brief Pre-remplit le formulaire pour modifier une recurrence existante. */
    void charger(const RecurrencePtr &recurrence);

    /**
     * @brief Recurrence decrite par le formulaire.
     * @param id identifiant a conserver (0 pour une nouvelle)
     * @param nombreGenerees echeances deja creees a conserver
     */
    Recurrence recurrence(int id = 0, int nombreGenerees = 0, bool active = true) const;

protected:
    bool valider() override;

private:
    void remplirCategories();
    void mettreAJourApercu();
    TypeTransaction type() const;
    Frequence frequence() const;

    QVector<std::shared_ptr<Categorie>> m_categories;
    QComboBox *m_type;
    QLineEdit *m_libelle;
    QSpinBox *m_montant;
    QComboBox *m_compte;
    QComboBox *m_categorie;
    QComboBox *m_frequence;
    QDateEdit *m_debut;
    QCheckBox *m_avecFin;
    QDateEdit *m_fin;
    QLabel *m_apercu;
    int m_dejaGenerees = 0;
};

#endif // DIALOGUERECURRENCE_H
