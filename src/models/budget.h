#ifndef BUDGET_H
#define BUDGET_H

#include "entite.h"

#include <QDate>
#include <QPair>
#include <QSet>
#include <QString>

/**
 * @brief Periode de renouvellement d'un budget.
 * Valeurs stockees en base : 0 = Hebdomadaire, 1 = Mensuelle, 2 = Annuelle.
 */
enum class Periode { Hebdomadaire, Mensuelle, Annuelle };

/** @brief Etat du suivi d'un budget : alerte a partir de 80 %, depasse a 100 %. */
enum class EtatBudget { Ok, Alerte, Depasse };

/**
 * @brief Entite « Budget » : plafond, periode, date de debut et categories couvertes.
 * Les montants sont des entiers en unite mineure de la devise du budget.
 */
class Budget final : public Entite
{
public:
    /** @brief Construit un budget ; l'identifiant 0 signifie « non persiste ». */
    explicit Budget(int id = 0,
                    const QString &nom = QString(),
                    qint64 plafond = 0,
                    Periode periode = Periode::Mensuelle,
                    const QDate &dateDebut = QDate::currentDate());

    /** @brief Nom affiche du budget. */
    QString nom() const;

    /** @brief Plafond en unite mineure de la devise du budget. */
    qint64 plafond() const;

    /** @brief Periode de renouvellement. */
    Periode periode() const;

    /** @brief Date de depart du calcul des periodes. */
    QDate dateDebut() const;

    /** @brief Identifiants des categories couvertes par le budget. */
    QSet<int> categorieIds() const;

    /** @brief Modifie le nom (espaces de debut et de fin supprimes). */
    void setNom(const QString &nom);

    /** @brief Modifie le plafond (en unite mineure). */
    void setPlafond(qint64 plafond);

    /** @brief Modifie la periode de renouvellement. */
    void setPeriode(Periode periode);

    /** @brief Modifie la date de depart des periodes. */
    void setDateDebut(const QDate &dateDebut);

    /** @brief Remplace l'ensemble des categories couvertes. */
    void setCategorieIds(const QSet<int> &ids);

    /** @brief Ajoute une categorie au budget si son identifiant est valide. */
    void ajouterCategorie(int categorieId);

    /** @brief Retire une categorie du budget. */
    void retirerCategorie(int categorieId);

    /** @brief Nom non vide, plafond positif, date valide et au moins une categorie. */
    bool estValide(QString *erreur = nullptr) const override;

    /** @brief Description lisible utilisee dans les messages et le rapport. */
    QString description() const override;

    /** @brief Intervalle [debut ; fin] de la periode contenant la date de reference. */
    QPair<QDate, QDate> periodeCourante(const QDate &reference = QDate::currentDate()) const;

    /** @brief Vrai si le budget couvre la categorie donnee. */
    bool couvre(int categorieId) const;

    /** @brief Ratio depense / plafond, 0 si le plafond est nul. */
    double taux(qint64 depense) const;

    /** @brief Etat du budget pour une depense donnee. */
    EtatBudget etat(qint64 depense) const;

    /** @brief Texte affichable correspondant a une periode. */
    static QString periodeVersTexte(Periode periode);

    /** @brief Convertit un texte (sans tenir compte de la casse) en periode. */
    static Periode texteVersPeriode(const QString &texte, bool *ok = nullptr);

    /** @brief Texte affichable correspondant a un etat de budget. */
    static QString etatVersTexte(EtatBudget etat);

private:
    /** @brief Ajoute des mois en conservant un jour valide (sans API posterieure a Qt 5.12). */
    static QDate ajouterMois(const QDate &date, int nombreMois);

    /** @brief Ajoute des annees en conservant un jour valide (29 fevrier inclus). */
    static QDate ajouterAnnees(const QDate &date, int nombreAnnees);

    /** @brief Division entiere « plancher », y compris pour les nombres negatifs. */
    static int divisionPlancher(int numerateur, int denominateur);

    QString m_nom;
    qint64 m_plafond;
    Periode m_periode;
    QDate m_dateDebut;
    QSet<int> m_categorieIds;
};

#endif // BUDGET_H
