#include "models/revenu.h"

#include <QObject>

qint64 Revenu::impactSur(int compteId) const
{
    return (compteId == this->compteId()) ? montant() : 0;
}

QString Revenu::libelleType() const
{
    return QObject::tr("Revenu");
}
