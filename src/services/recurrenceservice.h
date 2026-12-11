#ifndef RECURRENCESERVICE_H
#define RECURRENCESERVICE_H

#include "core/types.h"
#include "data/irepository.h"
#include "models/recurrence.h"

#include <QDate>
#include <QObject>
#include <QStringList>
#include <QVector>

class TransactionService;

/**
 * @brief Gestion des operations recurrentes et creation automatique de leurs echeances.
 *
 * genererEcheances() transforme chaque echeance arrivee a terme en vraie
 * transaction (via TransactionFactory et TransactionService), y compris les
 * echeances manquees pendant que l'application etait fermee. Chaque recurrence
 * est traitee dans sa propre transaction SQL : ses echeances sont toutes creees,
 * ou aucune, et une recurrence en erreur n'empeche pas les autres.
 */
class RecurrenceService final : public QObject
{
    Q_OBJECT

public:
    RecurrenceService(IRepository<Recurrence> *depot, TransactionService *transactions,
                      QObject *parent = nullptr);

    QVector<RecurrencePtr> recurrences() const;
    RecurrencePtr recurrence(int id) const;

    /** @throws ValidationException si la recurrence est invalide. */
    void ajouter(Recurrence &recurrence);
    void modifier(Recurrence &recurrence);
    void supprimer(int id);
    /**
     * @brief Suspend une recurrence active, ou reprend une recurrence suspendue.
     * A la reprise, les echeances anterieures a aujourd'hui sont sautees (pas de rattrapage).
     */
    void basculerActivation(int id);

    /**
     * @brief Cree les transactions de toutes les echeances dues jusqu'a la date donnee.
     * @param erreurs recoit un message par recurrence qui n'a pas pu etre traitee.
     * @return nombre de transactions creees.
     */
    int genererEcheances(const QDate &jusqua = QDate::currentDate(),
                         QStringList *erreurs = nullptr);

    /** @brief Total ramene au mois des recurrences actives d'un type (revenus ou depenses). */
    qint64 totalMensuel(TypeTransaction type) const;

signals:
    void donneesModifiees();
    /** @brief Emis quand genererEcheances() a cree au moins une transaction. */
    void echeancesGenerees(int nombre);

private:
    bool genererPour(Recurrence &recurrence, const QDate &jusqua, int *creees, QString *erreur);

    IRepository<Recurrence> *m_depot;
    TransactionService *m_transactions;
};

#endif // RECURRENCESERVICE_H
