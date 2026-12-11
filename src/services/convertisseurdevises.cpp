#include "services/convertisseurdevises.h"

#include "core/validationexception.h"
#include "services/cataloguedevises.h"

#include <QLocale>
#include <QObject>

namespace {
const double EURO_EN_FCFA = 655.957;
const QDate DATE_PARITE(1999, 1, 1);
} // namespace

ConvertisseurDevises::ConvertisseurDevises(TauxChangeRepository *depot) : m_depot(depot) {}

double ConvertisseurDevises::pariteFixe(const QString &code)
{
    const QString c = code.toUpper();
    if (c == Devise::reference() || c == QLatin1String("XAF")) {
        return 1.0;   // les deux francs CFA sont a parite
    }
    if (c == QLatin1String("EUR")) {
        return EURO_EN_FCFA;
    }
    if (c == QLatin1String("KMF")) {
        return EURO_EN_FCFA / 491.96775;   // 1 EUR = 491,96775 francs comoriens
    }
    if (c == QLatin1String("CVE")) {
        return EURO_EN_FCFA / 110.265;     // 1 EUR = 110,265 escudos cap-verdiens
    }
    return 0.0;
}

bool ConvertisseurDevises::estFixe(const QString &code)
{
    return pariteFixe(code) > 0.0;
}

double ConvertisseurDevises::taux(const QString &code) const
{
    const double fixe = pariteFixe(code);
    if (fixe > 0.0 || !m_depot) {
        return fixe;
    }
    for (const TauxChangeRepository::Taux &ligne : m_depot->derniersTaux()) {
        if (ligne.code().compare(code, Qt::CaseInsensitive) == 0) {
            return ligne.valeur();
        }
    }
    return 0.0;
}

QVector<TauxChangeRepository::Taux> ConvertisseurDevises::tauxConnus() const
{
    QVector<TauxChangeRepository::Taux> liste;
    for (const QString &code : {QStringLiteral("EUR"), QStringLiteral("XAF"), QStringLiteral("KMF"),
                                QStringLiteral("CVE")}) {
        liste.append(TauxChangeRepository::Taux(code, pariteFixe(code), DATE_PARITE,
                                                QObject::tr("parité fixe")));
    }
    if (m_depot) {
        for (const TauxChangeRepository::Taux &ligne : m_depot->derniersTaux()) {
            if (!estFixe(ligne.code())) {
                liste.append(ligne);
            }
        }
    }
    return liste;
}

double ConvertisseurDevises::convertir(double montant, const QString &de, const QString &vers) const
{
    const double tauxDe = taux(de);
    const double tauxVers = taux(vers);
    if (tauxDe <= 0.0 || tauxVers <= 0.0) {
        const QString inconnue = tauxDe <= 0.0 ? de : vers;
        throw ValidationException(
            QObject::tr("Le taux de %1 n'est pas encore connu : indiquez-le dans « Taux de change ».")
                .arg(inconnue.toUpper()));
    }
    return montant * tauxDe / tauxVers;
}

void ConvertisseurDevises::definirTaux(const QString &code, double valeur)
{
    if (estFixe(code)) {
        throw ValidationException(
            QObject::tr("%1 a une parité fixe avec le franc CFA : son taux ne se modifie pas.")
                .arg(code.toUpper()));
    }
    if (valeur <= 0.0) {
        throw ValidationException(QObject::tr("Le taux doit être supérieur à zéro."));
    }
    if (m_depot) {
        m_depot->enregistrer(CatalogueDevises::instance().devise(code), valeur,
                             QDate::currentDate());
    }
}

QString ConvertisseurDevises::formater(double montant, const QString &code)
{
    const Devise devise = CatalogueDevises::instance().devise(code);
    const QLocale francais(QLocale::French);
    return QStringLiteral("%1 %2").arg(francais.toString(montant, 'f', devise.decimales()),
                                       devise.symbole());
}
