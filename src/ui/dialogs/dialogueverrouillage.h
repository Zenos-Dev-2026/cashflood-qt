#ifndef DIALOGUEVERROUILLAGE_H
#define DIALOGUEVERROUILLAGE_H

#include <QDialog>

class CodePinService;
class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;

/**
 * @brief Ecran de saisie du code PIN.
 *
 * Mode Ouverture : affiche au demarrage, « Quitter » ferme l'application.
 * Mode Confirmation : redemande le code avant une action sensible
 * (desactiver ou changer le PIN). Un code faux fait trembler le champ ;
 * apres 5 erreurs, la saisie est bloquee 30 secondes.
 */
class DialogueVerrouillage final : public QDialog
{
    Q_OBJECT

public:
    enum class Mode { Ouverture, Confirmation };

    DialogueVerrouillage(const CodePinService *pins, Mode mode, QWidget *parent = nullptr);

private slots:
    void verifier();
    void decompter();

private:
    void secouer();

    static constexpr int ESSAIS_AVANT_BLOCAGE = 5;
    static constexpr int SECONDES_BLOCAGE = 30;

    const CodePinService *m_pins;
    QLineEdit *m_champ;
    QLabel *m_message;
    QPushButton *m_valider;
    QTimer *m_minuterie;
    int m_erreurs = 0;
    int m_secondesRestantes = 0;
};

#endif // DIALOGUEVERROUILLAGE_H
