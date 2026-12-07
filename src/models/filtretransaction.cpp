#include "filtretransaction.h"

#include <QObject>
#include <Qt>

bool FiltreTransaction::estCoherent(QString *erreur) const
{
    if (m_dateDebut.has_value() && m_dateFin.has_value() && *m_dateDebut > *m_dateFin) {
        if (erreur) {
            *erreur = QObject::tr("La date de debut doit preceder la date de fin.");
        }
        return false;
    }
    if (m_montantMin.has_value() && m_montantMax.has_value() && *m_montantMin > *m_montantMax) {
        if (erreur) {
            *erreur = QObject::tr("Le montant minimum ne doit pas depasser le montant maximum.");
        }
        return false;
    }
    return true;
}

bool FiltreTransaction::estVide() const
{
    return !m_dateDebut.has_value() && !m_dateFin.has_value()
           && !m_compteId.has_value() && !m_categorieId.has_value()
           && !m_type.has_value() && !m_montantMin.has_value()
           && !m_montantMax.has_value() && !m_texte.has_value();
}

bool FiltreTransaction::correspond(const Transaction &transaction) const
{
    if (m_dateDebut.has_value() && transaction.date() < *m_dateDebut) {
        return false;
    }
    if (m_dateFin.has_value() && transaction.date() > *m_dateFin) {
        return false;
    }
    if (m_compteId.has_value() && transaction.compteId() != *m_compteId) {
        return false;
    }
    if (m_categorieId.has_value() && transaction.categorieId() != *m_categorieId) {
        return false;
    }
    if (m_type.has_value() && transaction.type() != *m_type) {
        return false;
    }
    if (m_montantMin.has_value() && transaction.montant() < *m_montantMin) {
        return false;
    }
    if (m_montantMax.has_value() && transaction.montant() > *m_montantMax) {
        return false;
    }
    if (m_texte.has_value() && !m_texte->isEmpty()
        && !transaction.libelle().contains(*m_texte, Qt::CaseInsensitive)) {
        return false;
    }
    return true;
}

void FiltreTransaction::setDateDebut(const QDate &date)
{
    if (date.isValid()) {
        m_dateDebut = date;
    } else {
        m_dateDebut.reset();
    }
}

void FiltreTransaction::setDateFin(const QDate &date)
{
    if (date.isValid()) {
        m_dateFin = date;
    } else {
        m_dateFin.reset();
    }
}

void FiltreTransaction::setCompteId(int id)
{
    if (id > 0) {
        m_compteId = id;
    } else {
        m_compteId.reset();
    }
}

void FiltreTransaction::setCategorieId(int id)
{
    if (id > 0) {
        m_categorieId = id;
    } else {
        m_categorieId.reset();
    }
}

void FiltreTransaction::setType(TypeTransaction type)
{
    m_type = type;
}

void FiltreTransaction::setMontantMin(qint64 montant)
{
    if (montant > 0) {
        m_montantMin = montant;
    } else {
        m_montantMin.reset();
    }
}

void FiltreTransaction::setMontantMax(qint64 montant)
{
    if (montant > 0) {
        m_montantMax = montant;
    } else {
        m_montantMax.reset();
    }
}

void FiltreTransaction::setTexte(const QString &texte)
{
    const QString valeur = texte.trimmed();
    if (valeur.isEmpty()) {
        m_texte.reset();
    } else {
        m_texte = valeur;
    }
}

void FiltreTransaction::effacer()
{
    m_dateDebut.reset();
    m_dateFin.reset();
    m_compteId.reset();
    m_categorieId.reset();
    m_type.reset();
    m_montantMin.reset();
    m_montantMax.reset();
    m_texte.reset();
}

std::optional<QDate> FiltreTransaction::dateDebut() const
{
    return m_dateDebut;
}

std::optional<QDate> FiltreTransaction::dateFin() const
{
    return m_dateFin;
}

std::optional<int> FiltreTransaction::compteId() const
{
    return m_compteId;
}

std::optional<int> FiltreTransaction::categorieId() const
{
    return m_categorieId;
}

std::optional<TypeTransaction> FiltreTransaction::type() const
{
    return m_type;
}

std::optional<qint64> FiltreTransaction::montantMin() const
{
    return m_montantMin;
}

std::optional<qint64> FiltreTransaction::montantMax() const
{
    return m_montantMax;
}

std::optional<QString> FiltreTransaction::texte() const
{
    return m_texte;
}
