#include "bourse/analysetitre.h"

#include <QObject>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
const double INCONNU = std::numeric_limits<double>::quiet_NaN();
}

AnalyseTitre::AnalyseTitre(const SerieCours &serie) : m_serie(serie)
{
    std::sort(m_serie.begin(), m_serie.end(),
              [](const PointCours &a, const PointCours &b) { return a.date() < b.date(); });
    m_clotures.reserve(static_cast<std::size_t>(m_serie.size()));
    for (const PointCours &point : m_serie) {
        m_clotures.push_back(point.cloture());
    }
    m_statistiques = StatistiquesRendements::depuisCours(m_clotures);
}

QDate AnalyseTitre::debut() const
{
    return m_serie.isEmpty() ? QDate() : m_serie.first().date();
}

QDate AnalyseTitre::fin() const
{
    return m_serie.isEmpty() ? QDate() : m_serie.last().date();
}

double AnalyseTitre::dernierCours() const
{
    return m_clotures.empty() ? 0.0 : m_clotures.back();
}

double AnalyseTitre::variationUnAn() const
{
    if (m_serie.isEmpty() || debut() > fin().addYears(-1)) {
        return INCONNU;
    }
    const QDate ilYaUnAn = fin().addYears(-1);
    for (const PointCours &point : m_serie) {
        if (point.date() >= ilYaUnAn) {
            return dernierCours() / point.cloture() - 1.0;
        }
    }
    return INCONNU;
}

double AnalyseTitre::rendementAnnuel() const
{
    const qint64 jours = debut().daysTo(fin());
    if (m_clotures.size() < 2 || jours < 30 || m_clotures.front() <= 0.0) {
        return INCONNU;
    }
    return std::pow(dernierCours() / m_clotures.front(), 365.25 / static_cast<double>(jours)) - 1.0;
}

double AnalyseTitre::volatiliteAnnuelle() const
{
    return m_statistiques.nombre() < 2 ? INCONNU
                                       : m_statistiques.ecartType() * std::sqrt(double(SEANCES_PAR_AN));
}

double AnalyseTitre::chuteMaximale() const
{
    double sommet = 0.0;
    double pire = 0.0;
    for (double cours : m_clotures) {
        sommet = std::max(sommet, cours);
        if (sommet > 0.0) {
            pire = std::max(pire, 1.0 - cours / sommet);
        }
    }
    return pire;
}

double AnalyseTitre::moyenneMobile(int jours) const
{
    if (jours <= 0 || static_cast<int>(m_clotures.size()) < jours) {
        return INCONNU;
    }
    double somme = 0.0;
    for (auto it = m_clotures.end() - jours; it != m_clotures.end(); ++it) {
        somme += *it;
    }
    return somme / jours;
}

AnalyseTitre::Tendance AnalyseTitre::tendance() const
{
    const double courte = moyenneMobile(50);
    const double longue = moyenneMobile(200);
    if (std::isnan(courte) || std::isnan(longue)) {
        return Tendance::Inconnue;
    }
    if (courte > longue && dernierCours() > longue) {
        return Tendance::Haussiere;
    }
    if (courte < longue && dernierCours() < longue) {
        return Tendance::Baissiere;
    }
    return Tendance::Neutre;
}

QString AnalyseTitre::texteTendance(Tendance tendance)
{
    switch (tendance) {
    case Tendance::Haussiere:
        return QObject::tr("Haussière");
    case Tendance::Baissiere:
        return QObject::tr("Baissière");
    case Tendance::Neutre:
        return QObject::tr("Sans direction nette");
    case Tendance::Inconnue:
        break;
    }
    return QObject::tr("Historique trop court");
}

std::vector<Fourchette> AnalyseTitre::projeter(int annees, int *pasParPoint) const
{
    if (!estExploitable() || annees <= 0) {
        return {};
    }
    const int seances = annees * SEANCES_PAR_AN;
    const int echantillonnage = std::max(1, seances / 60);   // une soixantaine de points
    if (pasParPoint) {
        *pasParPoint = echantillonnage;
    }
    return SimulateurMonteCarlo(m_statistiques).projeter(dernierCours(), seances, 1000,
                                                         echantillonnage);
}

SimulateurMonteCarlo::Validation AnalyseTitre::valider() const
{
    return SimulateurMonteCarlo::valider(m_clotures, SEANCES_PAR_AN, 42, 200);
}
