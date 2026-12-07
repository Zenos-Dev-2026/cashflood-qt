#ifndef CATEGORIE_H
#define CATEGORIE_H

#include "entite.h"

#include <QColor>
#include <QString>

/**
 * @brief Nature d'une categorie : determine le type de transactions acceptees.
 * Valeurs stockees en base : 0 = Revenu, 1 = Depense.
 */
enum class NatureCategorie { Revenu, Depense };

class Transaction;

/**
 * @brief Entite « Categorie » : nom, nature, couleur et icone.
 * Classe feuille de la hierarchie issue de Entite.
 */
class Categorie final : public Entite
{
public:
    /** @brief Construit une categorie ; l'identifiant 0 signifie « non persistee ». */
    explicit Categorie(int id = 0,
                       const QString &nom = QString(),
                       NatureCategorie nature = NatureCategorie::Depense,
                       const QColor &couleur = QColor(),
                       const QString &icone = QString());

    /** @brief Nom affiche de la categorie. */
    QString nom() const;

    /** @brief Nature de la categorie (revenu ou depense). */
    NatureCategorie nature() const;

    /** @brief Couleur associee, utilisee par les graphiques. */
    QColor couleur() const;

    /** @brief Nom de l'icone associee. */
    QString icone() const;

    /** @brief Modifie le nom (espaces de debut et de fin supprimes). */
    void setNom(const QString &nom);

    /** @brief Modifie la nature de la categorie. */
    void setNature(NatureCategorie nature);

    /** @brief Modifie la couleur associee. */
    void setCouleur(const QColor &couleur);

    /** @brief Modifie le nom de l'icone associee. */
    void setIcone(const QString &icone);

    /** @brief Nom obligatoire et longueur limitee ; erreur renseignee si fourni. */
    bool estValide(QString *erreur = nullptr) const override;

    /** @brief Description lisible utilisee dans les messages et le rapport. */
    QString description() const override;

    /** @brief Vrai si la transaction a la meme nature que la categorie. */
    bool accepte(const Transaction &transaction) const;

    /** @brief Texte affichable correspondant a une nature. */
    static QString natureVersTexte(NatureCategorie nature);

    /** @brief Convertit un texte (sans tenir compte de la casse) en nature. */
    static NatureCategorie texteVersNature(const QString &texte, bool *ok = nullptr);

private:
    QString m_nom;
    NatureCategorie m_nature;
    QColor m_couleur;
    QString m_icone;
};

#endif // CATEGORIE_H
