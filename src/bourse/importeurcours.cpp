#include "bourse/importeurcours.h"

#include "core/validationexception.h"

#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QObject>
#include <QStringList>
#include <QTextStream>

SerieCours ImporteurCours::lireFichier(const QString &chemin)
{
    QFile fichier(chemin);
    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw ValidationException(QObject::tr("Impossible d'ouvrir « %1 » : %2")
                                      .arg(QFileInfo(chemin).fileName(), fichier.errorString()));
    }
    QTextStream flux(&fichier);
    flux.setCodec("UTF-8");
    return lireTexte(flux.readAll());
}

QString ImporteurCours::normaliser(const QString &entete)
{
    QString texte = entete.trimmed().toLower();
    texte.remove(QLatin1Char('"'));
    texte.replace(QStringLiteral("ô"), QStringLiteral("o"));
    texte.replace(QStringLiteral("é"), QStringLiteral("e"));
    texte.replace(QStringLiteral("è"), QStringLiteral("e"));
    texte.remove(QChar(0xFEFF));   // BOM d'un fichier enregistre par Excel
    return texte;
}

QDate ImporteurCours::lireDate(const QString &texte)
{
    const QString propre = QString(texte).remove(QLatin1Char('"')).trimmed();
    for (const QString &format : {QStringLiteral("yyyy-MM-dd"), QStringLiteral("dd/MM/yyyy"),
                                  QStringLiteral("dd-MM-yyyy"), QStringLiteral("yyyy/MM/dd"),
                                  QStringLiteral("dd.MM.yyyy")}) {
        const QDate date = QDate::fromString(propre.left(format.size()), format);
        if (date.isValid()) {
            return date;
        }
    }
    return QDate();
}

bool ImporteurCours::lireNombre(QString texte, bool virguleDecimale, double *valeur)
{
    texte.remove(QLatin1Char('"'));
    texte.remove(QLatin1Char(' '));
    texte.remove(QChar(0x00A0));
    texte.remove(QChar(0x202F));
    if (virguleDecimale) {
        if (texte.contains(QLatin1Char(','))) {
            texte.remove(QLatin1Char('.'));         // « 12.500,5 » : le point separe les milliers
            texte.replace(QLatin1Char(','), QLatin1Char('.'));
        } else if (texte.count(QLatin1Char('.')) > 1
                   || (texte.contains(QLatin1Char('.'))
                       && texte.size() - texte.lastIndexOf(QLatin1Char('.')) - 1 == 3)) {
            texte.remove(QLatin1Char('.'));         // « 12.500 » ou « 1.250.000 » : milliers
        }
        // sinon « 12500.5 » : le point est deja la virgule decimale
    }
    bool ok = false;
    const double nombre = texte.toDouble(&ok);
    if (ok && valeur) {
        *valeur = nombre;
    }
    return ok;
}

SerieCours ImporteurCours::lireTexte(const QString &texte)
{
    m_ignorees = 0;
    QStringList lignes = texte.split(QLatin1Char('\n'));
    while (!lignes.isEmpty() && lignes.first().trimmed().isEmpty()) {
        lignes.removeFirst();
    }
    if (lignes.isEmpty()) {
        throw ValidationException(QObject::tr("Le fichier est vide."));
    }

    // Separateur et colonnes d'apres l'en-tete.
    const QString enTete = lignes.takeFirst();
    const QChar separateur = enTete.count(QLatin1Char(';')) > enTete.count(QLatin1Char(','))
                                 ? QLatin1Char(';')
                                 : QLatin1Char(',');
    const bool virguleDecimale = separateur == QLatin1Char(';');
    const QStringList colonnes = enTete.split(separateur);
    int colonneDate = -1;
    int colonneCours = -1;
    int meilleurePriorite = 100;
    const QStringList preferences{QStringLiteral("adj close"), QStringLiteral("cloture"),
                                  QStringLiteral("close"), QStringLiteral("cours"),
                                  QStringLiteral("dernier"), QStringLiteral("prix")};
    for (int i = 0; i < colonnes.size(); ++i) {
        const QString nom = normaliser(colonnes.at(i));
        if (colonneDate < 0 && nom.contains(QStringLiteral("date"))) {
            colonneDate = i;
            continue;
        }
        for (int p = 0; p < preferences.size(); ++p) {
            if (nom.startsWith(preferences.at(p)) && p < meilleurePriorite) {
                meilleurePriorite = p;
                colonneCours = i;
            }
        }
    }
    if (colonneDate < 0 || colonneCours < 0) {
        throw ValidationException(
            QObject::tr("En-tête non reconnu : il faut une colonne « Date » et une colonne de cours "
                        "(« Close », « Clôture » ou « Cours »)."));
    }

    // Une ligne par date ; la derniere lue l'emporte en cas de doublon.
    QMap<QDate, double> parDate;
    for (const QString &ligne : lignes) {
        if (ligne.trimmed().isEmpty()) {
            continue;
        }
        const QStringList champs = ligne.split(separateur);
        double cloture = 0.0;
        const QDate date = champs.size() > colonneDate ? lireDate(champs.at(colonneDate)) : QDate();
        if (!date.isValid() || champs.size() <= colonneCours
            || !lireNombre(champs.at(colonneCours), virguleDecimale, &cloture) || cloture <= 0.0) {
            ++m_ignorees;
            continue;
        }
        parDate.insert(date, cloture);
    }
    if (parDate.isEmpty()) {
        throw ValidationException(QObject::tr("Aucun cours exploitable dans ce fichier."));
    }
    SerieCours serie;
    serie.reserve(parDate.size());
    for (auto it = parDate.constBegin(); it != parDate.constEnd(); ++it) {
        serie.append(PointCours(it.key(), it.value()));
    }
    return serie;
}
