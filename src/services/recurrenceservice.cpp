#include "services/recurrenceservice.h"

#include "core/cashfloodexception.h"
#include "core/validationexception.h"
#include "data/databasemanager.h"
#include "models/transaction.h"
#include "models/transactionfactory.h"
#include "services/transactionservice.h"

RecurrenceService::RecurrenceService(IRepository<Recurrence> *depot,
                                     TransactionService *transactions, QObject *parent)
    : QObject(parent), m_depot(depot), m_transactions(transactions)
{
}

QVector<RecurrencePtr> RecurrenceService::recurrences() const
{
    return m_depot ? m_depot->trouverTous() : QVector<RecurrencePtr>();
}

RecurrencePtr RecurrenceService::recurrence(int id) const
{
    return m_depot ? m_depot->trouverParId(id) : RecurrencePtr();
}

void RecurrenceService::ajouter(Recurrence &recurrence)
{
    if (!m_depot) {
        return;
    }
    QString erreur;
    if (!recurrence.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    m_depot->sauvegarder(recurrence);
    emit donneesModifiees();
}

void RecurrenceService::modifier(Recurrence &recurrence)
{
    if (!m_depot) {
        return;
    }
    if (!recurrence.estPersistee()) {
        throw ValidationException(tr("Cette opération récurrente n'est pas encore enregistrée."));
    }
    QString erreur;
    if (!recurrence.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    m_depot->sauvegarder(recurrence);
    emit donneesModifiees();
}

void RecurrenceService::supprimer(int id)
{
    if (!m_depot) {
        return;
    }
    // Les transactions deja creees restent : elles ont reellement eu lieu.
    m_depot->supprimer(id);
    emit donneesModifiees();
}

void RecurrenceService::basculerActivation(int id)
{
    const RecurrencePtr existante = recurrence(id);
    if (!existante) {
        throw ValidationException(tr("Cette opération récurrente n'existe plus."));
    }
    existante->setActive(!existante->estActive());
    if (existante->estActive()) {
        // Reprise : les echeances tombees pendant la suspension sont sautees, pas rattrapees.
        // Celle du jour reste due. Boucle car echeancesDues() est plafonne par appel.
        const QDate hier = QDate::currentDate().addDays(-1);
        for (int sautees = existante->echeancesDues(hier).size(); sautees > 0;
             sautees = existante->echeancesDues(hier).size()) {
            const int avant = existante->nombreGenerees();
            existante->marquerGenerees(sautees);
            if (existante->nombreGenerees() == avant) {
                break;   // compteur au maximum : rien de plus a sauter
            }
        }
    }
    m_depot->sauvegarder(*existante);
    emit donneesModifiees();
}

int RecurrenceService::genererEcheances(const QDate &jusqua, QStringList *erreurs)
{
    if (!m_depot || !m_transactions) {
        return 0;
    }
    int total = 0;
    for (const RecurrencePtr &recurrence : recurrences()) {
        if (!recurrence || !recurrence->estActive()) {
            continue;
        }
        int creees = 0;
        QString erreur;
        if (genererPour(*recurrence, jusqua, &creees, &erreur)) {
            total += creees;
        } else if (erreurs) {
            erreurs->append(tr("« %1 » : %2").arg(recurrence->libelle(), erreur));
        }
    }
    if (total > 0) {
        emit echeancesGenerees(total);
    }
    return total;
}

bool RecurrenceService::genererPour(Recurrence &recurrence, const QDate &jusqua, int *creees,
                                    QString *erreur)
{
    const QVector<QDate> dates = recurrence.echeancesDues(jusqua);
    if (dates.isEmpty()) {
        return true;
    }

    DatabaseManager &base = DatabaseManager::instance();
    bool validationLancee = false;
    try {
        base.commencerTransaction();
        for (const QDate &date : dates) {
            const TransactionPtr transaction = TransactionFactory::creer(
                recurrence.type(), 0, recurrence.compteId(), recurrence.categorieId(),
                recurrence.montant(), date, recurrence.libelle());
            QString detail;
            if (!transaction || !m_transactions->ajouter(transaction, &detail)) {
                throw ValidationException(detail.isEmpty()
                                              ? tr("la transaction du %1 n'a pas pu être créée")
                                                    .arg(date.toString(QStringLiteral("dd/MM/yyyy")))
                                              : detail);
            }
        }
        recurrence.marquerGenerees(dates.size());
        m_depot->sauvegarder(recurrence);
        validationLancee = true;
        base.validerTransaction();
    } catch (const CashfloodException &exception) {
        if (!validationLancee) {
            base.annulerTransactionSecurise();
        }
        if (erreur) {
            *erreur = QString::fromStdString(exception.what());
        }
        return false;
    }
    if (creees) {
        *creees = dates.size();
    }
    return true;
}

qint64 RecurrenceService::totalMensuel(TypeTransaction type) const
{
    qint64 total = 0;
    for (const RecurrencePtr &recurrence : recurrences()) {
        if (recurrence && recurrence->estActive() && !recurrence->estTerminee()
            && recurrence->type() == type) {
            total += recurrence->montantMensuel();
        }
    }
    return total;
}
