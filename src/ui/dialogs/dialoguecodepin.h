#ifndef DIALOGUECODEPIN_H
#define DIALOGUECODEPIN_H

#include "ui/dialogs/dialoguebase.h"

class QLineEdit;

/** @brief Saisie d'un nouveau code PIN, tape deux fois pour eviter une faute de frappe. */
class DialogueCodePin final : public DialogueBase
{
    Q_OBJECT

public:
    explicit DialogueCodePin(QWidget *parent = nullptr);

    QString code() const;

protected:
    bool valider() override;

private:
    QLineEdit *m_code;
    QLineEdit *m_confirmation;
};

#endif // DIALOGUECODEPIN_H
