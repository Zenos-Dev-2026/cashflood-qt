#ifndef DIALOGUECATEGORIE_H
#define DIALOGUECATEGORIE_H

#include "categorie.h"
#include "dialoguebase.h"

#include <QComboBox>
#include <QLineEdit>

/** @brief Dialogue de creation / modification d'une categorie. */
class DialogueCategorie final : public DialogueBase
{
    Q_OBJECT

public:
    /** @brief Construit le formulaire et le remplit avec la categorie donnee. */
    explicit DialogueCategorie(const Categorie &categorie = Categorie(), QWidget *parent = nullptr);

    /** @brief Categorie saisie, avec l'identifiant d'origine. */
    Categorie categorie() const;

protected:
    /** @brief Verifie le nom et le format de la couleur avant fermeture. */
    bool valider() override;

private slots:
    /** @brief Ouvre le selecteur de couleur et reporte le choix. */
    void choisirCouleur();

private:
    QLineEdit *m_nom;
    QComboBox *m_nature;
    QLineEdit *m_couleur;
    QLineEdit *m_icone;
    int m_id;
};

#endif // DIALOGUECATEGORIE_H
