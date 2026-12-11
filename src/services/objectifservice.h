#ifndef OBJECTIFSERVICE_H
#define OBJECTIFSERVICE_H

#include "data/irepository.h"
#include "models/objectifepargne.h"

#include <QDate>
#include <QObject>
#include <QVector>

class TransactionService;

/**
 * @brief Objectifs d'epargne : enregistrement et calcul de la progression.
 *
 * L'argent deja reuni est le solde du compte rattache (via TransactionService).
 * Avec une date limite, le service calcule aussi l'effort mensuel necessaire.
 */
class ObjectifService final : public QObject
{
    Q_OBJECT

public:
    /** @brief Ou en est un objectif a une date donnee. */
    class Progression
    {
    public:
        Progression(qint64 reuni = 0, qint64 cible = 0, int moisRestants = -1);
        qint64 reuni() const { return m_reuni; }
        qint64 reste() const;
        /** @brief Part reunie, entre 0 et 1. */
        double taux() const;
        bool estAtteint() const { return reste() == 0; }
        /** @brief Mois avant la date limite (au moins 1) ; -1 sans date limite. */
        int moisRestants() const { return m_moisRestants; }
        /** @brief Somme a mettre de cote chaque mois pour tenir la date ; 0 sans date limite. */
        qint64 effortMensuel() const;

    private:
        qint64 m_reuni;
        qint64 m_cible;
        int m_moisRestants;
    };

    ObjectifService(IRepository<ObjectifEpargne> *depot, const TransactionService *transactions,
                    QObject *parent = nullptr);

    QVector<ObjectifPtr> objectifs() const;
    ObjectifPtr objectif(int id) const;
    /** @throws ValidationException si l'objectif est invalide. */
    void ajouter(ObjectifEpargne &objectif);
    void modifier(ObjectifEpargne &objectif);
    void supprimer(int id);

    Progression progression(const ObjectifEpargne &objectif,
                            const QDate &reference = QDate::currentDate()) const;

signals:
    void donneesModifiees();

private:
    IRepository<ObjectifEpargne> *m_depot;
    const TransactionService *m_transactions;
};

#endif // OBJECTIFSERVICE_H
