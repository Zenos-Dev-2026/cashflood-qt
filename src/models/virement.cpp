#include "models/virement.h"

#include <QObject>

Virement::Virement(int id, int compteSource, int compteDestination, qint64 montant,
                   const QDate &date, const QString &libelle)
    : Entite(id),
      m_compteSource(compteSource),
      m_compteDestination(compteDestination),
      m_montant(montant),
      m_date(date),
      m_libelle(libelle.trimmed())
{
}

qint64 Virement::impactSur(int compteId) const
{
    if (compteId == m_compteSource) {
        return -m_montant;
    }
    if (compteId == m_compteDestination) {
        return m_montant;
    }
    return 0;
}

bool Virement::estValide(QString *erreur) const
{
    QString probleme;
    if (m_compteSource <= 0 || m_compteDestination <= 0) {
        probleme = QObject::tr("Choisissez le compte de départ et le compte d'arrivée.");
    } else if (m_compteSource == m_compteDestination) {
        probleme = QObject::tr("Les comptes de départ et d'arrivée doivent être différents.");
    } else if (m_montant <= 0) {
        probleme = QObject::tr("Le montant doit être supérieur à zéro.");
    } else if (!m_date.isValid()) {
        probleme = QObject::tr("La date du virement est invalide.");
    }
    if (erreur) {
        *erreur = probleme;
    }
    return probleme.isEmpty();
}

QString Virement::description() const
{
    return QObject::tr("Virement de %1 FCFA le %2")
        .arg(QString::number(m_montant), m_date.toString(QStringLiteral("dd/MM/yyyy")));
}
