#ifndef DIALOGUEBUDGET_H
#define DIALOGUEBUDGET_H

#include "budget.h"
#include "categorie.h"
#include "dialoguebase.h"

#include <QComboBox>
#include <QDateEdit>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QVector>

#include <memory>

/** @brief Dialogue de creation / modification d'un budget et du choix de ses categories. */
class DialogueBudget final : public DialogueBase
{
public:
    /** @brief Construit le formulaire et coche les categories deja couvertes. */
    explicit DialogueBudget(const Budget &budget,
                            const QVector<std::shared_ptr<Categorie> > &categories,
                            QWidget *parent = nullptr);

    /** @brief Budget saisi, avec les categories cochees. */
    Budget budget() const;

protected:
    /** @brief Verifie le budget saisi avant fermeture. */
    bool valider() override;

private:
    QLineEdit *m_nom;
    QSpinBox *m_plafond;
    QComboBox *m_periode;
    QDateEdit *m_dateDebut;
    QListWidget *m_categories;
    int m_id;
};

#endif // DIALOGUEBUDGET_H
