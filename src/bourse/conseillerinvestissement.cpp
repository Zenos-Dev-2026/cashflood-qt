#include "bourse/conseillerinvestissement.h"

#include <QLocale>
#include <QObject>

#include <cmath>

namespace {
QString fcfa(qint64 montant)
{
    return QObject::tr("%1 FCFA").arg(QLocale(QLocale::French).toString(montant));
}
} // namespace

ProfilInvestisseur::ProfilInvestisseur(int horizonAnnees, Reaction reaction, bool fondsUrgence,
                                       qint64 capaciteMensuelle, qint64 depensesMensuelles,
                                       double tauxEpargneSure)
    : m_horizonAnnees(horizonAnnees < 1 ? 1 : horizonAnnees),
      m_reaction(reaction),
      m_fondsUrgence(fondsUrgence),
      m_capaciteMensuelle(capaciteMensuelle),
      m_depensesMensuelles(depensesMensuelles < 0 ? 0 : depensesMensuelles),
      m_tauxEpargneSure(tauxEpargneSure < 0.0 ? 0.0 : tauxEpargneSure)
{
}

PlanInvestissement::PlanInvestissement(Profil profil, double partActions, qint64 versementMensuel,
                                       int horizonAnnees)
    : m_profil(profil),
      m_partActions(partActions),
      m_versementMensuel(versementMensuel),
      m_horizonAnnees(horizonAnnees)
{
}

QString PlanInvestissement::nomProfil() const
{
    switch (m_profil) {
    case Profil::Prudent:
        return QObject::tr("Prudent");
    case Profil::Equilibre:
        return QObject::tr("Équilibré");
    case Profil::Dynamique:
        return QObject::tr("Dynamique");
    }
    return QString();
}

void PlanInvestissement::definirProjection(const Fourchette &capital)
{
    m_capitalFinal = capital;
    m_aProjection = true;
}

PlanInvestissement::Profil ConseillerInvestissement::evaluer(const ProfilInvestisseur &profil)
{
    if (!profil.aFondsUrgence() || profil.horizonAnnees() < 3) {
        return PlanInvestissement::Profil::Prudent;
    }
    int score = profil.horizonAnnees() > 7 ? 2 : 1;
    if (profil.reaction() == ProfilInvestisseur::Reaction::Attendre) {
        score += 1;
    } else if (profil.reaction() == ProfilInvestisseur::Reaction::Racheter) {
        score += 2;
    }
    if (score >= 4) {
        return PlanInvestissement::Profil::Dynamique;
    }
    return score >= 2 ? PlanInvestissement::Profil::Equilibre : PlanInvestissement::Profil::Prudent;
}

PlanInvestissement ConseillerInvestissement::construirePlan(
    const ProfilInvestisseur &profil,
    const std::vector<StatistiquesRendements> &statistiquesMensuelles) const
{
    const PlanInvestissement::Profil categorie = evaluer(profil);
    double partActions = 0.2;
    double partDuReste = 0.10;   // part du reste mensuel a placer
    if (categorie == PlanInvestissement::Profil::Equilibre) {
        partActions = 0.5;
        partDuReste = 0.20;
    } else if (categorie == PlanInvestissement::Profil::Dynamique) {
        partActions = 0.8;
        partDuReste = 0.30;
    }
    // Horizon court ou pas de fonds d'urgence : tout en epargne sure, comme le dit le conseil.
    if (profil.horizonAnnees() < 3 || !profil.aFondsUrgence()) {
        partActions = 0.0;
    }
    const qint64 versement = profil.capaciteMensuelle() > 0
                                 ? static_cast<qint64>(std::llround(profil.capaciteMensuelle() * partDuReste))
                                 : 0;
    PlanInvestissement plan(categorie, partActions, versement, profil.horizonAnnees());

    // Conseils, du plus urgent au plus general.
    if (profil.capaciteMensuelle() <= 0) {
        plan.ajouterConseil(QObject::tr("Vos charges fixes absorbent tous vos revenus : réduisez-les "
                                        "avant d'investir (voyez la page Récurrences)."));
    }
    if (!profil.aFondsUrgence()) {
        plan.ajouterConseil(
            QObject::tr("Constituez d'abord un fonds d'urgence d'environ 3 mois de dépenses (%1) : "
                        "créez-le dans la page Objectifs. D'ici là, gardez tout en épargne sûre.")
                .arg(fcfa(profil.depensesMensuelles() * 3)));
    }
    if (profil.horizonAnnees() < 3) {
        plan.ajouterConseil(QObject::tr("Moins de 3 ans : la bourse peut baisser fortement sur une "
                                        "aussi courte période. Placez cet argent en épargne sûre."));
    }
    if (partActions > 0.0) {
        plan.ajouterConseil(QObject::tr("Investissez la même somme chaque mois : vous achetez davantage "
                                        "quand les cours sont bas, sans chercher le bon moment."));
        plan.ajouterConseil(QObject::tr("Diversifiez : plusieurs titres ou un fonds indiciel, jamais "
                                        "plus de 10 % du capital sur un seul titre."));
    }
    if (statistiquesMensuelles.size() < 3) {
        plan.ajouterConseil(QObject::tr("Vous suivez moins de 3 titres : la projection repose sur "
                                        "un historique peu diversifié."));
    }

    // Projection : part actions (moyenne des titres) + part d'epargne sure.
    if (!statistiquesMensuelles.empty() && versement > 0) {
        double moyenne = 0.0;
        double ecartType = 0.0;
        for (const StatistiquesRendements &titre : statistiquesMensuelles) {
            moyenne += titre.moyenne();
            ecartType += titre.ecartType();   // moyenne des volatilites : hypothese prudente
        }
        moyenne /= static_cast<double>(statistiquesMensuelles.size());
        ecartType /= static_cast<double>(statistiquesMensuelles.size());
        const double sureMensuel = std::log(1.0 + profil.tauxEpargneSure()) / 12.0;
        const StatistiquesRendements melange(partActions * moyenne + (1.0 - partActions) * sureMensuel,
                                             partActions * ecartType);
        plan.definirProjection(SimulateurMonteCarlo(melange).simulerVersements(
            static_cast<double>(versement), 12 * profil.horizonAnnees()));
    } else if (statistiquesMensuelles.empty()) {
        plan.ajouterConseil(QObject::tr("Ajoutez au moins un titre avec son historique pour simuler "
                                        "l'évolution de votre capital."));
    }
    return plan;
}
