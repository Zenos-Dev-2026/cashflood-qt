#ifndef VIREMENTSERVICE_H
#define VIREMENTSERVICE_H

#include "data/irepository.h"
#include "models/virement.h"

#include <QObject>
#include <QVector>

/**
 * @brief Virements entre comptes : enregistrement, historique, annulation.
 *
 * Les soldes en tiennent compte via TransactionService (definirVirements),
 * qui lit le meme depot.
 */
class VirementService final : public QObject
{
    Q_OBJECT

public:
    explicit VirementService(IRepository<Virement> *depot, QObject *parent = nullptr);

    /** @brief Tous les virements, du plus recent au plus ancien. */
    QVector<VirementPtr> virements() const;

    /** @throws ValidationException si le virement est invalide. */
    void ajouter(Virement &virement);
    /** @brief Annule un virement : les deux soldes reviennent a leur valeur d'avant. */
    void supprimer(int id);

signals:
    void donneesModifiees();

private:
    IRepository<Virement> *m_depot;
};

#endif // VIREMENTSERVICE_H
