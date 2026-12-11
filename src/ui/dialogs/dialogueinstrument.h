#ifndef DIALOGUEINSTRUMENT_H
#define DIALOGUEINSTRUMENT_H

#include "bourse/instrument.h"
#include "ui/dialogs/dialoguebase.h"

class QComboBox;
class QLineEdit;

/** @brief Ajout d'un titre a suivre : symbole, nom et devise de cotation. */
class DialogueInstrument final : public DialogueBase
{
    Q_OBJECT

public:
    explicit DialogueInstrument(QWidget *parent = nullptr);

    Instrument instrument() const;

protected:
    bool valider() override;

private:
    QLineEdit *m_symbole;
    QLineEdit *m_nom;
    QComboBox *m_devise;
};

#endif // DIALOGUEINSTRUMENT_H
