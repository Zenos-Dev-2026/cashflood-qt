#ifndef COMPTE_H
#define COMPTE_H

#include "core/entite.h"
#include "core/types.h"

#include <QColor>
#include <QString>
#include <memory>

/**
 * @brief Un compte de l'utilisateur : mobile money, epargne, banque...
 *
 * Le compte ne calcule jamais son solde : il ne connait que son solde
 * initial. Le solde courant est la somme des impacts des transactions,
 * calculee par TransactionService.
 */
class Compte final : public Entite
{
public:
    explicit Compte(int id = 0);

    QString nom() const { return m_nom; }
    void setNom(const QString &nom);

    TypeCompte type() const { return m_type; }
    void setType(TypeCompte type) { m_type = type; }

    qint64 soldeInitial() const { return m_soldeInitial; }
    void setSoldeInitial(qint64 soldeInitial) { m_soldeInitial = soldeInitial; }

    int position() const { return m_position; }
    void setPosition(int position) { m_position = position; }

    QColor couleur() const { return m_couleur; }
    void setCouleur(const QColor &couleur) { m_couleur = couleur; }

    bool estValide(QString *erreur = nullptr) const override;
    QString description() const override;

    static QString libelleType(TypeCompte type);

private:
    QString    m_nom;
    TypeCompte m_type;
    qint64     m_soldeInitial;
    int        m_position;
    QColor     m_couleur;
};

/**
 * @brief Raccourci pour un pointeur partage vers un compte.
 */
using ComptePtr = std::shared_ptr<Compte>;

#endif // COMPTE_H
