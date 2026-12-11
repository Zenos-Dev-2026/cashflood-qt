#include "models/objectifepargne.h"

#include <QObject>

ObjectifEpargne::ObjectifEpargne(int id, const QString &nom, qint64 montantCible, int compteId,
                                 const QDate &dateLimite)
    : Entite(id),
      m_nom(nom.trimmed()),
      m_montantCible(montantCible),
      m_compteId(compteId),
      m_dateLimite(dateLimite)
{
}

bool ObjectifEpargne::estValide(QString *erreur) const
{
    QString probleme;
    if (m_nom.isEmpty()) {
        probleme = QObject::tr("Donnez un nom à votre objectif.");
    } else if (m_montantCible <= 0) {
        probleme = QObject::tr("Le montant à atteindre doit être supérieur à zéro.");
    } else if (m_compteId <= 0) {
        probleme = QObject::tr("Choisissez le compte sur lequel vous épargnez.");
    }
    if (erreur) {
        *erreur = probleme;
    }
    return probleme.isEmpty();
}

QString ObjectifEpargne::description() const
{
    return QObject::tr("%1 — %2 FCFA").arg(m_nom, QString::number(m_montantCible));
}
