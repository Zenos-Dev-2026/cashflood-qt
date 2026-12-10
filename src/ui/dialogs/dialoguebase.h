#ifndef DIALOGEBASE_H
#define DIALOGEBASE_H

#include <QDialog>

class QDialogButtonBox;
class QVBoxLayout;

/**
 * @brief Base commune aux dialogues de saisie.
 *
 * Fournit les boutons Valider / Annuler et ne ferme le dialogue que si
 * valider() renvoie true. Les classes filles posent leurs champs dans
 * m_contenu : elles n'ont jamais a reconstruire les boutons.
 */
class DialogueBase : public QDialog
{
    Q_OBJECT

public:
    /** @brief Construit un dialogue vide, sans bouton de validation actif. */
    explicit DialogueBase(QWidget *parent = nullptr);

protected:
    /**
     * @brief Verifie la saisie avant de fermer le dialogue.
     * @return true si la saisie est acceptable, false pour rester ouvert.
     */
    virtual bool valider() = 0;

    /** @brief Zone ou les classes filles posent leurs champs. */
    QVBoxLayout *m_contenu;

private slots:
    /** @brief Appelle valider() puis accepte seulement en cas de succes. */
    void surValidation();

private:
    QDialogButtonBox *m_boutons;
};

#endif // DIALOGEBASE_H
