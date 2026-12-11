#include "services/transactionservice.h"

#include "core/cashfloodexception.h"
#include "data/databasemanager.h"
#include "models/categorie.h"
#include "models/virement.h"

#include <QObject>
#include <algorithm>

namespace {

/**
 * @brief Execute une sauvegarde et traduit les exceptions de la couche data
 * (doublon, contrainte SQL, base indisponible) en message d'erreur.
 * @return true si la sauvegarde a reussi.
 */
template <typename Action>
bool sauvegarderSansPlanter(Action action, QString *erreur)
{
    try {
        action();
        return true;
    } catch (const CashfloodException &exception) {
        if (erreur) {
            *erreur = QString::fromStdString(exception.what());
        }
        return false;
    }
}

} // namespace

TransactionService::TransactionService(IRepository<Transaction> *transactions,
                                       IRepository<Compte> *comptes)
    : m_transactions(transactions)
    , m_comptes(comptes)
{
}

QVector<TransactionPtr> TransactionService::transactions() const
{
    if (!m_transactions) {
        return QVector<TransactionPtr>();
    }

    QVector<TransactionPtr> liste = m_transactions->trouverTous();

    std::stable_sort(liste.begin(), liste.end(),
                     [](const TransactionPtr &a, const TransactionPtr &b) {
                         if (a->date() != b->date()) {
                             return a->date() > b->date();
                         }
                         return a->id() > b->id();
                     });

    return liste;
}

QVector<TransactionPtr> TransactionService::transactionsDuCompte(int compteId) const
{
    QVector<TransactionPtr> resultat;

    for (const TransactionPtr &t : transactions()) {
        if (t && t->compteId() == compteId) {
            resultat.append(t);
        }
    }

    return resultat;
}

TransactionPtr TransactionService::transaction(int id) const
{
    if (!m_transactions) {
        return TransactionPtr();
    }
    return m_transactions->trouverParId(id);
}

qint64 TransactionService::solde(int compteId) const
{
    if (!m_comptes || !m_transactions) {
        return 0;
    }

    ComptePtr compte = m_comptes->trouverParId(compteId);
    if (!compte) {
        return 0;
    }

    qint64 resultat = compte->soldeInitial();

    for (const TransactionPtr &t : m_transactions->trouverTous()) {
        if (t) {
            resultat += t->impactSur(compteId);
        }
    }
    // Virements : l'argent sort d'un compte et entre dans l'autre (total inchange).
    if (m_virements) {
        for (const std::shared_ptr<Virement> &virement : m_virements->trouverTous()) {
            if (virement) {
                resultat += virement->impactSur(compteId);
            }
        }
    }

    return resultat;
}

qint64 TransactionService::soldeTotal() const
{
    qint64 total = 0;

    if (m_comptes) {
        for (const ComptePtr &compte : m_comptes->trouverTous()) {
            if (compte) {
                total += compte->soldeInitial();
            }
        }
    }

    if (m_transactions) {
        for (const TransactionPtr &t : m_transactions->trouverTous()) {
            if (t) {
                total += t->impactSur(t->compteId());
            }
        }
    }

    return total;
}

qint64 TransactionService::totalRevenus() const
{
    qint64 total = 0;

    if (m_transactions) {
        for (const TransactionPtr &t : m_transactions->trouverTous()) {
            if (t && t->type() == TypeTransaction::Revenu) {
                total += t->montant();
            }
        }
    }

    return total;
}

qint64 TransactionService::totalDepenses() const
{
    qint64 total = 0;

    if (m_transactions) {
        for (const TransactionPtr &t : m_transactions->trouverTous()) {
            if (t && t->type() == TypeTransaction::Depense) {
                total += t->montant();
            }
        }
    }

    return total;
}

bool TransactionService::ajouter(TransactionPtr transaction, QString *erreur)
{
    if (!m_transactions || !m_comptes) {
        if (erreur) {
            *erreur = QObject::tr("Les depots de donnees sont indisponibles.");
        }
        return false;
    }
    if (!transaction) {
        if (erreur) {
            *erreur = QObject::tr("La transaction a enregistrer est introuvable.");
        }
        return false;
    }
    if (!transaction->estValide(erreur)) {
        return false;
    }
    if (!compteExiste(transaction->compteId())) {
        if (erreur) {
            *erreur = QObject::tr("Le compte %1 n'existe pas.")
                          .arg(transaction->compteId());
        }
        return false;
    }

    if (m_categories) {
        const std::shared_ptr<Categorie> categorie =
            m_categories->trouverParId(transaction->categorieId());
        if (!categorie) {
            if (erreur) {
                *erreur = QObject::tr("La catégorie %1 n'existe pas.")
                              .arg(transaction->categorieId());
            }
            return false;
        }
        if (!categorie->accepte(*transaction)) {
            if (erreur) {
                *erreur = QObject::tr("La catégorie « %1 » est une catégorie de %2 : "
                                      "elle ne peut pas recevoir un(e) %3.")
                              .arg(categorie->nom(),
                                   Categorie::natureVersTexte(categorie->nature()).toLower(),
                                   transaction->libelleType().toLower());
            }
            return false;
        }
    }

    return sauvegarderSansPlanter([&] { m_transactions->sauvegarder(*transaction); }, erreur);
}

bool TransactionService::ajouterTout(const QVector<TransactionPtr> &transactions, QString *erreur)
{
    DatabaseManager &base = DatabaseManager::instance();
    try {
        base.commencerTransaction();
    } catch (const CashfloodException &exception) {
        if (erreur) {
            *erreur = QString::fromStdString(exception.what());
        }
        return false;
    }
    for (int rang = 0; rang < transactions.size(); ++rang) {
        QString detail;
        if (!ajouter(transactions.at(rang), &detail)) {
            base.annulerTransactionSecurise();
            if (erreur) {
                *erreur = QObject::tr("La transaction n° %1 a été refusée : %2")
                              .arg(rang + 1).arg(detail);
            }
            return false;
        }
    }
    try {
        base.validerTransaction();   // en cas d'echec, la base annule elle-meme
    } catch (const CashfloodException &exception) {
        if (erreur) {
            *erreur = QString::fromStdString(exception.what());
        }
        return false;
    }
    return true;
}

bool TransactionService::modifier(const TransactionPtr &transaction, QString *erreur)
{
    if (!transaction) {
        if (erreur) {
            *erreur = QObject::tr("La transaction a modifier est introuvable.");
        }
        return false;
    }
    if (!transaction->estPersistee()) {
        if (erreur) {
            *erreur = QObject::tr("Cette transaction n'a pas encore ete enregistree.");
        }
        return false;
    }

    return ajouter(transaction, erreur);
}

int TransactionService::supprimerDuCompte(int compteId)
{
    if (!m_transactions) {
        return 0;
    }

    int nombre = 0;
    const QVector<TransactionPtr> liees = transactionsDuCompte(compteId);
    for (const TransactionPtr &transaction : liees) {
        if (transaction) {
            m_transactions->supprimer(transaction->id());
            ++nombre;
        }
    }

    return nombre;
}

bool TransactionService::supprimer(int id)
{
    if (!m_transactions || !m_transactions->trouverParId(id)) {
        return false;
    }
    m_transactions->supprimer(id);
    return true;
}

bool TransactionService::compteExiste(int compteId) const
{
    if (!m_comptes) {
        return false;
    }
    return static_cast<bool>(m_comptes->trouverParId(compteId));
}
