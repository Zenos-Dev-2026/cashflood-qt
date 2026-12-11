#ifndef SIMULATEURMONTECARLO_H
#define SIMULATEURMONTECARLO_H

#include <cstdint>
#include <vector>

/**
 * @brief Fourchette de valeurs possibles a une date : pessimiste (10e centile),
 * mediane, optimiste (90e centile). 8 scenarios sur 10 tombent entre bas et haut.
 */
struct Fourchette {
    double bas = 0.0;
    double mediane = 0.0;
    double haut = 0.0;
};

/**
 * @brief Moyenne et ecart-type des rendements logarithmiques d'une serie de cours.
 *
 * Rendement log d'une periode : ln(cours[t] / cours[t-1]). Ces deux chiffres
 * resument le passe : tendance moyenne et amplitude des variations (volatilite).
 */
class StatistiquesRendements
{
public:
    StatistiquesRendements(double moyenne = 0.0, double ecartType = 0.0, int nombre = 0);

    /** @brief Calcule les statistiques d'une serie de cours strictement positifs. */
    static StatistiquesRendements depuisCours(const std::vector<double> &cours);

    double moyenne() const { return m_moyenne; }
    double ecartType() const { return m_ecartType; }
    int nombre() const { return m_nombre; }
    /** @brief Statistiques ramenees a « periodes » pas (ex. 21 jours de bourse = 1 mois). */
    StatistiquesRendements agregees(int periodes) const;

private:
    double m_moyenne;
    double m_ecartType;
    int m_nombre;
};

/**
 * @brief Projection de cours par la methode de Monte Carlo (mouvement brownien geometrique).
 *
 * Chaque trajectoire simulee avance d'un pas en multipliant le cours par
 * exp(moyenne + ecartType * Z), Z suivant une loi normale centree reduite.
 * On ne predit pas UN cours : on obtient la distribution des cours possibles,
 * resumee en fourchettes. La graine est fixe : memes donnees, memes resultats.
 *
 * Ce noyau de calcul n'utilise que la bibliotheque standard C++ : il est
 * independant de Qt et testable seul.
 */
class SimulateurMonteCarlo
{
public:
    /** @brief Resultat d'une validation sur le passe. */
    struct Validation {
        double taux = -1.0;   ///< part des cours reels tombes dans la fourchette ; -1 si impossible
        int essais = 0;       ///< nombre de dates de depart testees
    };

    explicit SimulateurMonteCarlo(const StatistiquesRendements &statistiques,
                                  std::uint32_t graine = 2026u);

    /**
     * @brief Fourchettes du cours tous les « echantillonnage » pas, de 0 a « pas ».
     * L'element 0 vaut le cours de depart.
     */
    std::vector<Fourchette> projeter(double depart, int pas, int trajectoires = 1000,
                                     int echantillonnage = 5) const;

    /**
     * @brief Capital final d'un investissement regulier : « versement » place au debut de
     * chacune des « nombreVersements » periodes, chaque periode suivant les statistiques.
     */
    Fourchette simulerVersements(double versement, int nombreVersements,
                                 int trajectoires = 1000) const;

    /**
     * @brief Validation sur le passe (backtest a origine glissante).
     *
     * Pour de nombreuses dates de depart passees (tous les « pasEntreEssais » points),
     * le modele est calibre uniquement sur les cours connus a cette date, projette
     * « horizon » pas plus loin, puis on regarde si le cours reel est tombe dans la
     * fourchette [bas, haut]. Un modele honnete donne environ 80 %.
     */
    static Validation valider(const std::vector<double> &cours, int horizon,
                              int pasEntreEssais = 21, int trajectoires = 300,
                              std::uint32_t graine = 2026u);

private:
    static Fourchette centiles(std::vector<double> &valeurs);

    StatistiquesRendements m_statistiques;
    std::uint32_t m_graine;
};

#endif // SIMULATEURMONTECARLO_H
