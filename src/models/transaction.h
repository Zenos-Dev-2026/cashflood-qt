#ifndef TRANSACTION_H
#define TRANSACTION_H

#include "core/entite.h"
#include "core/types.h"

#include <QDate>
#include <QString>
#include <memory>

/**
 * @brief Classe abstraite de base des mouvements d'argent.
 *
 * Une transaction ne sait pas si elle est un revenu ou une depense :
 * c'est le role des classes filles, par impactSur(). Ce polymorphisme
 * evite tout test de type dans les services et dans l'interface.
 */
class Transaction : public Entite
{
public:
    virtual qint64 impactSur(int compteId) const = 0;
    virtual TypeTransaction type() const = 0;
    virtual QString libelleType() const = 0;

    bool estValide(QString *erreur = nullptr) const override;

    int compteId() const { return m_compteId; }
    void setCompteId(int compteId) { m_compteId = compteId; }

    int categorieId() const { return m_categorieId; }
    void setCategorieId(int categorieId) { m_categorieId = categorieId; }

    qint64 montant() const { return m_montant; }
    void setMontant(qint64 montant);

    QDate date() const { return m_date; }
    void setDate(const QDate &date) { m_date = date; }

    QString libelle() const { return m_libelle; }
    void setLibelle(const QString &libelle) { m_libelle = libelle.trimmed(); }

    QString description() const override;

protected:
    Transaction(int id,
                int compteId,
                int categorieId,
                qint64 montant,
                const QDate &date,
                const QString &libelle);

private:
    int     m_compteId;
    int     m_categorieId;
    qint64  m_montant;
    QDate   m_date;
    QString m_libelle;
};

/**
 * @brief Raccourci pour un pointeur partage vers une transaction.
 */
using TransactionPtr = std::shared_ptr<Transaction>;

#endif // TRANSACTION_H
