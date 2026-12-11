#ifndef CONSEILLERINVESTISSEMENT_H
#define CONSEILLERINVESTISSEMENT_H

#include "bourse/simulateurmontecarlo.h"

#include <QString>
#include <QStringList>

#include <vector>

/** @brief Reponses au questionnaire de profil d'investisseur. */
class ProfilInvestisseur
{
public:
    /** @brief Reaction annoncee si le placement perd 20 % en quelques mois. */
    enum class Reaction { Vendre, Attendre, Racheter };

    ProfilInvestisseur(int horizonAnnees, Reaction reaction, bool fondsUrgence,
                       qint64 capaciteMensuelle, qint64 depensesMensuelles,
                       double tauxEpargneSure);

    int horizonAnnees() const { return m_horizonAnnees; }
    Reaction reaction() const { return m_reaction; }
    bool aFondsUrgence() const { return m_fondsUrgence; }
    /** @brief Ce qui reste chaque mois une fois les charges payees (FCFA). */
    qint64 capaciteMensuelle() const { return m_capaciteMensuelle; }
    qint64 depensesMensuelles() const { return m_depensesMensuelles; }
    /** @brief Rendement annuel d'une epargne sans risque (livret, DAT), ex. 0,03. */
    double tauxEpargneSure() const { return m_tauxEpargneSure; }

private:
    int m_horizonAnnees;
    Reaction m_reaction;
    bool m_fondsUrgence;
    qint64 m_capaciteMensuelle;
    qint64 m_depensesMensuelles;
    double m_tauxEpargneSure;
};

/** @brief Plan d'investissement propose : profil, repartition, effort mensuel et projection. */
class PlanInvestissement
{
public:
    enum class Profil { Prudent, Equilibre, Dynamique };

    PlanInvestissement(Profil profil = Profil::Prudent, double partActions = 0.0,
                       qint64 versementMensuel = 0, int horizonAnnees = 0);

    Profil profil() const { return m_profil; }
    QString nomProfil() const;
    double partActions() const { return m_partActions; }
    qint64 versementMensuel() const { return m_versementMensuel; }
    int horizonAnnees() const { return m_horizonAnnees; }
    qint64 totalVerse() const { return m_versementMensuel * 12 * m_horizonAnnees; }

    bool aProjection() const { return m_aProjection; }
    /** @brief Capital possible a l'horizon (pessimiste, median, optimiste). */
    Fourchette capitalFinal() const { return m_capitalFinal; }
    const QStringList &conseils() const { return m_conseils; }

    void definirProjection(const Fourchette &capital);
    void ajouterConseil(const QString &conseil) { m_conseils.append(conseil); }

private:
    Profil m_profil;
    double m_partActions;
    qint64 m_versementMensuel;
    int m_horizonAnnees;
    bool m_aProjection = false;
    Fourchette m_capitalFinal;
    QStringList m_conseils;
};

/**
 * @brief Construit un plan d'investissement long terme a partir du profil et de
 * l'historique des titres suivis.
 *
 * Regles appliquees (principes de prudence classiques, pas une prediction) :
 *  - pas de fonds d'urgence ou horizon < 3 ans : profil prudent impose ;
 *  - investir chaque mois la meme somme plutot que chercher le « bon moment » ;
 *  - diversifier : jamais plus de 10 % du capital sur un seul titre.
 * La projection melange une part actions (statistiques mensuelles moyennes des
 * titres suivis) et une part d'epargne sure, puis simule les versements par
 * Monte Carlo.
 */
class ConseillerInvestissement
{
public:
    static PlanInvestissement::Profil evaluer(const ProfilInvestisseur &profil);

    /**
     * @param statistiquesMensuelles une entree par titre suivi (rendements mensuels) ;
     *        vide : pas de projection, seulement les conseils.
     */
    PlanInvestissement construirePlan(
        const ProfilInvestisseur &profil,
        const std::vector<StatistiquesRendements> &statistiquesMensuelles) const;
};

#endif // CONSEILLERINVESTISSEMENT_H
