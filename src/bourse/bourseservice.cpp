#include "bourse/bourseservice.h"

#include "core/validationexception.h"

BourseService::BourseService(IRepository<Instrument> *instruments, CoursRepository *cours,
                             QObject *parent)
    : QObject(parent), m_instruments(instruments), m_cours(cours)
{
}

QVector<InstrumentPtr> BourseService::instruments() const
{
    return m_instruments ? m_instruments->trouverTous() : QVector<InstrumentPtr>();
}

void BourseService::ajouter(Instrument &instrument)
{
    QString erreur;
    if (!instrument.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    for (const InstrumentPtr &existant : instruments()) {
        if (existant && existant->symbole().compare(instrument.symbole(), Qt::CaseInsensitive) == 0) {
            throw ValidationException(tr("Le titre « %1 » est déjà suivi.").arg(instrument.symbole()));
        }
    }
    if (!m_instruments) {
        return;
    }
    m_instruments->sauvegarder(instrument);
    emit donneesModifiees();
}

void BourseService::supprimer(int instrumentId)
{
    if (m_instruments) {
        m_instruments->supprimer(instrumentId);
        emit donneesModifiees();
    }
}

SerieCours BourseService::cours(int instrumentId) const
{
    return m_cours ? m_cours->cours(instrumentId) : SerieCours();
}

int BourseService::enregistrerCours(int instrumentId, const SerieCours &serie)
{
    if (!m_cours) {
        return 0;
    }
    const int nombre = m_cours->enregistrer(instrumentId, serie);
    emit donneesModifiees();
    return nombre;
}

AnalyseTitre BourseService::analyser(int instrumentId) const
{
    return AnalyseTitre(cours(instrumentId));
}

std::vector<StatistiquesRendements> BourseService::statistiquesMensuelles() const
{
    std::vector<StatistiquesRendements> resultat;
    for (const InstrumentPtr &instrument : instruments()) {
        if (!instrument) {
            continue;
        }
        const AnalyseTitre analyse = analyser(instrument->id());
        if (analyse.nombrePoints() >= AnalyseTitre::SEANCES_PAR_AN) {   // au moins un an
            resultat.push_back(analyse.statistiques().agregees(21));     // 21 seances = 1 mois
        }
    }
    return resultat;
}
