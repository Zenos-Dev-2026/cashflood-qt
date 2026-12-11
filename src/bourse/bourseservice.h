#ifndef BOURSESERVICE_H
#define BOURSESERVICE_H

#include "bourse/analysetitre.h"
#include "bourse/coursrepository.h"
#include "bourse/instrument.h"
#include "data/irepository.h"

#include <QObject>
#include <QVector>

#include <vector>

/**
 * @brief Facade du module Bourse : titres suivis, historiques et analyses.
 *
 * Elle s'appuie sur IRepository<Instrument> pour les titres et sur
 * CoursRepository pour les historiques ; l'interface n'utilise qu'elle.
 */
class BourseService final : public QObject
{
    Q_OBJECT

public:
    BourseService(IRepository<Instrument> *instruments, CoursRepository *cours,
                  QObject *parent = nullptr);

    QVector<InstrumentPtr> instruments() const;
    /** @throws ValidationException si le titre est invalide ou deja suivi. */
    void ajouter(Instrument &instrument);
    /** @brief Supprime le titre et tout son historique. */
    void supprimer(int instrumentId);

    SerieCours cours(int instrumentId) const;
    /** @return nombre de cours enregistres. */
    int enregistrerCours(int instrumentId, const SerieCours &serie);

    AnalyseTitre analyser(int instrumentId) const;
    /** @brief Statistiques mensuelles de chaque titre exploitable (pour le plan d'investissement). */
    std::vector<StatistiquesRendements> statistiquesMensuelles() const;

signals:
    void donneesModifiees();

private:
    IRepository<Instrument> *m_instruments;
    CoursRepository *m_cours;
};

#endif // BOURSESERVICE_H
