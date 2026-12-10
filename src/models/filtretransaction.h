#ifndef FILTRETRANSACTION_H
#define FILTRETRANSACTION_H

#include "transaction.h"

#include <QDate>
#include <QString>

#include <optional>

/**
 * @brief Objet valeur representant les criteres de recherche d'une transaction.
 * Chaque critere absent (std::optional) signifie « sans filtre ».
 * Le repository peut traduire ces criteres en clause WHERE parametree ;
 * correspond() fournit le filtrage memoire equivalent.
 */
class FiltreTransaction
{
public:
    /** @brief Construit un filtre vide (aucun critere actif). */
    FiltreTransaction() = default;

    /** @brief Vrai si aucun critere n'est renseigne. */
    bool estVide() const;

    /** @brief Coherence des bornes : date debut <= date fin et min <= max. */
    bool estCoherent(QString *erreur = nullptr) const;

    /** @brief Vrai si la transaction satisfait tous les criteres actifs. */
    bool correspond(const Transaction &transaction) const;

    /** @brief Filtre sur la date de debut (date invalide = critere efface). */
    void setDateDebut(const QDate &date);

    /** @brief Filtre sur la date de fin (date invalide = critere efface). */
    void setDateFin(const QDate &date);

    /** @brief Filtre sur le compte (identifiant <= 0 = critere efface). */
    void setCompteId(int id);

    /** @brief Filtre sur la categorie (identifiant <= 0 = critere efface). */
    void setCategorieId(int id);

    /** @brief Filtre sur le type de transaction. */
    void setType(TypeTransaction type);

    /** @brief Filtre sur le montant minimum (valeur <= 0 = critere efface). */
    void setMontantMin(qint64 montant);

    /** @brief Filtre sur le montant maximum (valeur <= 0 = critere efface). */
    void setMontantMax(qint64 montant);

    /** @brief Filtre sur un mot-cle du libelle (texte vide = critere efface). */
    void setTexte(const QString &texte);

    /** @brief Efface tous les criteres du filtre. */
    void effacer();

    /** @brief Date de debut activee, ou valeur vide. */
    std::optional<QDate> dateDebut() const;

    /** @brief Date de fin activee, ou valeur vide. */
    std::optional<QDate> dateFin() const;

    /** @brief Identifiant de compte active, ou valeur vide. */
    std::optional<int> compteId() const;

    /** @brief Identifiant de categorie active, ou valeur vide. */
    std::optional<int> categorieId() const;

    /** @brief Type de transaction active, ou valeur vide. */
    std::optional<TypeTransaction> type() const;

    /** @brief Montant minimum active, ou valeur vide. */
    std::optional<qint64> montantMin() const;

    /** @brief Montant maximum active, ou valeur vide. */
    std::optional<qint64> montantMax() const;

    /** @brief Mot-cle de libelle active, ou valeur vide. */
    std::optional<QString> texte() const;

private:
    std::optional<QDate> m_dateDebut;
    std::optional<QDate> m_dateFin;
    std::optional<int> m_compteId;
    std::optional<int> m_categorieId;
    std::optional<TypeTransaction> m_type;
    std::optional<qint64> m_montantMin;
    std::optional<qint64> m_montantMax;
    std::optional<QString> m_texte;
};

#endif // FILTRETRANSACTION_H
