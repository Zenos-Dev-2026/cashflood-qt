#ifndef DIALOGUEDEVISES_H
#define DIALOGUEDEVISES_H

#include <QDialog>

class ConvertisseurDevises;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QTableWidget;

/**
 * @brief Convertisseur de devises et gestion des taux de change.
 *
 * En haut, une conversion instantanee entre deux devises quelconques ;
 * en bas, les taux connus (parites fixes et taux saisis) et la saisie d'un taux.
 */
class DialogueDevises final : public QDialog
{
    Q_OBJECT

public:
    explicit DialogueDevises(ConvertisseurDevises *convertisseur, QWidget *parent = nullptr);

    /** @brief Liste deroulante de toutes les devises, avec recherche par code ou par nom. */
    static QComboBox *creerListeDevises(QWidget *parent);

private slots:
    void convertir();
    void inverser();
    void enregistrerTaux();
    void proposerTauxActuel();

private:
    void remplirTableTaux();

    ConvertisseurDevises *m_convertisseur;
    QDoubleSpinBox *m_montant;
    QComboBox *m_de;
    QComboBox *m_vers;
    QLabel *m_resultat;
    QLabel *m_detail;
    QTableWidget *m_taux;
    QComboBox *m_deviseTaux;
    QDoubleSpinBox *m_valeurTaux;
};

#endif // DIALOGUEDEVISES_H
