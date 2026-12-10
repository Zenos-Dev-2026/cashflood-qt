#include "budgetservice.h"

#include "exceptions.h"

#include <QObject>
#include <Qt>

/** @brief Construit un resultat de suivi. */
BudgetService::Suivi::Suivi(int budgetId, qint64 depense, double taux, EtatBudget etat)
    : m_budgetId(budgetId),
      m_depense(depense),
      m_taux(taux),
      m_etat(etat)
{
}

int BudgetService::Suivi::budgetId() const
{
    return m_budgetId;
}

qint64 BudgetService::Suivi::depense() const
{
    return m_depense;
}

double BudgetService::Suivi::taux() const
{
    return m_taux;
}

EtatBudget BudgetService::Suivi::etat() const
{
    return m_etat;
}

/** @brief Initialise le service avec les repositories injectes. */
BudgetService::BudgetService(IRepository<Budget> *depotBudgets,
                             IRepository<Transaction> *depotTransactions,
                             QObject *parent)
    : QObject(parent),
      m_depotBudgets(depotBudgets),
      m_depotTransactions(depotTransactions)
{
}

QVector<std::shared_ptr<Budget> > BudgetService::budgets() const
{
    if (!m_depotBudgets) {
        return QVector<std::shared_ptr<Budget> >();
    }
    return m_depotBudgets->trouverTous();
}

std::shared_ptr<Budget> BudgetService::budget(int id) const
{
    if (!m_depotBudgets) {
        throw EntiteIntrouvableException(QObject::tr("Depot de budgets indisponible."));
    }
    const std::shared_ptr<Budget> resultat = m_depotBudgets->trouverParId(id);
    if (!resultat) {
        throw EntiteIntrouvableException(QObject::tr("Budget introuvable (n° %1).").arg(id));
    }
    return resultat;
}

void BudgetService::ajouter(Budget &budget)
{
    if (!m_depotBudgets) {
        throw ValidationException(QObject::tr("Depot de budgets indisponible."));
    }
    QString erreur;
    if (!budget.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    verifierUnicite(budget);
    m_depotBudgets->sauvegarder(budget);
    emit donneesModifiees();
}

void BudgetService::modifier(Budget &budget)
{
    if (!m_depotBudgets) {
        throw ValidationException(QObject::tr("Depot de budgets indisponible."));
    }
    if (budget.id() <= 0 || !m_depotBudgets->trouverParId(budget.id())) {
        throw EntiteIntrouvableException(
            QObject::tr("Budget non persiste : modification impossible."));
    }
    QString erreur;
    if (!budget.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    verifierUnicite(budget);
    m_depotBudgets->sauvegarder(budget);
    emit donneesModifiees();
}

void BudgetService::supprimer(int id)
{
    (void)budget(id);
    m_depotBudgets->supprimer(id);
    emit donneesModifiees();
}

qint64 BudgetService::depenses(const Budget &budget, const QDate &reference) const
{
    const QPair<QDate, QDate> periode = budget.periodeCourante(reference);
    qint64 total = 0;
    if (!m_depotTransactions) {
        return total;
    }

    const QVector<std::shared_ptr<Transaction> > liste = m_depotTransactions->trouverTous();
    for (const std::shared_ptr<Transaction> &transaction : liste) {
        if (!transaction || transaction->type() != TypeTransaction::Depense) {
            continue;
        }
        const QDate date = transaction->date();
        if (date < periode.first || date > periode.second) {
            continue;
        }
        if (budget.couvre(transaction->categorieId())) {
            total += transaction->montant();
        }
    }
    return total;
}

qint64 BudgetService::depenses(int budgetId, const QDate &reference) const
{
    return depenses(*budget(budgetId), reference);
}

QVector<BudgetService::Suivi> BudgetService::suivi(const QDate &reference) const
{
    QVector<Suivi> resultat;
    const QVector<std::shared_ptr<Budget> > liste = budgets();
    for (const std::shared_ptr<Budget> &budgetItem : liste) {
        if (!budgetItem) {
            continue;
        }
        const qint64 depense = depenses(*budgetItem, reference);
        resultat.append(Suivi(budgetItem->id(), depense,
                              budgetItem->taux(depense), budgetItem->etat(depense)));
    }
    return resultat;
}

void BudgetService::verifierUnicite(const Budget &budget) const
{
    if (!m_depotBudgets) {
        return;
    }
    const QVector<std::shared_ptr<Budget> > liste = m_depotBudgets->trouverTous();
    for (const std::shared_ptr<Budget> &autre : liste) {
        if (autre && autre->id() != budget.id()
            && autre->nom().compare(budget.nom(), Qt::CaseInsensitive) == 0) {
            throw ValidationException(
                QObject::tr("Un budget porte deja le nom « %1 ».").arg(budget.nom()));
        }
    }
}
