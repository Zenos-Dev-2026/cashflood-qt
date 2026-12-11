#ifndef CARTEOBJECTIF_H
#define CARTEOBJECTIF_H

#include "models/objectifepargne.h"
#include "services/objectifservice.h"

#include <QFrame>

/**
 * @brief Carte d'un objectif d'epargne : nom, compte, barre de progression,
 * reste a reunir et effort mensuel conseille, avec « Modifier » et « Supprimer ».
 */
class CarteObjectif final : public QFrame
{
    Q_OBJECT

public:
    CarteObjectif(const ObjectifEpargne &objectif, const QString &nomCompte,
                  const ObjectifService::Progression &progression, QWidget *parent = nullptr);

signals:
    void modificationDemandee(int id);
    void suppressionDemandee(int id);

private:
    static QString montant(qint64 valeur);
};

#endif // CARTEOBJECTIF_H
