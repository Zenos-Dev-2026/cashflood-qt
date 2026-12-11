#include "budget.h"

#include <QObject>

#include <cmath>

namespace {

constexpr int LONGUEUR_MAX_NOM = 60;
constexpr qint64 POURCENT_ALERTE = 80;   // alerte a partir de 80 % du plafond

} // namespace

/** @brief Ajoute un nombre de mois sans utiliser QDate::addMonths (absent en Qt 5.12). */
QDate Budget::ajouterMois(const QDate &date, int nombreMois)
{
    const qint64 total = static_cast<qint64>(date.year()) * 12 + (date.month() - 1) + nombreMois;
    qint64 annee = total / 12;
    int mois = static_cast<int>(total % 12) + 1;
    if (mois <= 0) {
        mois += 12;
        --annee;
    }
    const int jour = qMin(date.day(), QDate(static_cast<int>(annee), mois, 1).daysInMonth());
    return QDate(static_cast<int>(annee), mois, jour);
}

/** @brief Ajoute un nombre d'annees en conservant un jour valide (29 fevrier inclus). */
QDate Budget::ajouterAnnees(const QDate &date, int nombreAnnees)
{
    return ajouterMois(date, nombreAnnees * 12);
}

/** @brief Division entiere « plancher », y compris pour les nombres negatifs. */
int Budget::divisionPlancher(int numerateur, int denominateur)
{
    const int quotient = numerateur / denominateur;
    const int reste = numerateur % denominateur;
    if (reste != 0 && ((reste < 0) != (denominateur < 0))) {
        return quotient - 1;
    }
    return quotient;
}

/** @brief Construit un budget ; l'identifiant 0 signifie « non persiste ». */
Budget::Budget(int id,
               const QString &nom,
               qint64 plafond,
               Periode periode,
               const QDate &dateDebut)
    : Entite(id),
      m_nom(nom.trimmed()),
      m_plafond(plafond),
      m_periode(periode),
      m_dateDebut(dateDebut),
      m_categorieIds()
{
}

QString Budget::nom() const
{
    return m_nom;
}

qint64 Budget::plafond() const
{
    return m_plafond;
}

Periode Budget::periode() const
{
    return m_periode;
}

QDate Budget::dateDebut() const
{
    return m_dateDebut;
}

QSet<int> Budget::categorieIds() const
{
    return m_categorieIds;
}

void Budget::setNom(const QString &nom)
{
    m_nom = nom.trimmed();
}

void Budget::setPlafond(qint64 plafond)
{
    m_plafond = plafond;
}

void Budget::setPeriode(Periode periode)
{
    m_periode = periode;
}

void Budget::setDateDebut(const QDate &dateDebut)
{
    m_dateDebut = dateDebut;
}

void Budget::setCategorieIds(const QSet<int> &ids)
{
    m_categorieIds.clear();
    for (int id : ids) {
        if (id > 0) {
            m_categorieIds.insert(id);
        }
    }
}

void Budget::ajouterCategorie(int categorieId)
{
    if (categorieId > 0) {
        m_categorieIds.insert(categorieId);
    }
}

void Budget::retirerCategorie(int categorieId)
{
    m_categorieIds.remove(categorieId);
}

bool Budget::estValide(QString *erreur) const
{
    if (m_nom.isEmpty()) {
        if (erreur) {
            *erreur = QObject::tr("Le nom du budget est obligatoire.");
        }
        return false;
    }
    if (m_nom.size() > LONGUEUR_MAX_NOM) {
        if (erreur) {
            *erreur = QObject::tr("Le nom du budget ne doit pas depasser %1 caracteres.")
                          .arg(LONGUEUR_MAX_NOM);
        }
        return false;
    }
    if (m_plafond <= 0) {
        if (erreur) {
            *erreur = QObject::tr("Le plafond du budget doit etre strictement positif.");
        }
        return false;
    }
    if (!m_dateDebut.isValid()) {
        if (erreur) {
            *erreur = QObject::tr("La date de debut du budget est invalide.");
        }
        return false;
    }
    if (m_categorieIds.isEmpty()) {
        if (erreur) {
            *erreur = QObject::tr("Un budget doit couvrir au moins une categorie.");
        }
        return false;
    }
    return true;
}

QString Budget::description() const
{
    return QObject::tr("Budget %1 (%2)").arg(m_nom, periodeVersTexte(m_periode));
}

QPair<QDate, QDate> Budget::periodeCourante(const QDate &reference) const
{
    const QDate ref = reference.isValid() ? reference : QDate::currentDate();
    const QDate debut = m_dateDebut.isValid() ? m_dateDebut : ref;

    if (m_periode == Periode::Hebdomadaire) {
        const int nombreSemaines = divisionPlancher(debut.daysTo(ref), 7);
        const QDate debutPeriode = debut.addDays(nombreSemaines * 7);
        return qMakePair(debutPeriode, debutPeriode.addDays(6));
    }

    if (m_periode == Periode::Annuelle) {
        int nombreAnnees = ref.year() - debut.year();
        const QDate borne = ajouterAnnees(debut, nombreAnnees);
        if (ref < borne) {
            --nombreAnnees;
        }
        const QDate debutPeriode = ajouterAnnees(debut, nombreAnnees);
        return qMakePair(debutPeriode, ajouterAnnees(debut, nombreAnnees + 1).addDays(-1));
    }

    // On compare au vrai debut de periode (ajouterMois ramene le 31 au dernier
    // jour des mois courts) : comparer les numeros de jour excluait par exemple
    // le 28 fevrier d'un budget commence le 31 janvier.
    int nombreMois = (ref.year() - debut.year()) * 12 + (ref.month() - debut.month());
    if (ref < ajouterMois(debut, nombreMois)) {
        --nombreMois;
    }
    const QDate debutPeriode = ajouterMois(debut, nombreMois);
    return qMakePair(debutPeriode, ajouterMois(debut, nombreMois + 1).addDays(-1));
}

bool Budget::couvre(int categorieId) const
{
    return m_categorieIds.contains(categorieId);
}

double Budget::taux(qint64 depense) const
{
    if (m_plafond <= 0) {
        return 0.0;
    }
    const qint64 depensePositive = qMax<qint64>(depense, 0);
    return static_cast<double>(depensePositive) / static_cast<double>(m_plafond);
}

EtatBudget Budget::etat(qint64 depense) const
{
    // Comparaison en entiers : avec des doubles, 800 / 1000 peut valoir un peu
    // moins que 0,8 (precision etendue en compilation Release 32 bits).
    if (m_plafond <= 0 || depense <= 0) {
        return EtatBudget::Ok;
    }
    if (depense >= m_plafond) {
        return EtatBudget::Depasse;
    }
    if (depense * 100 >= m_plafond * POURCENT_ALERTE) {
        return EtatBudget::Alerte;
    }
    return EtatBudget::Ok;
}

QString Budget::periodeVersTexte(Periode periode)
{
    if (periode == Periode::Hebdomadaire) {
        return QObject::tr("Hebdomadaire");
    }
    if (periode == Periode::Annuelle) {
        return QObject::tr("Annuelle");
    }
    return QObject::tr("Mensuelle");
}

Periode Budget::texteVersPeriode(const QString &texte, bool *ok)
{
    const QString valeur = texte.trimmed().toLower();
    if (valeur == QStringLiteral("hebdomadaire")) {
        if (ok) {
            *ok = true;
        }
        return Periode::Hebdomadaire;
    }
    if (valeur == QStringLiteral("annuelle")) {
        if (ok) {
            *ok = true;
        }
        return Periode::Annuelle;
    }
    if (valeur == QStringLiteral("mensuelle")) {
        if (ok) {
            *ok = true;
        }
        return Periode::Mensuelle;
    }
    if (ok) {
        *ok = false;
    }
    return Periode::Mensuelle;
}

QString Budget::etatVersTexte(EtatBudget etat)
{
    if (etat == EtatBudget::Depasse) {
        return QObject::tr("Depasse");
    }
    if (etat == EtatBudget::Alerte) {
        return QObject::tr("Alerte");
    }
    return QObject::tr("Ok");
}
