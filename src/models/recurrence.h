#ifndef RECURRENCE_H
#define RECURRENCE_H

#include "core/entite.h"
#include "core/types.h"

#include <QDate>
#include <QString>
#include <QVector>

#include <memory>

/** @brief Rythme d'une operation recurrente (valeurs enregistrees en base). */
enum class Frequence {
    Quotidienne  = 0,
    Hebdomadaire = 1,
    Mensuelle    = 2,
    Annuelle     = 3
};

/**
 * @brief Modele d'operation qui se repete : loyer, salaire, abonnement, tontine...
 *
 * La recurrence ne stocke pas la date de sa prochaine echeance mais le nombre
 * d'echeances deja transformees en transactions. L'echeance de rang n est
 * toujours calculee depuis la date de debut (debut + n mois, par exemple) :
 * un loyer commence le 31 tombe le 28 ou 29 fevrier, puis revient au 31 mars.
 */
class Recurrence final : public Entite
{
public:
    /** @brief Nombre maximal d'echeances creees d'un coup pour une recurrence (garde-fou). */
    static constexpr int MAX_ECHEANCES_PAR_GENERATION = 400;

    Recurrence(int id, int compteId, int categorieId, TypeTransaction type, qint64 montant,
               const QString &libelle, Frequence frequence, const QDate &dateDebut,
               const QDate &dateFin = QDate(), int nombreGenerees = 0, bool active = true);

    int compteId() const { return m_compteId; }
    int categorieId() const { return m_categorieId; }
    TypeTransaction type() const { return m_type; }
    qint64 montant() const { return m_montant; }
    QString libelle() const { return m_libelle; }
    Frequence frequence() const { return m_frequence; }
    QDate dateDebut() const { return m_dateDebut; }
    /** @brief Derniere date possible ; date invalide = sans fin. */
    QDate dateFin() const { return m_dateFin; }
    int nombreGenerees() const { return m_nombreGenerees; }
    bool estActive() const { return m_active; }

    void setActive(bool active) { m_active = active; }

    bool estValide(QString *erreur = nullptr) const override;
    QString description() const override;

    /** @brief Date de l'echeance de rang donne (0 = date de debut). */
    QDate echeance(int rang) const;
    /** @brief Prochaine echeance a creer ; date invalide si la recurrence est terminee. */
    QDate prochaineEcheance() const;
    /** @brief Vrai si la date de fin est depassee : plus rien ne sera cree. */
    bool estTerminee() const;
    /** @brief Echeances pas encore creees dont la date est passee ou egale a « jusqua ». */
    QVector<QDate> echeancesDues(const QDate &jusqua) const;
    /** @brief Enregistre que « nombre » echeances supplementaires ont ete creees. */
    void marquerGenerees(int nombre);

    /** @brief Montant ramene a un mois (hebdomadaire x 52/12, annuel / 12...). */
    qint64 montantMensuel() const;

    static QString nomFrequence(Frequence frequence);
    static Frequence frequenceDepuisInt(int valeur);

private:
    int m_compteId;
    int m_categorieId;
    TypeTransaction m_type;
    qint64 m_montant;
    QString m_libelle;
    Frequence m_frequence;
    QDate m_dateDebut;
    QDate m_dateFin;
    int m_nombreGenerees;
    bool m_active;
};

using RecurrencePtr = std::shared_ptr<Recurrence>;

#endif // RECURRENCE_H
