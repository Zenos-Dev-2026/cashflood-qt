#include "bourse/instrument.h"

#include <QObject>

Instrument::Instrument(int id, const QString &symbole, const QString &nom, const QString &devise)
    : Entite(id),
      m_symbole(symbole.trimmed()),
      m_nom(nom.trimmed()),
      m_devise(devise.trimmed().toUpper())
{
}

bool Instrument::estValide(QString *erreur) const
{
    QString probleme;
    if (m_symbole.isEmpty()) {
        probleme = QObject::tr("Le symbole du titre est obligatoire (ex. SNTS, aapl.us).");
    } else if (m_symbole.contains(QLatin1Char(' '))) {
        probleme = QObject::tr("Le symbole ne doit pas contenir d'espace.");
    } else if (m_nom.isEmpty()) {
        probleme = QObject::tr("Donnez un nom au titre.");
    } else if (m_devise.size() != 3) {
        probleme = QObject::tr("Choisissez la devise de cotation.");
    }
    if (erreur) {
        *erreur = probleme;
    }
    return probleme.isEmpty();
}

QString Instrument::description() const
{
    return QStringLiteral("%1 (%2)").arg(m_nom, m_symbole);
}
