#include "models/depense.h"

#include <QObject>

qint64 Depense::impactSur(int compteId) const
{
    return (compteId == this->compteId()) ? -montant() : 0;
}

QString Depense::libelleType() const
{
    return QObject::tr("Dépense");
}
