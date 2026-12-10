#include "models/compte.h"

#include <QObject>

Compte::Compte(int id)
    : Entite(id)
    , m_type(TypeCompte::Portefeuille)
    , m_soldeInitial(0)
    , m_position(0)
{
}

void Compte::setNom(const QString &nom)
{
    m_nom = nom.trimmed();
}

bool Compte::estValide(QString *erreur) const
{
    if (m_nom.isEmpty()) {
        if (erreur) {
            *erreur = QObject::tr("Le nom du compte ne peut pas être vide.");
        }
        return false;
    }
    return true;
}

QString Compte::description() const
{
    return QObject::tr("%1 (%2)").arg(m_nom, libelleType(m_type));
}

QString Compte::libelleType(TypeCompte type)
{
    switch (type) {
    case TypeCompte::MobileMoney:  return QObject::tr("Mobile money");
    case TypeCompte::Epargne:      return QObject::tr("Épargne");
    case TypeCompte::Portefeuille: return QObject::tr("Portefeuille");
    case TypeCompte::Banque:       return QObject::tr("Banque");
    case TypeCompte::Autre:        return QObject::tr("Autre");
    }
    return QObject::tr("Autre");
}
