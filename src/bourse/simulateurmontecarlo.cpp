#include "simulateurmontecarlo.h"

#include <algorithm>
#include <cmath>
#include <random>

StatistiquesRendements::StatistiquesRendements(double moyenne, double ecartType, int nombre)
    : m_moyenne(moyenne), m_ecartType(ecartType), m_nombre(nombre)
{
}

StatistiquesRendements StatistiquesRendements::depuisCours(const std::vector<double> &cours)
{
    std::vector<double> rendements;
    rendements.reserve(cours.size());
    for (std::size_t i = 1; i < cours.size(); ++i) {
        if (cours[i - 1] > 0.0 && cours[i] > 0.0) {
            rendements.push_back(std::log(cours[i] / cours[i - 1]));
        }
    }
    if (rendements.size() < 2) {
        return StatistiquesRendements();
    }
    double somme = 0.0;
    for (double r : rendements) {
        somme += r;
    }
    const double moyenne = somme / static_cast<double>(rendements.size());
    double carres = 0.0;
    for (double r : rendements) {
        carres += (r - moyenne) * (r - moyenne);
    }
    // Ecart-type de l'echantillon (division par n - 1).
    const double ecartType = std::sqrt(carres / static_cast<double>(rendements.size() - 1));
    return StatistiquesRendements(moyenne, ecartType, static_cast<int>(rendements.size()));
}

StatistiquesRendements StatistiquesRendements::agregees(int periodes) const
{
    // Rendements log independants : la moyenne s'additionne, la variance aussi.
    return StatistiquesRendements(m_moyenne * periodes,
                                  m_ecartType * std::sqrt(static_cast<double>(periodes)),
                                  m_nombre);
}

SimulateurMonteCarlo::SimulateurMonteCarlo(const StatistiquesRendements &statistiques,
                                           std::uint32_t graine)
    : m_statistiques(statistiques), m_graine(graine)
{
}

Fourchette SimulateurMonteCarlo::centiles(std::vector<double> &valeurs)
{
    Fourchette resultat;
    if (valeurs.empty()) {
        return resultat;
    }
    const auto centile = [&valeurs](double p) {
        const std::size_t rang = static_cast<std::size_t>(p * static_cast<double>(valeurs.size() - 1));
        std::nth_element(valeurs.begin(), valeurs.begin() + static_cast<long>(rang), valeurs.end());
        return valeurs[rang];
    };
    resultat.bas = centile(0.10);
    resultat.mediane = centile(0.50);
    resultat.haut = centile(0.90);
    return resultat;
}

std::vector<Fourchette> SimulateurMonteCarlo::projeter(double depart, int pas, int trajectoires,
                                                       int echantillonnage) const
{
    std::vector<Fourchette> fourchettes;
    if (depart <= 0.0 || pas <= 0 || trajectoires <= 0) {
        return fourchettes;
    }
    echantillonnage = std::max(1, echantillonnage);
    const int points = pas / echantillonnage + 1;

    // valeurs[k][j] : cours de la trajectoire j au k-ieme point echantillonne.
    std::vector<std::vector<double>> valeurs(static_cast<std::size_t>(points),
                                             std::vector<double>(static_cast<std::size_t>(trajectoires)));
    std::mt19937 generateur(m_graine);
    std::normal_distribution<double> normale(0.0, 1.0);
    for (int j = 0; j < trajectoires; ++j) {
        double logCours = std::log(depart);
        valeurs[0][static_cast<std::size_t>(j)] = depart;
        for (int t = 1; t <= (points - 1) * echantillonnage; ++t) {
            logCours += m_statistiques.moyenne() + m_statistiques.ecartType() * normale(generateur);
            if (t % echantillonnage == 0) {
                valeurs[static_cast<std::size_t>(t / echantillonnage)][static_cast<std::size_t>(j)] =
                    std::exp(logCours);
            }
        }
    }
    fourchettes.reserve(static_cast<std::size_t>(points));
    for (auto &colonne : valeurs) {
        fourchettes.push_back(centiles(colonne));
    }
    return fourchettes;
}

Fourchette SimulateurMonteCarlo::simulerVersements(double versement, int nombreVersements,
                                                   int trajectoires) const
{
    std::vector<double> finaux;
    if (versement <= 0.0 || nombreVersements <= 0 || trajectoires <= 0) {
        return Fourchette();
    }
    finaux.reserve(static_cast<std::size_t>(trajectoires));
    std::mt19937 generateur(m_graine);
    std::normal_distribution<double> normale(0.0, 1.0);
    for (int j = 0; j < trajectoires; ++j) {
        double capital = 0.0;
        for (int periode = 0; periode < nombreVersements; ++periode) {
            capital += versement;
            capital *= std::exp(m_statistiques.moyenne()
                                + m_statistiques.ecartType() * normale(generateur));
        }
        finaux.push_back(capital);
    }
    return centiles(finaux);
}

SimulateurMonteCarlo::Validation SimulateurMonteCarlo::valider(const std::vector<double> &cours,
                                                               int horizon, int pasEntreEssais,
                                                               int trajectoires,
                                                               std::uint32_t graine)
{
    Validation resultat;
    const int total = static_cast<int>(cours.size());
    // Historique d'apprentissage avant la premiere date de depart : un an (252 seances),
    // ramene au tiers de la serie si elle est courte, sans descendre sous 60 seances.
    const int apprentissageMinimal = std::max(60, std::min(252, total / 3));
    if (horizon < 1 || pasEntreEssais < 1 || total < apprentissageMinimal + horizon + 1) {
        return resultat;
    }
    int dedans = 0;
    for (int origine = apprentissageMinimal; origine + horizon < total; origine += pasEntreEssais) {
        const std::vector<double> connus(cours.begin(), cours.begin() + origine + 1);
        const SimulateurMonteCarlo simulateur(StatistiquesRendements::depuisCours(connus),
                                              graine + static_cast<std::uint32_t>(origine));
        const std::vector<Fourchette> fourchettes =
            simulateur.projeter(connus.back(), horizon, trajectoires, horizon);
        if (fourchettes.size() < 2) {
            continue;
        }
        const double reel = cours[static_cast<std::size_t>(origine + horizon)];
        ++resultat.essais;
        if (reel >= fourchettes.back().bas && reel <= fourchettes.back().haut) {
            ++dedans;
        }
    }
    if (resultat.essais > 0) {
        resultat.taux = static_cast<double>(dedans) / resultat.essais;
    }
    return resultat;
}
