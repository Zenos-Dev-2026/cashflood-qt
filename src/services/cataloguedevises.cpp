#include "services/cataloguedevises.h"

#include <QLocale>
#include <QSet>

#include <algorithm>

namespace {
/** @brief Monnaies sans centimes en usage courant. */
int decimalesPour(const QString &code)
{
    static const QSet<QString> sansDecimales{
        QStringLiteral("XOF"), QStringLiteral("XAF"), QStringLiteral("KMF"), QStringLiteral("GNF"),
        QStringLiteral("JPY"), QStringLiteral("KRW"), QStringLiteral("RWF"), QStringLiteral("BIF"),
        QStringLiteral("DJF"), QStringLiteral("XPF"), QStringLiteral("VND"), QStringLiteral("UGX")};
    return sansDecimales.contains(code) ? 0 : 2;
}

/** @brief Noms francais des monnaies courantes que Qt ne fournit qu'en anglais ou en ecriture locale. */
QString nomFrancais(const QString &code)
{
    static const QHash<QString, QString> noms{
        {QStringLiteral("USD"), QStringLiteral("Dollar américain")},
        {QStringLiteral("GBP"), QStringLiteral("Livre sterling")},
        {QStringLiteral("CNY"), QStringLiteral("Yuan chinois")},
        {QStringLiteral("JPY"), QStringLiteral("Yen japonais")},
        {QStringLiteral("NGN"), QStringLiteral("Naira nigérian")},
        {QStringLiteral("GHS"), QStringLiteral("Cedi ghanéen")},
        {QStringLiteral("INR"), QStringLiteral("Roupie indienne")},
        {QStringLiteral("RUB"), QStringLiteral("Rouble russe")},
        {QStringLiteral("BRL"), QStringLiteral("Réal brésilien")},
        {QStringLiteral("ZAR"), QStringLiteral("Rand sud-africain")},
        {QStringLiteral("AED"), QStringLiteral("Dirham des Émirats arabes unis")},
        {QStringLiteral("SAR"), QStringLiteral("Riyal saoudien")},
        {QStringLiteral("KES"), QStringLiteral("Shilling kényan")},
        {QStringLiteral("EGP"), QStringLiteral("Livre égyptienne")},
        {QStringLiteral("TRY"), QStringLiteral("Livre turque")},
        {QStringLiteral("KRW"), QStringLiteral("Won sud-coréen")},
        {QStringLiteral("XOF"), QStringLiteral("Franc CFA (BCEAO)")},
        {QStringLiteral("XAF"), QStringLiteral("Franc CFA (BEAC)")}};
    return noms.value(code);
}

/** @brief Vrai si le texte s'ecrit en alphabet latin (lisible dans une interface francaise). */
bool estLatin(const QString &texte)
{
    for (const QChar caractere : texte) {
        if (caractere.unicode() >= 0x0250 && !caractere.isSpace()) {
            return false;
        }
    }
    return true;
}
/** @brief Vrai si le symbole ne contient pas de lettres d'un autre alphabet (₦, £ et € sont acceptes). */
bool symboleLisible(const QString &symbole)
{
    for (const QChar caractere : symbole) {
        if (caractere.isLetter() && caractere.unicode() >= 0x0250) {
            return false;
        }
    }
    return !symbole.trimmed().isEmpty();
}
} // namespace

const CatalogueDevises &CatalogueDevises::instance()
{
    static const CatalogueDevises catalogue;
    return catalogue;
}

CatalogueDevises::CatalogueDevises()
{
    // Pour chaque code : nom francais si possible, sinon anglais, sinon celui de la locale.
    struct Candidat {
        QString nom;
        QString symbole;
        int priorite = 3;
    };
    QHash<QString, Candidat> retenus;
    const QList<QLocale> locales =
        QLocale::matchingLocales(QLocale::AnyLanguage, QLocale::AnyScript, QLocale::AnyCountry);
    for (const QLocale &locale : locales) {
        const QString code = locale.currencySymbol(QLocale::CurrencyIsoCode);
        if (code.size() != 3) {
            continue;
        }
        const QString nom = locale.currencySymbol(QLocale::CurrencyDisplayName);
        int priorite = 2;
        if (locale.language() == QLocale::French) {
            priorite = 0;
        } else if (locale.language() == QLocale::English) {
            priorite = 1;
        }
        if (nom.isEmpty() || !estLatin(nom)) {
            priorite = 3;
        }
        Candidat &actuel = retenus[code];
        if (actuel.nom.isEmpty() || priorite < actuel.priorite) {
            actuel.nom = nom;
            actuel.symbole = locale.currencySymbol(QLocale::CurrencySymbol);
            actuel.priorite = priorite;
        }
    }

    for (auto it = retenus.constBegin(); it != retenus.constEnd(); ++it) {
        QString nom = nomFrancais(it.key());
        if (nom.isEmpty() && it.value().priorite < 3) {
            nom = it.value().nom;
        }
        if (!nom.isEmpty()) {
            nom[0] = nom.at(0).toUpper();
        }
        QString symbole = symboleLisible(it.value().symbole) ? it.value().symbole : it.key();
        if (it.key() == Devise::reference() || it.key() == QLatin1String("XAF")) {
            symbole = QStringLiteral("FCFA");
        }
        m_devises.append(Devise(it.key(), nom, symbole, decimalesPour(it.key())));
    }
    std::sort(m_devises.begin(), m_devises.end(), [](const Devise &a, const Devise &b) {
        if ((a.code() == Devise::reference()) != (b.code() == Devise::reference())) {
            return a.code() == Devise::reference();
        }
        return a.code() < b.code();
    });
    for (int i = 0; i < m_devises.size(); ++i) {
        m_index.insert(m_devises.at(i).code(), i);
    }
}

Devise CatalogueDevises::devise(const QString &code) const
{
    const int i = m_index.value(code.toUpper(), -1);
    return i >= 0 ? m_devises.at(i) : Devise(code);
}
