#include "categorie.h"

#include "transaction.h"

#include <QObject>

namespace {
constexpr int LONGUEUR_MAX_NOM = 60;
}

/** @brief Construit une categorie ; l'identifiant 0 signifie « non persistee ». */
Categorie::Categorie(int id,
                     const QString &nom,
                     NatureCategorie nature,
                     const QColor &couleur,
                     const QString &icone)
    : Entite(id),
      m_nom(nom.trimmed()),
      m_nature(nature),
      m_couleur(couleur),
      m_icone(icone.trimmed())
{
}

QString Categorie::nom() const
{
    return m_nom;
}

NatureCategorie Categorie::nature() const
{
    return m_nature;
}

QColor Categorie::couleur() const
{
    return m_couleur;
}

QString Categorie::icone() const
{
    return m_icone;
}

void Categorie::setNom(const QString &nom)
{
    m_nom = nom.trimmed();
}

void Categorie::setNature(NatureCategorie nature)
{
    m_nature = nature;
}

void Categorie::setCouleur(const QColor &couleur)
{
    m_couleur = couleur;
}

void Categorie::setIcone(const QString &icone)
{
    m_icone = icone.trimmed();
}

bool Categorie::estValide(QString *erreur) const
{
    if (m_nom.isEmpty()) {
        if (erreur) {
            *erreur = QObject::tr("Le nom de la categorie est obligatoire.");
        }
        return false;
    }
    if (m_nom.size() > LONGUEUR_MAX_NOM) {
        if (erreur) {
            *erreur = QObject::tr("Le nom de la categorie ne doit pas depasser %1 caracteres.")
                          .arg(LONGUEUR_MAX_NOM);
        }
        return false;
    }
    return true;
}

QString Categorie::description() const
{
    return QObject::tr("Categorie %1 (%2)").arg(m_nom, natureVersTexte(m_nature));
}

bool Categorie::accepte(const Transaction &transaction) const
{
    if (m_nature == NatureCategorie::Revenu) {
        return transaction.type() == TypeTransaction::Revenu;
    }
    return transaction.type() == TypeTransaction::Depense;
}

QString Categorie::natureVersTexte(NatureCategorie nature)
{
    if (nature == NatureCategorie::Revenu) {
        return QObject::tr("Revenu");
    }
    return QObject::tr("Depense");
}

NatureCategorie Categorie::texteVersNature(const QString &texte, bool *ok)
{
    const QString valeur = texte.trimmed().toLower();
    if (valeur == QStringLiteral("revenu")) {
        if (ok) {
            *ok = true;
        }
        return NatureCategorie::Revenu;
    }
    if (valeur == QStringLiteral("depense") || valeur == QStringLiteral("dépense")) {
        if (ok) {
            *ok = true;
        }
        return NatureCategorie::Depense;
    }
    if (ok) {
        *ok = false;
    }
    return NatureCategorie::Depense;
}
