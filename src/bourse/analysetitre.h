#ifndef ANALYSETITRE_H
#define ANALYSETITRE_H

#include "bourse/pointcours.h"
#include "bourse/simulateurmontecarlo.h"

#include <QString>

#include <vector>

/**
 * @brief Indicateurs d'un titre calcules sur son historique, et projections.
 *
 * Tout est descriptif (ce qui s'est passe) sauf projeter(), qui donne des
 * fourchettes de cours possibles, et valider(), qui mesure sur le passe
 * la fiabilite de ces fourchettes.
 */
class AnalyseTitre
{
public:
    enum class Tendance { Haussiere, Baissiere, Neutre, Inconnue };

    /** @brief Nombre de seances de bourse dans une annee. */
    static constexpr int SEANCES_PAR_AN = 252;

    explicit AnalyseTitre(const SerieCours &serie);

    bool estExploitable() const { return m_serie.size() >= 30; }
    int nombrePoints() const { return m_serie.size(); }
    QDate debut() const;
    QDate fin() const;
    double dernierCours() const;

    /** @brief Variation sur un an glissant (0,12 = +12 %) ; NaN si moins d'un an d'historique. */
    double variationUnAn() const;
    /** @brief Rendement annuel moyen compose sur tout l'historique. */
    double rendementAnnuel() const;
    /** @brief Volatilite annuelle : ecart-type des rendements journaliers x racine(252). */
    double volatiliteAnnuelle() const;
    /** @brief Pire chute d'un sommet a un creux (0,35 = -35 %). */
    double chuteMaximale() const;
    /** @brief Moyenne mobile des « jours » derniers cours ; NaN si historique trop court. */
    double moyenneMobile(int jours) const;
    /** @brief Tendance d'apres les moyennes mobiles 50 et 200 jours. */
    Tendance tendance() const;
    static QString texteTendance(Tendance tendance);

    /** @brief Statistiques des rendements journaliers (base des projections). */
    const StatistiquesRendements &statistiques() const { return m_statistiques; }

    /**
     * @brief Fourchettes de cours sur « annees » ans.
     * @param pasParPoint recoit le nombre de seances entre deux fourchettes.
     */
    std::vector<Fourchette> projeter(int annees, int *pasParPoint = nullptr) const;
    /** @brief Fiabilite des fourchettes a un an, mesuree sur le passe. */
    SimulateurMonteCarlo::Validation valider() const;

private:
    SerieCours m_serie;
    std::vector<double> m_clotures;
    StatistiquesRendements m_statistiques;
};

#endif // ANALYSETITRE_H
