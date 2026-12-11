#include "core/exportexception.h"
#include "export/csvexporter.h"
#include "export/exporterfactory.h"
#include "export/importeurcsv.h"
#include "export/jsonexporter.h"
#include "export/xmlexporter.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QtTest>

namespace {

LigneExport ligne(const QDate &date, const QString &libelle, const QString &compte,
                  const QString &categorie, TypeTransaction type, qint64 montant)
{
    LigneExport l;
    l.date = date;
    l.libelle = libelle;
    l.compte = compte;
    l.categorie = categorie;
    l.type = type;
    l.montant = montant;
    return l;
}

/** @brief Jeu de donnees commun : accents, separateur et guillemets dans les champs. */
QVector<LigneExport> jeuDeTest()
{
    return {
        ligne(QDate(2026, 1, 15), QStringLiteral("Salaire de janvier"), QStringLiteral("Banque"),
              QStringLiteral("Salaire"), TypeTransaction::Revenu, 350000),
        ligne(QDate(2026, 1, 16), QStringLiteral("Marché ; légumes"), QStringLiteral("MoMo"),
              QStringLiteral("Alimentation"), TypeTransaction::Depense, 12500),
        ligne(QDate(2026, 2, 1), QStringLiteral("Taxi \"Zém\" aller-retour"),
              QStringLiteral("Portefeuille"), QStringLiteral("Transport"),
              TypeTransaction::Depense, 1500),
    };
}

QHash<QString, int> comptesConnus()
{
    return {{QStringLiteral("banque"), 1}, {QStringLiteral("momo"), 2},
            {QStringLiteral("portefeuille"), 3}};
}

QHash<QString, int> categoriesConnues()
{
    return {{QStringLiteral("salaire"), 10}, {QStringLiteral("alimentation"), 11},
            {QStringLiteral("transport"), 12}};
}

QByteArray lireOctets(const QString &chemin)
{
    QFile f(chemin);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    return f.readAll();
}

void ecrireUtf8(const QString &chemin, const QString &contenu)
{
    QFile f(chemin);
    QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(f.errorString()));
    f.write(contenu.toUtf8());
}

void comparerLignes(const QVector<LigneExport> &obtenues, const QVector<LigneExport> &attendues)
{
    QCOMPARE(obtenues.size(), attendues.size());
    for (int i = 0; i < attendues.size(); ++i) {
        QCOMPARE(obtenues.at(i).date, attendues.at(i).date);
        QCOMPARE(obtenues.at(i).libelle, attendues.at(i).libelle);
        QCOMPARE(obtenues.at(i).compte, attendues.at(i).compte);
        QCOMPARE(obtenues.at(i).categorie, attendues.at(i).categorie);
        QCOMPARE(obtenues.at(i).type, attendues.at(i).type);
        QCOMPARE(obtenues.at(i).montant, attendues.at(i).montant);
    }
}

} // namespace

class TestExport : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    // Fabrique
    void fabrique_data();
    void fabrique();
    void fabriqueExtensionInconnue();
    void filtresFichiers();

    // CSV
    void protegerChamp_data();
    void protegerChamp();
    void exportCsvContenu();
    void exportCsvListeVide();

    // JSON
    void exportJson();

    // XML
    void exportXml();

    // Erreurs d'ecriture
    void exportCheminInvalide_data();
    void exportCheminInvalide();

    // Import CSV
    void allerRetourCsv();
    void allerRetourLibelleMultiligne();
    void importNumeroLigneApresMultiligne();
    void importGuillemetNonFerme();
    void importSansEntete();
    void importFormatsTolerants();
    void importLignesVidesIgnorees();
    void importLigneInvalide_data();
    void importLigneInvalide();
    void importToutOuRien();
    void importFichierVide();
    void importFichierAbsent();
    void importRelectureReinitialise();
    void idsInsensiblesALaCasse();

private:
    QString chemin(const QString &nom) const { return m_dossier.filePath(nom); }

    QTemporaryDir m_dossier;
};

void TestExport::initTestCase()
{
    QVERIFY2(m_dossier.isValid(), "dossier temporaire indisponible");
}

// ---------------------------------------------------------------- Fabrique

void TestExport::fabrique_data()
{
    QTest::addColumn<QString>("extension");
    QTest::addColumn<QString>("nom");
    QTest::addColumn<QString>("extensionAttendue");

    QTest::newRow("csv") << "csv" << "CSV" << "csv";
    QTest::newRow("json") << "json" << "JSON" << "json";
    QTest::newRow("xml") << "xml" << "XML" << "xml";
    QTest::newRow("majuscules") << "CSV" << "CSV" << "csv";
    QTest::newRow("casse mixte") << "Json" << "JSON" << "json";
}

void TestExport::fabrique()
{
    QFETCH(QString, extension);
    QFETCH(QString, nom);
    QFETCH(QString, extensionAttendue);

    const std::unique_ptr<IExporter> exporteur = ExporterFactory::creer(extension);
    QVERIFY(exporteur != nullptr);
    QCOMPARE(exporteur->nom(), nom);
    QCOMPARE(exporteur->extension(), extensionAttendue);
}

void TestExport::fabriqueExtensionInconnue()
{
    QVERIFY(ExporterFactory::creer(QStringLiteral("pdf")) == nullptr);
    QVERIFY(ExporterFactory::creer(QString()) == nullptr);
    QVERIFY(ExporterFactory::creer(QStringLiteral(".csv")) == nullptr);
}

void TestExport::filtresFichiers()
{
    const QString filtres = ExporterFactory::filtresFichiers();
    QVERIFY(filtres.contains(QStringLiteral("*.csv")));
    QVERIFY(filtres.contains(QStringLiteral("*.json")));
    QVERIFY(filtres.contains(QStringLiteral("*.xml")));
    QCOMPARE(filtres.split(QStringLiteral(";;")).size(), 3);
}

// ---------------------------------------------------------------- CSV

void TestExport::protegerChamp_data()
{
    QTest::addColumn<QString>("champ");
    QTest::addColumn<QString>("attendu");

    QTest::newRow("simple") << "Courses" << "Courses";
    QTest::newRow("vide") << "" << "";
    QTest::newRow("accents") << QStringLiteral("Épargne") << QStringLiteral("Épargne");
    QTest::newRow("point-virgule") << "a;b" << "\"a;b\"";
    QTest::newRow("guillemet") << "dit \"ok\"" << "\"dit \"\"ok\"\"\"";
    QTest::newRow("retour ligne") << "l1\nl2" << "\"l1\nl2\"";
    QTest::newRow("retour chariot") << "l1\rl2" << "\"l1\rl2\"";
}

void TestExport::protegerChamp()
{
    QFETCH(QString, champ);
    QFETCH(QString, attendu);
    QCOMPARE(CsvExporter::proteger(champ), attendu);
}

void TestExport::exportCsvContenu()
{
    const QString fichier = chemin(QStringLiteral("contenu.csv"));
    CsvExporter().exporter(jeuDeTest(), fichier);

    const QByteArray octets = lireOctets(fichier);
    QVERIFY2(octets.startsWith("\xEF\xBB\xBF"), "le BOM UTF-8 est attendu pour Excel");

    QString texte = QString::fromUtf8(octets.mid(3));
    texte.remove(QLatin1Char('\r'));
    const QStringList lignes = texte.split(QLatin1Char('\n'), QString::SkipEmptyParts);

    QCOMPARE(lignes.size(), 4);
    QCOMPARE(lignes.at(0), QStringLiteral("date;libelle;compte;categorie;type;montant"));
    QCOMPARE(lignes.at(1), QStringLiteral("2026-01-15;Salaire de janvier;Banque;Salaire;Revenu;350000"));
    QCOMPARE(lignes.at(2),
             QStringLiteral("2026-01-16;\"Marché ; légumes\";MoMo;Alimentation;Depense;12500"));
    QCOMPARE(lignes.at(3), QStringLiteral(
                 "2026-02-01;\"Taxi \"\"Zém\"\" aller-retour\";Portefeuille;Transport;Depense;1500"));
}

void TestExport::exportCsvListeVide()
{
    const QString fichier = chemin(QStringLiteral("vide.csv"));
    CsvExporter().exporter({}, fichier);

    QString texte = QString::fromUtf8(lireOctets(fichier).mid(3));
    texte.remove(QLatin1Char('\r'));
    QCOMPARE(texte, CsvExporter::colonnes().join(QLatin1Char(';')) + QLatin1Char('\n'));
}

// ---------------------------------------------------------------- JSON

void TestExport::exportJson()
{
    const QString fichier = chemin(QStringLiteral("export.json"));
    JsonExporter().exporter(jeuDeTest(), fichier);

    QJsonParseError erreur;
    const QJsonDocument doc = QJsonDocument::fromJson(lireOctets(fichier), &erreur);
    QCOMPARE(erreur.error, QJsonParseError::NoError);
    QVERIFY(doc.isObject());

    const QJsonObject racine = doc.object();
    QCOMPARE(racine.value(QStringLiteral("application")).toString(), QStringLiteral("Cashflood"));
    QCOMPARE(racine.value(QStringLiteral("devise")).toString(), QStringLiteral("FCFA"));
    QVERIFY(QDateTime::fromString(racine.value(QStringLiteral("exporteLe")).toString(),
                                  Qt::ISODate).isValid());

    const QJsonArray transactions = racine.value(QStringLiteral("transactions")).toArray();
    const QVector<LigneExport> attendues = jeuDeTest();
    QCOMPARE(transactions.size(), attendues.size());
    for (int i = 0; i < attendues.size(); ++i) {
        const QJsonObject t = transactions.at(i).toObject();
        const LigneExport &a = attendues.at(i);
        QCOMPARE(t.value(QStringLiteral("date")).toString(), a.date.toString(Qt::ISODate));
        QCOMPARE(t.value(QStringLiteral("libelle")).toString(), a.libelle);
        QCOMPARE(t.value(QStringLiteral("compte")).toString(), a.compte);
        QCOMPARE(t.value(QStringLiteral("categorie")).toString(), a.categorie);
        QCOMPARE(t.value(QStringLiteral("type")).toString(), a.texteType());
        QVERIFY(t.value(QStringLiteral("montant")).isDouble());
        QCOMPARE(static_cast<qint64>(t.value(QStringLiteral("montant")).toDouble()), a.montant);
    }
}

// ---------------------------------------------------------------- XML

void TestExport::exportXml()
{
    const QString fichier = chemin(QStringLiteral("export.xml"));
    XmlExporter().exporter(jeuDeTest(), fichier);

    QFile f(fichier);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QXmlStreamReader xml(&f);

    QVERIFY(xml.readNextStartElement());
    QCOMPARE(xml.name().toString(), QStringLiteral("transactions"));
    QCOMPARE(xml.attributes().value(QStringLiteral("application")).toString(),
             QStringLiteral("Cashflood"));
    QCOMPARE(xml.attributes().value(QStringLiteral("devise")).toString(), QStringLiteral("FCFA"));

    QVector<LigneExport> relues;
    while (xml.readNextStartElement()) {
        QCOMPARE(xml.name().toString(), QStringLiteral("transaction"));
        LigneExport l;
        const QString type = xml.attributes().value(QStringLiteral("type")).toString();
        QVERIFY(type == QStringLiteral("Revenu") || type == QStringLiteral("Depense"));
        l.type = type == QStringLiteral("Revenu") ? TypeTransaction::Revenu
                                                  : TypeTransaction::Depense;
        while (xml.readNextStartElement()) {
            const QString nom = xml.name().toString();
            const QString valeur = xml.readElementText();
            if (nom == QStringLiteral("date")) {
                l.date = QDate::fromString(valeur, Qt::ISODate);
            } else if (nom == QStringLiteral("libelle")) {
                l.libelle = valeur;
            } else if (nom == QStringLiteral("compte")) {
                l.compte = valeur;
            } else if (nom == QStringLiteral("categorie")) {
                l.categorie = valeur;
            } else if (nom == QStringLiteral("montant")) {
                l.montant = valeur.toLongLong();
            } else {
                QFAIL(qPrintable(QStringLiteral("element inattendu : ") + nom));
            }
        }
        relues.append(l);
    }
    QVERIFY2(!xml.hasError(), qPrintable(xml.errorString()));
    comparerLignes(relues, jeuDeTest());
}

// ---------------------------------------------------------------- Erreurs d'ecriture

void TestExport::exportCheminInvalide_data()
{
    QTest::addColumn<QString>("extension");
    QTest::newRow("csv") << "csv";
    QTest::newRow("json") << "json";
    QTest::newRow("xml") << "xml";
}

void TestExport::exportCheminInvalide()
{
    QFETCH(QString, extension);
    const std::unique_ptr<IExporter> exporteur = ExporterFactory::creer(extension);
    QVERIFY(exporteur != nullptr);

    const QString fichier = chemin(QStringLiteral("dossier/inexistant/sortie.") + extension);
    QVERIFY_EXCEPTION_THROWN(exporteur->exporter(jeuDeTest(), fichier), ExportException);
    // ExportException doit rester attrapable comme toute erreur de l'application.
    QVERIFY_EXCEPTION_THROWN(exporteur->exporter(jeuDeTest(), fichier), CashfloodException);
}

// ---------------------------------------------------------------- Import CSV

void TestExport::allerRetourCsv()
{
    const QString fichier = chemin(QStringLiteral("aller-retour.csv"));
    CsvExporter().exporter(jeuDeTest(), fichier);

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY2(importeur.lire(fichier), qPrintable(importeur.erreurs().join(QLatin1Char('\n'))));
    QVERIFY(importeur.erreurs().isEmpty());
    comparerLignes(importeur.lignes(), jeuDeTest());
}

void TestExport::allerRetourLibelleMultiligne()
{
    QVector<LigneExport> lignes = jeuDeTest();
    lignes.insert(1, ligne(QDate(2026, 1, 20), QStringLiteral("Facture SBEE\nrappel ; \"urgent\"\n"),
                           QStringLiteral("Banque"), QStringLiteral("Transport"),
                           TypeTransaction::Depense, 18000));

    const QString fichier = chemin(QStringLiteral("multiligne.csv"));
    CsvExporter().exporter(lignes, fichier);

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY2(importeur.lire(fichier), qPrintable(importeur.erreurs().join(QLatin1Char('\n'))));
    // trimmed() retire le saut de ligne final du libelle : seul l'interieur est conserve.
    lignes[1].libelle = lignes.at(1).libelle.trimmed();
    comparerLignes(importeur.lignes(), lignes);
}

void TestExport::importNumeroLigneApresMultiligne()
{
    // L'enregistrement 2 occupe les lignes 2 a 4 : l'erreur suivante est en ligne 5.
    const QString fichier = chemin(QStringLiteral("numero-ligne.csv"));
    ecrireUtf8(fichier, QStringLiteral("date;libelle;compte;categorie;type;montant\r\n"
                                       "2026-01-01;\"a\r\nb\r\nc\";MoMo;Transport;Depense;100\r\n"
                                       "2026-01-02;KO;Inconnu;Transport;Depense;100\r\n"));

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY(!importeur.lire(fichier));
    QCOMPARE(importeur.erreurs().size(), 1);
    QVERIFY2(importeur.erreurs().first().startsWith(QStringLiteral("Ligne 5 : ")),
             qPrintable(importeur.erreurs().first()));
}

void TestExport::importGuillemetNonFerme()
{
    // Un guillemet jamais referme avale la suite du fichier : l'import est refuse.
    const QString fichier = chemin(QStringLiteral("guillemet.csv"));
    ecrireUtf8(fichier, QStringLiteral("date;libelle;compte;categorie;type;montant\n"
                                       "2026-01-01;\"Pain;MoMo;Alimentation;Depense;100\n"
                                       "2026-01-02;Bus;MoMo;Transport;Depense;300\n"));

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY(!importeur.lire(fichier));
    QVERIFY(importeur.lignes().isEmpty());
    QCOMPARE(importeur.erreurs().size(), 1);
    QVERIFY2(importeur.erreurs().first().startsWith(QStringLiteral("Ligne 2 : ")),
             qPrintable(importeur.erreurs().first()));
}

void TestExport::importSansEntete()
{
    const QString fichier = chemin(QStringLiteral("sans-entete.csv"));
    ecrireUtf8(fichier, QStringLiteral("2026-03-01;Loyer;Banque;Transport;Depense;80000\n"));

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY2(importeur.lire(fichier), qPrintable(importeur.erreurs().join(QLatin1Char('\n'))));
    QCOMPARE(importeur.lignes().size(), 1);
    QCOMPARE(importeur.lignes().first().libelle, QStringLiteral("Loyer"));
    QCOMPARE(importeur.lignes().first().montant, qint64(80000));
}

void TestExport::importFormatsTolerants()
{
    // Date JJ/MM/AAAA, « Dépense » accentue, casse libre, espaces de milliers
    // (normal et insecable), espaces autour des champs, en-tete en majuscules.
    const QString fichier = chemin(QStringLiteral("tolerant.csv"));
    ecrireUtf8(fichier, QStringLiteral("DATE;LIBELLE;COMPTE;CATEGORIE;TYPE;MONTANT\n"
                                       "15/04/2026; Pain ;momo;ALIMENTATION;Dépense;1 250\n"
                                       "2026-04-30;Prime;BANQUE;salaire;REVENU;25 000\n"));

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY2(importeur.lire(fichier), qPrintable(importeur.erreurs().join(QLatin1Char('\n'))));
    QCOMPARE(importeur.lignes().size(), 2);

    const LigneExport &pain = importeur.lignes().at(0);
    QCOMPARE(pain.date, QDate(2026, 4, 15));
    QCOMPARE(pain.libelle, QStringLiteral("Pain"));
    QCOMPARE(pain.type, TypeTransaction::Depense);
    QCOMPARE(pain.montant, qint64(1250));
    QCOMPARE(importeur.idCompte(pain.compte), 2);
    QCOMPARE(importeur.idCategorie(pain.categorie), 11);

    const LigneExport &prime = importeur.lignes().at(1);
    QCOMPARE(prime.type, TypeTransaction::Revenu);
    QCOMPARE(prime.montant, qint64(25000));
}

void TestExport::importLignesVidesIgnorees()
{
    const QString fichier = chemin(QStringLiteral("lignes-vides.csv"));
    ecrireUtf8(fichier, QStringLiteral("\n   \ndate;libelle;compte;categorie;type;montant\n\n"
                                       "2026-05-01;Bus;MoMo;Transport;Depense;300\n\n"));

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY2(importeur.lire(fichier), qPrintable(importeur.erreurs().join(QLatin1Char('\n'))));
    QCOMPARE(importeur.lignes().size(), 1);
}

void TestExport::importLigneInvalide_data()
{
    QTest::addColumn<QString>("ligne");
    QTest::addColumn<QString>("motif");

    QTest::newRow("trop peu de colonnes") << "2026-01-01;Pain;MoMo;Alimentation;Depense" << "colonnes";
    QTest::newRow("trop de colonnes") << "2026-01-01;Pain;MoMo;Alimentation;Depense;100;x" << "colonnes";
    QTest::newRow("date invalide") << "2026-13-45;Pain;MoMo;Alimentation;Depense;100" << "date invalide";
    QTest::newRow("date texte") << "hier;Pain;MoMo;Alimentation;Depense;100" << "date invalide";
    QTest::newRow("type inconnu") << "2026-01-01;Pain;MoMo;Alimentation;Virement;100" << "type";
    QTest::newRow("montant nul") << "2026-01-01;Pain;MoMo;Alimentation;Depense;0" << "montant invalide";
    QTest::newRow("montant negatif") << "2026-01-01;Pain;MoMo;Alimentation;Depense;-5" << "montant invalide";
    QTest::newRow("montant decimal") << "2026-01-01;Pain;MoMo;Alimentation;Depense;12.5" << "montant invalide";
    QTest::newRow("montant texte") << "2026-01-01;Pain;MoMo;Alimentation;Depense;cent" << "montant invalide";
    QTest::newRow("compte inconnu") << "2026-01-01;Pain;Coffre;Alimentation;Depense;100" << "compte";
    QTest::newRow("categorie inconnue") << "2026-01-01;Pain;MoMo;Loisirs;Depense;100" << QStringLiteral("catégorie");
}

void TestExport::importLigneInvalide()
{
    QFETCH(QString, ligne);
    QFETCH(QString, motif);

    const QString fichier = chemin(QStringLiteral("invalide.csv"));
    ecrireUtf8(fichier, CsvExporter::colonnes().join(QLatin1Char(';')) + QLatin1Char('\n')
                            + ligne + QLatin1Char('\n'));

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY(!importeur.lire(fichier));
    QVERIFY(importeur.lignes().isEmpty());
    QCOMPARE(importeur.erreurs().size(), 1);
    const QString erreur = importeur.erreurs().first();
    QVERIFY2(erreur.startsWith(QStringLiteral("Ligne 2 : ")), qPrintable(erreur));
    QVERIFY2(erreur.contains(motif), qPrintable(erreur));
}

void TestExport::importToutOuRien()
{
    // Une seule ligne fautive suffit a refuser l'import ; toutes les erreurs sont listees.
    const QString fichier = chemin(QStringLiteral("mixte.csv"));
    ecrireUtf8(fichier, QStringLiteral("date;libelle;compte;categorie;type;montant\n"
                                       "2026-01-01;OK 1;MoMo;Transport;Depense;100\n"
                                       "2026-01-02;KO;Inconnu;Transport;Depense;100\n"
                                       "2026-01-03;OK 2;Banque;Salaire;Revenu;5000\n"
                                       "pas-une-date;KO;MoMo;Transport;Depense;100\n"));

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY(!importeur.lire(fichier));
    QCOMPARE(importeur.erreurs().size(), 2);
    QVERIFY(importeur.erreurs().at(0).startsWith(QStringLiteral("Ligne 3 : ")));
    QVERIFY(importeur.erreurs().at(1).startsWith(QStringLiteral("Ligne 5 : ")));
}

void TestExport::importFichierVide()
{
    const QString fichier = chemin(QStringLiteral("entete-seule.csv"));
    ecrireUtf8(fichier, CsvExporter::colonnes().join(QLatin1Char(';')) + QLatin1Char('\n'));

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY(!importeur.lire(fichier));
    QCOMPARE(importeur.erreurs().size(), 1);
    QVERIFY(importeur.erreurs().first().contains(QStringLiteral("aucune transaction")));
}

void TestExport::importFichierAbsent()
{
    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY_EXCEPTION_THROWN(importeur.lire(chemin(QStringLiteral("absent.csv"))),
                             ExportException);
}

void TestExport::importRelectureReinitialise()
{
    const QString mauvais = chemin(QStringLiteral("mauvais.csv"));
    ecrireUtf8(mauvais, QStringLiteral("2026-01-01;Pain;Coffre;Alimentation;Depense;100\n"));
    const QString bon = chemin(QStringLiteral("bon.csv"));
    CsvExporter().exporter(jeuDeTest(), bon);

    ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QVERIFY(!importeur.lire(mauvais));
    QVERIFY(importeur.lire(bon));
    QVERIFY(importeur.erreurs().isEmpty());
    QCOMPARE(importeur.lignes().size(), jeuDeTest().size());
}

void TestExport::idsInsensiblesALaCasse()
{
    const ImporteurCsv importeur(comptesConnus(), categoriesConnues());
    QCOMPARE(importeur.idCompte(QStringLiteral("BaNqUe")), 1);
    QCOMPARE(importeur.idCompte(QStringLiteral("Inconnu")), -1);
    QCOMPARE(importeur.idCategorie(QStringLiteral("TRANSPORT")), 12);
    QCOMPARE(importeur.idCategorie(QString()), -1);
}

QTEST_APPLESS_MAIN(TestExport)

#include "tst_export.moc"
