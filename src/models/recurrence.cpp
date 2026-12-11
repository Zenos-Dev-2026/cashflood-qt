#include "models/recurrence.h"

#include <QObject>

#include <limits>

Recurrence::Recurrence(int id, int compteId, int categorieId, TypeTransaction type,
                       qint64 montant, const QString &libelle, Frequence frequence,
                       const QDate &dateDebut, const QDate &dateFin, int nombreGenerees,
                       bool active)
    : Entite(id),
      m_compteId(compteId),
      m_categorieId(categorieId),
      m_type(type),
      m_montant(montant),
      m_libelle(libelle.trimmed()),
      m_frequence(frequence),
      m_dateDebut(dateDebut),
      m_dateFin(dateFin),
      m_nombreGenerees(nombreGenerees < 0 ? 0 : nombreGenerees),
      m_active(active)
{
}

bool Recurrence::estValide(QString *erreur) const
{
    QString probleme;
    if (m_libelle.isEmpty()) {
        probleme = QObject::tr("Le libellé de l'opération récurrente est obligatoire.");
    } else if (m_montant <= 0) {
        probleme = QObject::tr("Le montant doit être supérieur à zéro.");
    } else if (m_compteId <= 0) {
        probleme = QObject::tr("L'opération récurrente doit être rattachée à un compte.");
    } else if (m_categorieId <= 0) {
        probleme = QObject::tr("L'opération récurrente doit avoir une catégorie.");
    } else if (!m_dateDebut.isValid()) {
        probleme = QObject::tr("La date de début est invalide.");
    } else if (m_dateFin.isValid() && m_dateFin < m_dateDebut) {
        probleme = QObject::tr("La date de fin doit suivre la date de début.");
    }
    if (erreur) {
        *erreur = probleme;
    }
    return probleme.isEmpty();
}

QString Recurrence::description() const
{
    return QObject::tr("%1 — %2 FCFA — %3")
        .arg(m_libelle, QString::number(m_montant), nomFrequence(m_frequence).toLower());
}

QDate Recurrence::echeance(int rang) const
{
    switch (m_frequence) {
    case Frequence::Quotidienne:
        return m_dateDebut.addDays(rang);
    case Frequence::Hebdomadaire:
        return m_dateDebut.addDays(7LL * rang);
    case Frequence::Mensuelle:
        return m_dateDebut.addMonths(rang);
    case Frequence::Annuelle:
        return m_dateDebut.addYears(rang);
    }
    return QDate();
}

QDate Recurrence::prochaineEcheance() const
{
    const QDate date = echeance(m_nombreGenerees);
    if (m_dateFin.isValid() && date > m_dateFin) {
        return QDate();
    }
    return date;
}

bool Recurrence::estTerminee() const
{
    return !prochaineEcheance().isValid();
}

QVector<QDate> Recurrence::echeancesDues(const QDate &jusqua) const
{
    QVector<QDate> dates;
    for (int rang = m_nombreGenerees;
         dates.size() < MAX_ECHEANCES_PAR_GENERATION; ++rang) {
        const QDate date = echeance(rang);
        if (!date.isValid() || date > jusqua || (m_dateFin.isValid() && date > m_dateFin)) {
            break;
        }
        dates.append(date);
    }
    return dates;
}

void Recurrence::marquerGenerees(int nombre)
{
    if (nombre > 0 && m_nombreGenerees <= std::numeric_limits<int>::max() - nombre) {
        m_nombreGenerees += nombre;
    }
}

qint64 Recurrence::montantMensuel() const
{
    switch (m_frequence) {
    case Frequence::Quotidienne:
        return m_montant * 365 / 12;
    case Frequence::Hebdomadaire:
        return m_montant * 52 / 12;
    case Frequence::Mensuelle:
        return m_montant;
    case Frequence::Annuelle:
        return m_montant / 12;
    }
    return m_montant;
}

QString Recurrence::nomFrequence(Frequence frequence)
{
    switch (frequence) {
    case Frequence::Quotidienne:
        return QObject::tr("Chaque jour");
    case Frequence::Hebdomadaire:
        return QObject::tr("Chaque semaine");
    case Frequence::Mensuelle:
        return QObject::tr("Chaque mois");
    case Frequence::Annuelle:
        return QObject::tr("Chaque année");
    }
    return QString();
}

Frequence Recurrence::frequenceDepuisInt(int valeur)
{
    switch (valeur) {
    case 0:
        return Frequence::Quotidienne;
    case 1:
        return Frequence::Hebdomadaire;
    case 3:
        return Frequence::Annuelle;
    default:
        return Frequence::Mensuelle;
    }
}
