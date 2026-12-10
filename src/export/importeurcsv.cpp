#include "export/importeurcsv.h"

#include "core/exportexception.h"
#include "export/csvexporter.h"

#include <QFile>
#include <QObject>
#include <QTextStream>

#include <utility>

ImporteurCsv::ImporteurCsv(QHash<QString, int> comptes, QHash<QString, int> categories)
    : m_comptes(std::move(comptes))
    , m_categories(std::move(categories))
{
}

QStringList ImporteurCsv::decouper(const QString &ligne)
{
    QStringList champs;
    QString courant;
    bool entreGuillemets = false;
    for (int i = 0; i < ligne.size(); ++i) {
        const QChar c = ligne.at(i);
        if (entreGuillemets) {
            if (c == QLatin1Char('"')) {
                if (i + 1 < ligne.size() && ligne.at(i + 1) == QLatin1Char('"')) {
                    courant += QLatin1Char('"');   // guillemet double echappe
                    ++i;
                } else {
                    entreGuillemets = false;
                }
            } else {
                courant += c;
            }
        } else if (c == QLatin1Char('"')) {
            entreGuillemets = true;
        } else if (c == QLatin1Char(';')) {
            champs << courant;
            courant.clear();
        } else {
            courant += c;
        }
    }
    champs << courant;
    return champs;
}

QString ImporteurCsv::extraireEnregistrement(const QString &contenu, int &pos, int &numero)
{
    const int debut = pos;
    bool entreGuillemets = false;
    while (pos < contenu.size()) {
        const QChar c = contenu.at(pos);
        if (c == QLatin1Char('"')) {
            // Un guillemet double echappe ("") bascule deux fois : l'etat ne change pas.
            entreGuillemets = !entreGuillemets;
        } else if (c == QLatin1Char('\n')) {
            ++numero;
            if (!entreGuillemets) {
                ++pos;
                return contenu.mid(debut, pos - 1 - debut);
            }
        }
        ++pos;
    }
    return contenu.mid(debut);
}

bool ImporteurCsv::lire(const QString &chemin)
{
    m_lignes.clear();
    m_erreurs.clear();

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw ExportException(QObject::tr("Impossible d'ouvrir le fichier %1 : %2")
                                  .arg(chemin, fichier.errorString()));
    }
    QTextStream flux(&fichier);
    flux.setCodec("UTF-8");   // le BOM eventuel est retire automatiquement

    QString contenu = flux.readAll();
    contenu.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    contenu.replace(QLatin1Char('\r'), QLatin1Char('\n'));

    bool enteteLue = false;
    int numero = 1;   // ligne physique ou commence l'enregistrement courant
    int pos = 0;
    while (pos < contenu.size()) {
        const int debut = numero;
        const QString enregistrement = extraireEnregistrement(contenu, pos, numero);
        if (enregistrement.trimmed().isEmpty()) {
            continue;
        }
        const QStringList champs = decouper(enregistrement);
        if (!enteteLue) {
            enteteLue = true;
            if (champs.first().trimmed().toLower() == QStringLiteral("date")) {
                continue;   // ligne d'en-tete
            }
        }
        analyserLigne(champs, debut);
    }

    if (m_lignes.isEmpty() && m_erreurs.isEmpty()) {
        m_erreurs << QObject::tr("Le fichier ne contient aucune transaction.");
    }
    return m_erreurs.isEmpty();
}

void ImporteurCsv::analyserLigne(const QStringList &champs, int numero)
{
    const QString prefixe = QObject::tr("Ligne %1 : ").arg(numero);
    if (champs.size() != CsvExporter::colonnes().size()) {
        m_erreurs << prefixe + QObject::tr("%1 colonnes attendues (date;libelle;compte;categorie;"
                                           "type;montant), %2 trouvées.")
                                   .arg(CsvExporter::colonnes().size()).arg(champs.size());
        return;
    }

    LigneExport ligne;
    ligne.date = QDate::fromString(champs.at(0).trimmed(), Qt::ISODate);
    if (!ligne.date.isValid()) {
        ligne.date = QDate::fromString(champs.at(0).trimmed(), QStringLiteral("dd/MM/yyyy"));
    }
    if (!ligne.date.isValid()) {
        m_erreurs << prefixe + QObject::tr("date invalide « %1 » (format AAAA-MM-JJ ou JJ/MM/AAAA).")
                                   .arg(champs.at(0));
        return;
    }

    ligne.libelle = champs.at(1).trimmed();
    ligne.compte = champs.at(2).trimmed();
    ligne.categorie = champs.at(3).trimmed();

    const QString type = champs.at(4).trimmed().toLower();
    if (type == QStringLiteral("revenu")) {
        ligne.type = TypeTransaction::Revenu;
    } else if (type == QStringLiteral("depense") || type == QStringLiteral("dépense")) {
        ligne.type = TypeTransaction::Depense;
    } else {
        m_erreurs << prefixe + QObject::tr("type « %1 » inconnu (Revenu ou Depense).").arg(champs.at(4));
        return;
    }

    QString montant = champs.at(5).trimmed();
    montant.remove(QLatin1Char(' '));
    montant.remove(QChar(0x00A0));   // espace insecable des separateurs de milliers
    bool nombre = false;
    ligne.montant = montant.toLongLong(&nombre);
    if (!nombre || ligne.montant <= 0) {
        m_erreurs << prefixe + QObject::tr("montant invalide « %1 » (entier positif attendu).")
                                   .arg(champs.at(5));
        return;
    }

    if (idCompte(ligne.compte) < 0) {
        m_erreurs << prefixe + QObject::tr("compte « %1 » introuvable : créez-le d'abord.")
                                   .arg(ligne.compte);
        return;
    }
    if (idCategorie(ligne.categorie) < 0) {
        m_erreurs << prefixe + QObject::tr("catégorie « %1 » introuvable.").arg(ligne.categorie);
        return;
    }
    m_lignes.append(ligne);
}
