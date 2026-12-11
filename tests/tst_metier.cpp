// Batterie de tests "de A a Z" de la logique metier de Ca$hfl00d.
//
// Chaque test repart d'une base SQLite neuve (fichier temporaire, jamais la
// base de l'utilisateur) : init() appelle DatabaseManager::reinitialiserDonnees(),
// qui remet les 12 categories par defaut avec les identifiants 1 a 12.

#include "core/exceptions.h"
#include "data/budgetrepository.h"
#include "data/categorierepository.h"
#include "data/compterepository.h"
#include "data/databasemanager.h"
#include "data/objectifrepository.h"
#include "data/recurrencerepository.h"
#include "data/tauxchangerepository.h"
#include "data/transactionrepository.h"
#include "data/virementrepository.h"
#include "models/budget.h"
#include "models/categorie.h"
#include "models/compte.h"
#include "models/depense.h"
#include "models/revenu.h"
#include "models/filtretransaction.h"
#include "models/objectifepargne.h"
#include "models/recurrence.h"
#include "models/transactionfactory.h"
#include "models/virement.h"
#include "services/budgetservice.h"
#include "services/cataloguedevises.h"
#include "services/categorieservice.h"
#include "services/codepinservice.h"
#include "services/compteservice.h"
#include "services/convertisseurdevises.h"
#include "services/objectifservice.h"
#include "services/recurrenceservice.h"
#include "services/sauvegardeservice.h"
#include "services/transactionservice.h"
#include "services/virementservice.h"
#include "export/constructeurrapport.h"
#include "export/rapportmensuel.h"
#include "export/rapportpdf.h"
#include "bourse/analysetitre.h"
#include "bourse/bourseservice.h"
#include "bourse/conseillerinvestissement.h"
#include "bourse/coursrepository.h"
#include "bourse/importeurcours.h"
#include "bourse/instrument.h"
#include "bourse/instrumentrepository.h"
#include "bourse/simulateurmontecarlo.h"

#include <QCoreApplication>
#include <QFile>
#include <QSettings>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <memory>

namespace {
// Identifiants des categories creees par DatabaseManager::insererDonneesInitiales().
constexpr int SALAIRE = 1;        // revenu
constexpr int ALIMENTATION = 2;   // depense
constexpr int TRANSPORT = 3;      // depense
constexpr int LOGEMENT = 4;       // depense
constexpr int PRIME = 8;          // revenu

int compterLignes(const QString &table)
{
    QSqlQuery requete;
    if (!requete.exec(QStringLiteral("SELECT COUNT(*) FROM ") + table) || !requete.next()) {
        return -1;
    }
    return requete.value(0).toInt();
}
} // namespace

Q_DECLARE_METATYPE(Periode)

class TestMetier : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dossier;
    QString m_cheminBase;

    std::unique_ptr<CompteRepository> m_depotComptes;
    std::unique_ptr<TransactionRepository> m_depotTransactions;
    std::unique_ptr<CategorieRepository> m_depotCategories;
    std::unique_ptr<BudgetRepository> m_depotBudgets;
    std::unique_ptr<VirementRepository> m_depotVirements;
    std::unique_ptr<RecurrenceRepository> m_depotRecurrences;
    std::unique_ptr<ObjectifRepository> m_depotObjectifs;
    std::unique_ptr<TauxChangeRepository> m_depotTaux;
    std::unique_ptr<InstrumentRepository> m_depotInstruments;
    std::unique_ptr<CoursRepository> m_depotCours;

    std::unique_ptr<CompteService> m_comptes;
    std::unique_ptr<TransactionService> m_transactions;
    std::unique_ptr<CategorieService> m_categories;
    std::unique_ptr<BudgetService> m_budgets;
    std::unique_ptr<VirementService> m_virements;
    std::unique_ptr<RecurrenceService> m_recurrences;
    std::unique_ptr<ObjectifService> m_objectifs;
    std::unique_ptr<ConvertisseurDevises> m_convertisseur;
    std::unique_ptr<BourseService> m_bourse;

    int nouveauCompte(const QString &nom, qint64 solde = 0)
    {
        QString erreur;
        if (!m_comptes->ajouter(nom, TypeCompte::Banque, solde, &erreur)) {
            qWarning() << "compte refuse :" << erreur;
            return -1;
        }
        for (const ComptePtr &compte : m_comptes->comptes()) {
            if (compte->nom() == nom) {
                return compte->id();
            }
        }
        return -1;
    }

    int nouvelleTransaction(TypeTransaction type, int compte, int categorie, qint64 montant,
                            const QDate &date, const QString &libelle = QStringLiteral("test"))
    {
        const TransactionPtr t =
            TransactionFactory::creer(type, 0, compte, categorie, montant, date, libelle);
        QString erreur;
        if (!m_transactions->ajouter(t, &erreur)) {
            qWarning() << "transaction refusee :" << erreur;
            return -1;
        }
        return t->id();
    }

private slots:
    void initTestCase();
    void init();
    void cleanupTestCase();

    // --- A. Modeles -------------------------------------------------------
    void compteValidation();
    void transactionValidation();
    void transactionImpactEtFabrique();
    void virementValidationEtImpact();
    void categorieNature();
    void budgetValidationEtEtat();
    void budgetPeriodesSimples();
    void budgetPeriodeContientReference_data();
    void budgetPeriodeContientReference();
    void filtreTransaction();
    void recurrenceEcheances();
    void objectifEtProgression();

    // --- B. Base de donnees -----------------------------------------------
    void baseInitiale();
    void baseDejaOuverte();
    void transactionsSqlImbriquees();
    void reinitialisationComplete();

    // --- C. Comptes et transactions ----------------------------------------
    void comptesCrudEtOrdre();
    void compteSuppressionEnCascade();
    void transactionsCrudEtSoldes();
    void transactionsRefusees();
    void transactionNatureCategorieCoherente();
    void importGroupeToutOuRien();
    void virements();

    // --- D. Categories, recherche, budgets ----------------------------------
    void categoriesCrud();
    void categorieSuppressionAvecRemplacement();
    void categorieChangementNatureUtilisee();
    void recherche();
    void budgetsSuiviEtPersistance();
    void budgetCategorieSupprimee();

    // --- E. Recurrences, objectifs, devises, PIN -----------------------------
    void recurrencesGeneration();
    void recurrenceReactivationSauteLePasse();
    void objectifsProgression();
    void devisesConversion();
    void codePin();

    // --- F. Sauvegarde, rapport, bourse --------------------------------------
    void sauvegardeEtRestauration();
    void rapportMensuelEtPdf();
    void bourseImportCours();
    void bourseSimulationEtAnalyse();
    void bourseConseiller();
    void bourseServicePersistance();

    // --- G. Robustesse de l'ouverture -----------------------------------------
    void baseCorrompueCheminImpose();
};

// ===========================================================================
// Preparation
// ===========================================================================

void TestMetier::initTestCase()
{
    // QSettings (code PIN) isole de la vraie application.
    QCoreApplication::setOrganizationName(QStringLiteral("CashfloodTestsMetier"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_metier"));
    QSettings().clear();

    QVERIFY(m_dossier.isValid());
    m_cheminBase = m_dossier.filePath(QStringLiteral("cashflood_test.db"));
    DatabaseManager::instance().ouvrir(m_cheminBase);
    QVERIFY(DatabaseManager::instance().estOuverte());

    m_depotComptes.reset(new CompteRepository);
    m_depotTransactions.reset(new TransactionRepository);
    m_depotCategories.reset(new CategorieRepository);
    m_depotBudgets.reset(new BudgetRepository);
    m_depotVirements.reset(new VirementRepository);
    m_depotRecurrences.reset(new RecurrenceRepository);
    m_depotObjectifs.reset(new ObjectifRepository);
    m_depotTaux.reset(new TauxChangeRepository);
    m_depotInstruments.reset(new InstrumentRepository);
    m_depotCours.reset(new CoursRepository);

    m_comptes.reset(new CompteService(m_depotComptes.get()));
    m_transactions.reset(new TransactionService(m_depotTransactions.get(), m_depotComptes.get()));
    m_transactions->definirVirements(m_depotVirements.get());
    m_transactions->definirCategories(m_depotCategories.get());
    m_categories.reset(new CategorieService(m_depotCategories.get(), m_depotTransactions.get()));
    m_budgets.reset(new BudgetService(m_depotBudgets.get(), m_depotTransactions.get()));
    m_virements.reset(new VirementService(m_depotVirements.get()));
    m_recurrences.reset(new RecurrenceService(m_depotRecurrences.get(), m_transactions.get()));
    m_objectifs.reset(new ObjectifService(m_depotObjectifs.get(), m_transactions.get()));
    m_convertisseur.reset(new ConvertisseurDevises(m_depotTaux.get()));
    m_bourse.reset(new BourseService(m_depotInstruments.get(), m_depotCours.get()));

    // Cree les tables "a la demande" pour que reinitialiserDonnees() les vide aussi.
    m_depotVirements->trouverTous();
    m_depotRecurrences->trouverTous();
    m_depotObjectifs->trouverTous();
    InstrumentRepository::assurerTables();
}

void TestMetier::init()
{
    if (!DatabaseManager::instance().estOuverte()) {
        DatabaseManager::instance().ouvrir(m_cheminBase);
    }
    DatabaseManager::instance().reinitialiserDonnees();
}

void TestMetier::cleanupTestCase()
{
    CodePinService().desactiver();
    QSettings().clear();
    DatabaseManager::instance().fermer();
}

// ===========================================================================
// A. Modeles
// ===========================================================================

void TestMetier::compteValidation()
{
    Compte compte;
    compte.setNom(QStringLiteral("   Wave   "));
    QCOMPARE(compte.nom(), QStringLiteral("Wave"));
    QVERIFY(compte.estValide());
    QVERIFY(!compte.estPersistee());

    compte.setNom(QStringLiteral("    "));
    QString erreur;
    QVERIFY(!compte.estValide(&erreur));
    QVERIFY(!erreur.isEmpty());

    QCOMPARE(Compte::libelleType(TypeCompte::MobileMoney), QStringLiteral("Mobile money"));
    QCOMPARE(Compte::libelleType(TypeCompte::Epargne), QStringLiteral("Épargne"));
}

void TestMetier::transactionValidation()
{
    const QDate jour(2026, 12, 1);
    Depense negative(0, 1, ALIMENTATION, -500, jour, QStringLiteral("x"));
    QCOMPARE(negative.montant(), qint64(0));   // un montant negatif est ramene a 0
    QVERIFY(!negative.estValide());

    Depense valide(0, 1, ALIMENTATION, 500, jour, QStringLiteral("  Marché  "));
    QVERIFY(valide.estValide());
    QCOMPARE(valide.libelle(), QStringLiteral("Marché"));

    QString erreur;
    Depense sansCompte(0, 0, ALIMENTATION, 500, jour, QString());
    QVERIFY(!sansCompte.estValide(&erreur));
    QVERIFY(!erreur.isEmpty());
    Depense sansDate(0, 1, ALIMENTATION, 500, QDate(), QString());
    QVERIFY(!sansDate.estValide());
    Depense sansCategorie(0, 1, 0, 500, jour, QString());
    QVERIFY(!sansCategorie.estValide());
}

void TestMetier::transactionImpactEtFabrique()
{
    const QDate jour(2026, 12, 1);
    const TransactionPtr revenu =
        TransactionFactory::creer(TypeTransaction::Revenu, 0, 1, SALAIRE, 1000, jour, QString());
    const TransactionPtr depense =
        TransactionFactory::creer(TypeTransaction::Depense, 0, 1, ALIMENTATION, 400, jour, QString());
    QVERIFY(revenu && depense);
    QCOMPARE(revenu->type(), TypeTransaction::Revenu);
    QCOMPARE(depense->type(), TypeTransaction::Depense);
    QCOMPARE(revenu->impactSur(1), qint64(1000));
    QCOMPARE(revenu->impactSur(2), qint64(0));
    QCOMPARE(depense->impactSur(1), qint64(-400));
    QCOMPARE(TransactionFactory::typeDepuisInt(1), TypeTransaction::Depense);
    QCOMPARE(TransactionFactory::typeDepuisInt(0), TypeTransaction::Revenu);
    QCOMPARE(TransactionFactory::typeVersInt(TypeTransaction::Depense), 1);
}

void TestMetier::virementValidationEtImpact()
{
    const QDate jour(2026, 12, 1);
    Virement ok(0, 1, 2, 3000, jour, QStringLiteral("Épargne"));
    QVERIFY(ok.estValide());
    QCOMPARE(ok.impactSur(1), qint64(-3000));
    QCOMPARE(ok.impactSur(2), qint64(3000));
    QCOMPARE(ok.impactSur(3), qint64(0));

    QVERIFY(!Virement(0, 1, 1, 3000, jour).estValide());
    QVERIFY(!Virement(0, 1, 2, 0, jour).estValide());
    QVERIFY(!Virement(0, 0, 2, 10, jour).estValide());
    QVERIFY(!Virement(0, 1, 2, 10, QDate()).estValide());
}

void TestMetier::categorieNature()
{
    const QDate jour(2026, 12, 1);
    const Categorie revenus(0, QStringLiteral("Salaire"), NatureCategorie::Revenu);
    const Categorie depenses(0, QStringLiteral("Courses"), NatureCategorie::Depense);
    const Revenu r(0, 1, 1, 10, jour, QString());
    const Depense d(0, 1, 1, 10, jour, QString());
    QVERIFY(revenus.accepte(r));
    QVERIFY(!revenus.accepte(d));
    QVERIFY(depenses.accepte(d));
    QVERIFY(!depenses.accepte(r));

    bool ok = false;
    QCOMPARE(Categorie::texteVersNature(QStringLiteral(" Dépense "), &ok), NatureCategorie::Depense);
    QVERIFY(ok);
    Categorie::texteVersNature(QStringLiteral("n'importe quoi"), &ok);
    QVERIFY(!ok);
    QVERIFY(!Categorie(0, QString(61, QLatin1Char('x'))).estValide());
}

void TestMetier::budgetValidationEtEtat()
{
    Budget budget(0, QStringLiteral("Courses"), 1000, Periode::Mensuelle, QDate(2026, 1, 1));
    QVERIFY(!budget.estValide());   // aucune categorie
    budget.ajouterCategorie(ALIMENTATION);
    budget.ajouterCategorie(-3);    // ignore
    QVERIFY(budget.estValide());
    QCOMPARE(budget.categorieIds().size(), 1);

    budget.setPlafond(0);
    QVERIFY(!budget.estValide());
    budget.setPlafond(1000);
    budget.setNom(QString(61, QLatin1Char('x')));
    QVERIFY(!budget.estValide());
    budget.setNom(QStringLiteral("Courses"));

    QCOMPARE(budget.etat(799), EtatBudget::Ok);
    QCOMPARE(budget.etat(800), EtatBudget::Alerte);
    QCOMPARE(budget.etat(999), EtatBudget::Alerte);
    QCOMPARE(budget.etat(1000), EtatBudget::Depasse);
    QCOMPARE(budget.taux(-50), 0.0);
    QCOMPARE(budget.taux(500), 0.5);
}

void TestMetier::budgetPeriodesSimples()
{
    const Budget mensuel(0, QStringLiteral("M"), 1, Periode::Mensuelle, QDate(2026, 1, 1));
    QCOMPARE(mensuel.periodeCourante(QDate(2026, 3, 15)),
             qMakePair(QDate(2026, 3, 1), QDate(2026, 3, 31)));

    // Semaines a partir du lundi 7 decembre 2026.
    const Budget hebdo(0, QStringLiteral("H"), 1, Periode::Hebdomadaire, QDate(2026, 12, 7));
    QCOMPARE(hebdo.periodeCourante(QDate(2026, 12, 16)),
             qMakePair(QDate(2026, 12, 14), QDate(2026, 12, 20)));
    QCOMPARE(hebdo.periodeCourante(QDate(2026, 12, 1)),   // avant la date de debut
             qMakePair(QDate(2026, 11, 30), QDate(2026, 12, 6)));

    const Budget annuel(0, QStringLiteral("A"), 1, Periode::Annuelle, QDate(2026, 4, 1));
    QCOMPARE(annuel.periodeCourante(QDate(2027, 3, 31)),
             qMakePair(QDate(2026, 4, 1), QDate(2027, 3, 31)));
}

void TestMetier::budgetPeriodeContientReference_data()
{
    QTest::addColumn<QDate>("debut");
    QTest::addColumn<Periode>("periode");
    QTest::newRow("mensuel le 1er") << QDate(2026, 1, 1) << Periode::Mensuelle;
    QTest::newRow("mensuel le 15") << QDate(2026, 1, 15) << Periode::Mensuelle;
    QTest::newRow("mensuel le 28") << QDate(2026, 1, 28) << Periode::Mensuelle;
    QTest::newRow("mensuel le 30") << QDate(2026, 1, 30) << Periode::Mensuelle;
    QTest::newRow("mensuel le 31") << QDate(2026, 1, 31) << Periode::Mensuelle;
    QTest::newRow("hebdomadaire") << QDate(2026, 1, 31) << Periode::Hebdomadaire;
    QTest::newRow("annuel 29 fevrier") << QDate(2024, 2, 29) << Periode::Annuelle;
    QTest::newRow("annuel 1er avril") << QDate(2026, 4, 1) << Periode::Annuelle;
}

void TestMetier::budgetPeriodeContientReference()
{
    // Invariant : la periode "courante" d'une date doit contenir cette date,
    // sinon une depense faite ce jour-la n'est comptee dans aucun budget.
    QFETCH(QDate, debut);
    QFETCH(Periode, periode);
    const Budget budget(0, QStringLiteral("B"), 1, periode, debut);
    QStringList horsPeriode;
    for (QDate ref = debut; ref <= debut.addYears(3); ref = ref.addDays(1)) {
        const QPair<QDate, QDate> p = budget.periodeCourante(ref);
        if (ref < p.first || ref > p.second) {
            horsPeriode << QStringLiteral("%1 -> [%2 ; %3]")
                               .arg(ref.toString(Qt::ISODate), p.first.toString(Qt::ISODate),
                                    p.second.toString(Qt::ISODate));
        }
    }
    QVERIFY2(horsPeriode.isEmpty(),
             qPrintable(QStringLiteral("%1 date(s) hors de leur propre periode, ex. %2")
                            .arg(horsPeriode.size())
                            .arg(horsPeriode.mid(0, 3).join(QStringLiteral(", ")))));
}

void TestMetier::filtreTransaction()
{
    FiltreTransaction filtre;
    QVERIFY(filtre.estVide());
    QVERIFY(filtre.estCoherent());

    const Depense t(5, 1, ALIMENTATION, 2500, QDate(2026, 12, 5), QStringLiteral("Marché Dantokpa"));
    QVERIFY(filtre.correspond(t));

    filtre.setTexte(QStringLiteral("  dantokpa "));
    QVERIFY(filtre.correspond(t));
    filtre.setTexte(QStringLiteral("supermarché"));
    QVERIFY(!filtre.correspond(t));
    filtre.setTexte(QString());
    QVERIFY(filtre.estVide());

    filtre.setMontantMin(2500);
    filtre.setMontantMax(2500);
    QVERIFY(filtre.correspond(t));
    filtre.setMontantMin(2501);
    QVERIFY(!filtre.estCoherent());
    filtre.setMontantMin(0);   // 0 = pas de borne
    QVERIFY(!filtre.montantMin().has_value());

    filtre.setDateDebut(QDate(2026, 12, 6));
    QVERIFY(!filtre.correspond(t));
    filtre.setDateDebut(QDate(2026, 12, 1));
    filtre.setDateFin(QDate(2026, 11, 1));
    QString erreur;
    QVERIFY(!filtre.estCoherent(&erreur));
    QVERIFY(!erreur.isEmpty());

    filtre.effacer();
    filtre.setType(TypeTransaction::Revenu);
    QVERIFY(!filtre.correspond(t));
    filtre.effacer();
    filtre.setCompteId(2);
    QVERIFY(!filtre.correspond(t));
    filtre.setCompteId(1);
    filtre.setCategorieId(ALIMENTATION);
    QVERIFY(filtre.correspond(t));
}

void TestMetier::recurrenceEcheances()
{
    Recurrence loyer(0, 1, LOGEMENT, TypeTransaction::Depense, 50000, QStringLiteral("Loyer"),
                     Frequence::Mensuelle, QDate(2026, 1, 31));
    QVERIFY(loyer.estValide());
    QCOMPARE(loyer.echeance(1), QDate(2026, 2, 28));   // pas de derive : calcule depuis le debut
    QCOMPARE(loyer.echeance(2), QDate(2026, 3, 31));
    QCOMPARE(loyer.echeancesDues(QDate(2026, 4, 30)).size(), 4);
    loyer.marquerGenerees(4);
    QCOMPARE(loyer.prochaineEcheance(), QDate(2026, 5, 31));
    QCOMPARE(loyer.montantMensuel(), qint64(50000));

    Recurrence bornee(0, 1, LOGEMENT, TypeTransaction::Depense, 10, QStringLiteral("x"),
                      Frequence::Hebdomadaire, QDate(2026, 1, 1), QDate(2026, 1, 20));
    QCOMPARE(bornee.echeancesDues(QDate(2027, 1, 1)).size(), 3);   // 1, 8, 15 janvier
    bornee.marquerGenerees(3);
    QVERIFY(bornee.estTerminee());

    Recurrence quotidienne(0, 1, ALIMENTATION, TypeTransaction::Depense, 1200, QStringLiteral("Pain"),
                           Frequence::Quotidienne, QDate(2020, 1, 1));
    QCOMPARE(quotidienne.echeancesDues(QDate(2026, 12, 1)).size(),
             Recurrence::MAX_ECHEANCES_PAR_GENERATION);   // plafond de securite
    QCOMPARE(quotidienne.montantMensuel(), qint64(36500));

    QCOMPARE(Recurrence(0, 1, 1, TypeTransaction::Revenu, 1200, QStringLiteral("x"),
                        Frequence::Hebdomadaire, QDate(2026, 1, 1)).montantMensuel(), qint64(5200));
    QCOMPARE(Recurrence(0, 1, 1, TypeTransaction::Revenu, 1200, QStringLiteral("x"),
                        Frequence::Annuelle, QDate(2026, 1, 1)).montantMensuel(), qint64(100));

    QVERIFY(!Recurrence(0, 1, 1, TypeTransaction::Revenu, 10, QString(), Frequence::Mensuelle,
                        QDate(2026, 1, 1)).estValide());
    QVERIFY(!Recurrence(0, 1, 1, TypeTransaction::Revenu, 10, QStringLiteral("x"),
                        Frequence::Mensuelle, QDate(2026, 2, 1), QDate(2026, 1, 1)).estValide());
    QCOMPARE(Recurrence::frequenceDepuisInt(3), Frequence::Annuelle);
    QCOMPARE(Recurrence::frequenceDepuisInt(42), Frequence::Mensuelle);
}

void TestMetier::objectifEtProgression()
{
    QVERIFY(ObjectifEpargne(0, QStringLiteral("Moto"), 500000, 1).estValide());
    QVERIFY(!ObjectifEpargne(0, QString(), 500000, 1).estValide());
    QVERIFY(!ObjectifEpargne(0, QStringLiteral("Moto"), 0, 1).estValide());
    QVERIFY(!ObjectifEpargne(0, QStringLiteral("Moto"), 10, 0).estValide());

    const ObjectifService::Progression p(250, 1000, 3);
    QCOMPARE(p.reste(), qint64(750));
    QCOMPARE(p.effortMensuel(), qint64(250));
    QCOMPARE(p.taux(), 0.25);
    QCOMPARE(ObjectifService::Progression(0, 1000, 3).effortMensuel(), qint64(334));   // arrondi au-dessus
    QCOMPARE(ObjectifService::Progression(-50, 1000, 3).reuni(), qint64(0));
    QVERIFY(ObjectifService::Progression(1500, 1000, 3).estAtteint());
    QCOMPARE(ObjectifService::Progression(1500, 1000, 3).taux(), 1.0);
    QCOMPARE(ObjectifService::Progression(0, 1000, -1).effortMensuel(), qint64(0));
}

// ===========================================================================
// B. Base de donnees
// ===========================================================================

void TestMetier::baseInitiale()
{
    const auto categories = m_categories->categories();
    QCOMPARE(categories.size(), 12);
    int revenus = 0;
    for (const auto &c : categories) {
        if (c->nature() == NatureCategorie::Revenu) {
            ++revenus;
        }
    }
    QCOMPARE(revenus, 4);
    QCOMPARE(m_categories->categorie(SALAIRE)->nom(), QStringLiteral("Salaire"));
    QCOMPARE(m_categories->categorie(ALIMENTATION)->nature(), NatureCategorie::Depense);
    QVERIFY(m_comptes->comptes().isEmpty());
    QCOMPARE(compterLignes(QStringLiteral("devises")), 2);

    QSqlQuery cles;
    QVERIFY(cles.exec(QStringLiteral("PRAGMA foreign_keys")) && cles.next());
    QCOMPARE(cles.value(0).toInt(), 1);   // cles etrangeres actives
}

void TestMetier::baseDejaOuverte()
{
    QVERIFY_EXCEPTION_THROWN(DatabaseManager::instance().ouvrir(m_cheminBase), BaseDeDonneesException);
    QVERIFY(DatabaseManager::instance().estOuverte());
}

void TestMetier::transactionsSqlImbriquees()
{
    DatabaseManager &base = DatabaseManager::instance();
    QVERIFY_EXCEPTION_THROWN(base.validerTransaction(), BaseDeDonneesException);

    const int compte = nouveauCompte(QStringLiteral("Banque"));
    base.commencerTransaction();
    base.commencerTransaction();
    QVERIFY(nouvelleTransaction(TypeTransaction::Revenu, compte, SALAIRE, 100, QDate(2026, 1, 1)) > 0);
    base.annulerTransaction();   // niveau interne : demande d'annulation
    QVERIFY_EXCEPTION_THROWN(base.validerTransaction(), BaseDeDonneesException);
    QCOMPARE(m_transactions->transactions().size(), 0);

    base.commencerTransaction();
    QVERIFY(nouvelleTransaction(TypeTransaction::Revenu, compte, SALAIRE, 100, QDate(2026, 1, 1)) > 0);
    base.validerTransaction();
    QCOMPARE(m_transactions->transactions().size(), 1);
}

void TestMetier::reinitialisationComplete()
{
    const int a = nouveauCompte(QStringLiteral("A"), 1000);
    const int b = nouveauCompte(QStringLiteral("B"));
    nouvelleTransaction(TypeTransaction::Depense, a, ALIMENTATION, 100, QDate(2026, 1, 1));
    Virement v(0, a, b, 50, QDate(2026, 1, 2));
    m_virements->ajouter(v);
    Categorie perso(0, QStringLiteral("Perso"));
    m_categories->ajouter(perso);
    auto budget = std::make_shared<Budget>(0, QStringLiteral("B"), 10, Periode::Mensuelle, QDate(2026, 1, 1));
    budget->ajouterCategorie(ALIMENTATION);
    m_budgets->ajouter(*budget);

    DatabaseManager::instance().reinitialiserDonnees();
    QVERIFY(m_comptes->comptes().isEmpty());
    QVERIFY(m_transactions->transactions().isEmpty());
    QVERIFY(m_virements->virements().isEmpty());
    QVERIFY(m_budgets->budgets().isEmpty());
    QCOMPARE(m_categories->categories().size(), 12);
    QCOMPARE(nouveauCompte(QStringLiteral("Neuf")), 1);   // identifiants remis a zero
}

// ===========================================================================
// C. Comptes et transactions
// ===========================================================================

void TestMetier::comptesCrudEtOrdre()
{
    const int wave = nouveauCompte(QStringLiteral("Wave"), 5000);
    const int moov = nouveauCompte(QStringLiteral("Moov"));
    const int banque = nouveauCompte(QStringLiteral("Banque"));
    QVERIFY(wave > 0 && moov > 0 && banque > 0);

    auto liste = m_comptes->comptes();
    QCOMPARE(liste.size(), 3);
    QCOMPARE(liste.at(0)->nom(), QStringLiteral("Wave"));
    QCOMPARE(liste.at(2)->position(), 2);

    QString erreur;
    QVERIFY(!m_comptes->ajouter(QStringLiteral("Wave"), TypeCompte::MobileMoney, 0, &erreur));
    QVERIFY2(erreur.contains(QStringLiteral("même nom")), qPrintable(erreur));
    QVERIFY(!m_comptes->ajouter(QStringLiteral("  "), TypeCompte::MobileMoney, 0, &erreur));

    QVERIFY(m_comptes->monter(banque));
    QVERIFY(!m_comptes->monter(m_comptes->comptes().first()->id()));   // deja en tete
    QVERIFY(!m_comptes->descendre(m_comptes->comptes().last()->id()));
    liste = m_comptes->comptes();
    QCOMPARE(liste.at(1)->nom(), QStringLiteral("Banque"));
    QCOMPARE(liste.at(2)->nom(), QStringLiteral("Moov"));

    ComptePtr c = m_comptes->compte(moov);
    c->setNom(QStringLiteral("Moov Money"));
    c->setSoldeInitial(-2000);   // decouvert autorise
    QVERIFY(m_comptes->modifier(c, &erreur));
    QCOMPARE(m_comptes->compte(moov)->nom(), QStringLiteral("Moov Money"));
    QCOMPARE(m_transactions->solde(moov), qint64(-2000));

    c->setNom(QStringLiteral("Wave"));   // renommage vers un nom existant
    QVERIFY(!m_comptes->modifier(c, &erreur));

    QVERIFY(m_comptes->supprimer(wave));
    QVERIFY(!m_comptes->supprimer(wave));
    QCOMPARE(m_comptes->comptes().size(), 2);
}

void TestMetier::compteSuppressionEnCascade()
{
    const int a = nouveauCompte(QStringLiteral("A"), 100000);
    const int b = nouveauCompte(QStringLiteral("B"));
    nouvelleTransaction(TypeTransaction::Depense, a, ALIMENTATION, 100, QDate(2026, 1, 1));
    nouvelleTransaction(TypeTransaction::Revenu, b, SALAIRE, 700, QDate(2026, 1, 1));
    Virement v(0, a, b, 50, QDate(2026, 1, 2));
    m_virements->ajouter(v);
    Recurrence r(0, a, LOGEMENT, TypeTransaction::Depense, 10, QStringLiteral("Loyer"),
                 Frequence::Mensuelle, QDate(2026, 1, 1));
    m_recurrences->ajouter(r);
    ObjectifEpargne o(0, QStringLiteral("Moto"), 1000, a);
    m_objectifs->ajouter(o);

    QVERIFY(m_comptes->supprimer(a));
    QCOMPARE(m_transactions->transactions().size(), 1);
    QVERIFY(m_virements->virements().isEmpty());
    QVERIFY(m_recurrences->recurrences().isEmpty());
    QVERIFY(m_objectifs->objectifs().isEmpty());
    QCOMPARE(m_transactions->solde(b), qint64(700));   // le virement a disparu avec A
}

void TestMetier::transactionsCrudEtSoldes()
{
    const int banque = nouveauCompte(QStringLiteral("Banque"), 10000);
    const int wave = nouveauCompte(QStringLiteral("Wave"), 500);

    const int salaire = nouvelleTransaction(TypeTransaction::Revenu, banque, SALAIRE, 5000,
                                            QDate(2026, 12, 1), QStringLiteral("Salaire"));
    const int courses = nouvelleTransaction(TypeTransaction::Depense, banque, ALIMENTATION, 2000,
                                            QDate(2026, 12, 3), QStringLiteral("Courses"));
    nouvelleTransaction(TypeTransaction::Depense, wave, TRANSPORT, 300, QDate(2026, 11, 20));
    QVERIFY(salaire > 0 && courses > 0);

    QCOMPARE(m_transactions->solde(banque), qint64(13000));
    QCOMPARE(m_transactions->solde(wave), qint64(200));
    QCOMPARE(m_transactions->soldeTotal(), qint64(13200));
    QCOMPARE(m_transactions->totalRevenus(), qint64(5000));
    QCOMPARE(m_transactions->totalDepenses(), qint64(2300));
    QCOMPARE(m_transactions->solde(999), qint64(0));

    const auto toutes = m_transactions->transactions();
    QCOMPARE(toutes.size(), 3);
    QCOMPARE(toutes.first()->id(), courses);   // la plus recente d'abord
    QCOMPARE(m_transactions->transactionsDuCompte(banque).size(), 2);

    // Relecture depuis la base : type, montant, date et libelle conserves.
    const TransactionPtr relue = m_transactions->transaction(courses);
    QVERIFY(relue);
    QCOMPARE(relue->type(), TypeTransaction::Depense);
    QCOMPARE(relue->montant(), qint64(2000));
    QCOMPARE(relue->date(), QDate(2026, 12, 3));
    QCOMPARE(relue->libelle(), QStringLiteral("Courses"));

    relue->setMontant(4000);
    QString erreur;
    QVERIFY(m_transactions->modifier(relue, &erreur));
    QCOMPARE(m_transactions->solde(banque), qint64(11000));

    QVERIFY(m_transactions->supprimer(salaire));
    QVERIFY(!m_transactions->supprimer(salaire));
    QCOMPARE(m_transactions->solde(banque), qint64(6000));
    QCOMPARE(m_transactions->supprimerDuCompte(wave), 1);
    QCOMPARE(m_transactions->transactions().size(), 1);
}

void TestMetier::transactionsRefusees()
{
    const int banque = nouveauCompte(QStringLiteral("Banque"));
    QString erreur;

    TransactionPtr t = TransactionFactory::creer(TypeTransaction::Depense, 0, 999, ALIMENTATION,
                                                 100, QDate(2026, 1, 1), QString());
    QVERIFY(!m_transactions->ajouter(t, &erreur));
    QVERIFY(erreur.contains(QStringLiteral("999")));

    t = TransactionFactory::creer(TypeTransaction::Depense, 0, banque, 999, 100,
                                  QDate(2026, 1, 1), QString());
    QVERIFY(!m_transactions->ajouter(t, &erreur));   // categorie inexistante : cle etrangere
    QVERIFY(!erreur.isEmpty());

    t = TransactionFactory::creer(TypeTransaction::Depense, 0, banque, ALIMENTATION, 0,
                                  QDate(2026, 1, 1), QString());
    QVERIFY(!m_transactions->ajouter(t, &erreur));
    QVERIFY(!m_transactions->ajouter(nullptr, &erreur));

    t = TransactionFactory::creer(TypeTransaction::Depense, 0, banque, ALIMENTATION, 10,
                                  QDate(2026, 1, 1), QString());
    QVERIFY(!m_transactions->modifier(t, &erreur));   // jamais enregistree
    QCOMPARE(m_transactions->transactions().size(), 0);
}

void TestMetier::transactionNatureCategorieCoherente()
{
    // Un revenu range dans une categorie de depense (ou l'inverse) fausse les
    // budgets et les rapports. Le dialogue de saisie filtre les categories,
    // mais l'import CSV passe directement par le service.
    const int banque = nouveauCompte(QStringLiteral("Banque"));
    const TransactionPtr incoherente = TransactionFactory::creer(
        TypeTransaction::Revenu, 0, banque, ALIMENTATION, 1000, QDate(2026, 12, 1),
        QStringLiteral("Revenu classe en Alimentation"));
    QString erreur;
    QVERIFY2(!m_transactions->ajouter(incoherente, &erreur),
             "un revenu a ete accepte dans la categorie de depense Alimentation");
}

void TestMetier::importGroupeToutOuRien()
{
    const int banque = nouveauCompte(QStringLiteral("Banque"));
    const QDate jour(2026, 12, 1);
    QVector<TransactionPtr> lot{
        TransactionFactory::creer(TypeTransaction::Depense, 0, banque, ALIMENTATION, 10, jour, QString()),
        TransactionFactory::creer(TypeTransaction::Depense, 0, 999, ALIMENTATION, 10, jour, QString()),
        TransactionFactory::creer(TypeTransaction::Depense, 0, banque, ALIMENTATION, 10, jour, QString())};
    QString erreur;
    QVERIFY(!m_transactions->ajouterTout(lot, &erreur));
    QVERIFY2(erreur.contains(QStringLiteral("2")), qPrintable(erreur));
    QCOMPARE(m_transactions->transactions().size(), 0);   // rien n'est reste

    lot = {TransactionFactory::creer(TypeTransaction::Depense, 0, banque, ALIMENTATION, 10, jour, QString()),
           TransactionFactory::creer(TypeTransaction::Revenu, 0, banque, SALAIRE, 30, jour, QString())};
    QVERIFY(m_transactions->ajouterTout(lot, &erreur));
    QCOMPARE(m_transactions->transactions().size(), 2);
    QCOMPARE(m_transactions->solde(banque), qint64(20));
}

void TestMetier::virements()
{
    const int a = nouveauCompte(QStringLiteral("A"), 10000);
    const int b = nouveauCompte(QStringLiteral("B"), 0);
    Virement v(0, a, b, 3000, QDate(2026, 12, 1), QStringLiteral("Épargne"));
    m_virements->ajouter(v);
    QVERIFY(v.id() > 0);
    QCOMPARE(m_transactions->solde(a), qint64(7000));
    QCOMPARE(m_transactions->solde(b), qint64(3000));
    QCOMPARE(m_transactions->soldeTotal(), qint64(10000));   // un virement ne cree pas d'argent

    Virement memeCompte(0, a, a, 10, QDate(2026, 12, 1));
    QVERIFY_EXCEPTION_THROWN(m_virements->ajouter(memeCompte), ValidationException);
    Virement nul(0, a, b, 0, QDate(2026, 12, 1));
    QVERIFY_EXCEPTION_THROWN(m_virements->ajouter(nul), ValidationException);
    Virement fantome(0, a, 999, 10, QDate(2026, 12, 1));
    QVERIFY_EXCEPTION_THROWN(m_virements->ajouter(fantome), CashfloodException);

    Virement second(0, b, a, 1000, QDate(2026, 12, 5));
    m_virements->ajouter(second);
    QCOMPARE(m_virements->virements().first()->id(), second.id());   // tri date decroissante

    m_virements->supprimer(v.id());
    m_virements->supprimer(second.id());
    QCOMPARE(m_transactions->solde(a), qint64(10000));
    QCOMPARE(m_transactions->solde(b), qint64(0));
}

// ===========================================================================
// D. Categories, recherche, budgets
// ===========================================================================

void TestMetier::categoriesCrud()
{
    QSignalSpy signal(m_categories.get(), &CategorieService::donneesModifiees);
    Categorie internet(0, QStringLiteral("Internet"), NatureCategorie::Depense, QColor(Qt::blue));
    m_categories->ajouter(internet);
    QVERIFY(internet.id() > 12);
    QCOMPARE(signal.count(), 1);
    QCOMPARE(m_categories->categorie(internet.id())->couleur(), QColor(Qt::blue));

    Categorie doublon(0, QStringLiteral("  INTERNET "), NatureCategorie::Depense);
    QVERIFY_EXCEPTION_THROWN(m_categories->ajouter(doublon), ValidationException);
    Categorie autreNature(0, QStringLiteral("Internet"), NatureCategorie::Revenu);
    m_categories->ajouter(autreNature);   // meme nom, autre nature : autorise
    Categorie vide(0, QStringLiteral("   "));
    QVERIFY_EXCEPTION_THROWN(m_categories->ajouter(vide), ValidationException);

    internet.setNom(QStringLiteral("Internet et téléphone"));
    m_categories->modifier(internet);
    QCOMPARE(m_categories->categorie(internet.id())->nom(), QStringLiteral("Internet et téléphone"));

    Categorie jamaisEnregistree(0, QStringLiteral("X"));
    QVERIFY_EXCEPTION_THROWN(m_categories->modifier(jamaisEnregistree), EntiteIntrouvableException);
    QVERIFY_EXCEPTION_THROWN(m_categories->categorie(999), EntiteIntrouvableException);
}

void TestMetier::categorieSuppressionAvecRemplacement()
{
    const int banque = nouveauCompte(QStringLiteral("Banque"));
    const int t = nouvelleTransaction(TypeTransaction::Depense, banque, TRANSPORT, 500, QDate(2026, 12, 1));

    int nombre = 0;
    QVERIFY(m_categories->estUtilisee(TRANSPORT, &nombre));
    QCOMPARE(nombre, 1);
    QVERIFY_EXCEPTION_THROWN(m_categories->supprimer(TRANSPORT), ValidationException);
    QVERIFY_EXCEPTION_THROWN(m_categories->supprimer(TRANSPORT, SALAIRE), ValidationException);   // autre nature

    m_categories->supprimer(TRANSPORT, LOGEMENT);
    QCOMPARE(m_transactions->transaction(t)->categorieId(), LOGEMENT);
    QVERIFY_EXCEPTION_THROWN(m_categories->categorie(TRANSPORT), EntiteIntrouvableException);

    m_categories->supprimer(PRIME);   // inutilisee : suppression directe
    QCOMPARE(m_categories->categories().size(), 10);
}

void TestMetier::categorieChangementNatureUtilisee()
{
    // Passer "Alimentation" en categorie de revenu alors qu'elle contient des
    // depenses rend ces depenses incoherentes (cf. transactionNatureCategorieCoherente).
    const int banque = nouveauCompte(QStringLiteral("Banque"));
    nouvelleTransaction(TypeTransaction::Depense, banque, ALIMENTATION, 500, QDate(2026, 12, 1));
    std::shared_ptr<Categorie> alimentation = m_categories->categorie(ALIMENTATION);
    alimentation->setNature(NatureCategorie::Revenu);
    bool refuse = false;
    try {
        m_categories->modifier(*alimentation);
    } catch (const ValidationException &) {
        refuse = true;
    }
    QVERIFY2(refuse, "la nature d'une categorie deja utilisee a pu etre changee");
}

void TestMetier::recherche()
{
    const int a = nouveauCompte(QStringLiteral("A"));
    const int b = nouveauCompte(QStringLiteral("B"));
    nouvelleTransaction(TypeTransaction::Depense, a, ALIMENTATION, 1000, QDate(2026, 12, 1), QStringLiteral("Marché"));
    nouvelleTransaction(TypeTransaction::Depense, b, ALIMENTATION, 3000, QDate(2026, 12, 2), QStringLiteral("Supermarché"));
    nouvelleTransaction(TypeTransaction::Revenu, a, SALAIRE, 9000, QDate(2026, 11, 28), QStringLiteral("Paie"));

    FiltreTransaction filtre;
    QCOMPARE(m_categories->transactions(filtre).size(), 3);
    filtre.setTexte(QStringLiteral("MARCHÉ"));
    QCOMPARE(m_categories->transactions(filtre).size(), 2);
    filtre.setCompteId(a);
    QCOMPARE(m_categories->transactions(filtre).size(), 1);
    filtre.effacer();
    filtre.setDateDebut(QDate(2026, 12, 1));
    filtre.setDateFin(QDate(2026, 12, 31));
    QCOMPARE(m_categories->transactions(filtre).size(), 2);
    filtre.setDateFin(QDate(2026, 1, 1));
    QVERIFY_EXCEPTION_THROWN(m_categories->transactions(filtre), ValidationException);
}

void TestMetier::budgetsSuiviEtPersistance()
{
    const int banque = nouveauCompte(QStringLiteral("Banque"), 100000);
    auto courses = std::make_shared<Budget>(0, QStringLiteral("Courses et transport"), 10000,
                                            Periode::Mensuelle, QDate(2026, 12, 1));
    courses->setCategorieIds({ALIMENTATION, TRANSPORT});
    QSignalSpy signal(m_budgets.get(), &BudgetService::donneesModifiees);
    m_budgets->ajouter(*courses);
    QVERIFY(courses->id() > 0);
    QCOMPARE(signal.count(), 1);

    const auto relu = m_budgets->budget(courses->id());
    QCOMPARE(relu->categorieIds(), (QSet<int>{ALIMENTATION, TRANSPORT}));
    QCOMPARE(relu->plafond(), qint64(10000));
    QCOMPARE(relu->dateDebut(), QDate(2026, 12, 1));

    nouvelleTransaction(TypeTransaction::Depense, banque, ALIMENTATION, 6000, QDate(2026, 12, 5));
    nouvelleTransaction(TypeTransaction::Depense, banque, TRANSPORT, 3000, QDate(2026, 12, 10));
    nouvelleTransaction(TypeTransaction::Depense, banque, LOGEMENT, 5000, QDate(2026, 12, 6));      // non couverte
    nouvelleTransaction(TypeTransaction::Depense, banque, ALIMENTATION, 2000, QDate(2026, 11, 20)); // periode precedente
    nouvelleTransaction(TypeTransaction::Revenu, banque, SALAIRE, 50000, QDate(2026, 12, 1));      // revenu

    const QDate ref(2026, 12, 11);
    QCOMPARE(m_budgets->depenses(courses->id(), ref), qint64(9000));
    auto suivi = m_budgets->suivi(ref);
    QCOMPARE(suivi.size(), 1);
    QCOMPARE(suivi.first().etat(), EtatBudget::Alerte);
    QCOMPARE(suivi.first().taux(), 0.9);

    nouvelleTransaction(TypeTransaction::Depense, banque, ALIMENTATION, 1500, QDate(2026, 12, 11));
    QCOMPARE(m_budgets->suivi(ref).first().etat(), EtatBudget::Depasse);
    QCOMPARE(m_budgets->suivi(QDate(2027, 1, 3)).first().etat(), EtatBudget::Ok);   // nouveau mois

    auto doublon = std::make_shared<Budget>(0, QStringLiteral("COURSES ET TRANSPORT"), 1,
                                            Periode::Mensuelle, QDate(2026, 12, 1));
    doublon->ajouterCategorie(LOGEMENT);
    QVERIFY_EXCEPTION_THROWN(m_budgets->ajouter(*doublon), ValidationException);
    auto sansCategorie = std::make_shared<Budget>(0, QStringLiteral("Vide"), 1,
                                                  Periode::Mensuelle, QDate(2026, 12, 1));
    QVERIFY_EXCEPTION_THROWN(m_budgets->ajouter(*sansCategorie), ValidationException);

    relu->setPlafond(20000);
    relu->retirerCategorie(TRANSPORT);
    m_budgets->modifier(*relu);
    QCOMPARE(m_budgets->budget(courses->id())->categorieIds(), (QSet<int>{ALIMENTATION}));
    QCOMPARE(m_budgets->suivi(ref).first().etat(), EtatBudget::Ok);   // 7500 / 20000

    m_budgets->supprimer(courses->id());
    QVERIFY(m_budgets->budgets().isEmpty());
    QVERIFY_EXCEPTION_THROWN(m_budgets->supprimer(courses->id()), EntiteIntrouvableException);
}

void TestMetier::budgetCategorieSupprimee()
{
    auto budget = std::make_shared<Budget>(0, QStringLiteral("Mobilité"), 5000,
                                           Periode::Mensuelle, QDate(2026, 12, 1));
    budget->setCategorieIds({TRANSPORT, LOGEMENT});
    m_budgets->ajouter(*budget);
    m_categories->supprimer(TRANSPORT);   // inutilisee
    QCOMPARE(m_budgets->budget(budget->id())->categorieIds(), (QSet<int>{LOGEMENT}));

    // Si la derniere categorie disparait, le budget doit rester lisible.
    m_categories->supprimer(LOGEMENT);
    const auto liste = m_budgets->budgets();
    QCOMPARE(liste.size(), 1);
    QVERIFY(liste.first()->categorieIds().isEmpty());
    QCOMPARE(m_budgets->suivi(QDate(2026, 12, 11)).first().depense(), qint64(0));
}

// ===========================================================================
// E. Recurrences, objectifs, devises, PIN
// ===========================================================================

void TestMetier::recurrencesGeneration()
{
    const int banque = nouveauCompte(QStringLiteral("Banque"), 0);
    Recurrence loyer(0, banque, LOGEMENT, TypeTransaction::Depense, 50000, QStringLiteral("Loyer"),
                     Frequence::Mensuelle, QDate(2026, 9, 5));
    m_recurrences->ajouter(loyer);
    Recurrence enPause(0, banque, SALAIRE, TypeTransaction::Revenu, 1000, QStringLiteral("Pause"),
                       Frequence::Quotidienne, QDate(2026, 9, 1), QDate(), 0, false);
    m_recurrences->ajouter(enPause);
    Recurrence salaire(0, banque, SALAIRE, TypeTransaction::Revenu, 200000, QStringLiteral("Salaire"),
                       Frequence::Mensuelle, QDate(2026, 12, 25));
    m_recurrences->ajouter(salaire);

    QSignalSpy signal(m_recurrences.get(), &RecurrenceService::echeancesGenerees);
    QStringList erreurs;
    QCOMPARE(m_recurrences->genererEcheances(QDate(2026, 12, 11), &erreurs), 4);   // 5/9, 5/10, 5/11, 5/12
    QVERIFY2(erreurs.isEmpty(), qPrintable(erreurs.join('\n')));
    QCOMPARE(signal.count(), 1);
    QCOMPARE(m_transactions->transactions().size(), 4);
    QCOMPARE(m_transactions->solde(banque), qint64(-200000));
    QCOMPARE(m_recurrences->recurrence(loyer.id())->nombreGenerees(), 4);
    QCOMPARE(m_recurrences->recurrence(loyer.id())->prochaineEcheance(), QDate(2027, 1, 5));

    QCOMPARE(m_recurrences->genererEcheances(QDate(2026, 12, 11)), 0);   // idempotent
    QCOMPARE(m_transactions->transactions().size(), 4);

    QCOMPARE(m_recurrences->totalMensuel(TypeTransaction::Depense), qint64(50000));
    QCOMPARE(m_recurrences->totalMensuel(TypeTransaction::Revenu), qint64(200000));   // la pause ne compte pas

    Recurrence invalide(0, banque, LOGEMENT, TypeTransaction::Depense, 0, QStringLiteral("x"),
                        Frequence::Mensuelle, QDate(2026, 1, 1));
    QVERIFY_EXCEPTION_THROWN(m_recurrences->ajouter(invalide), ValidationException);
    Recurrence nonEnregistree(0, banque, LOGEMENT, TypeTransaction::Depense, 10, QStringLiteral("x"),
                              Frequence::Mensuelle, QDate(2026, 1, 1));
    QVERIFY_EXCEPTION_THROWN(m_recurrences->modifier(nonEnregistree), ValidationException);

    m_recurrences->supprimer(loyer.id());
    QCOMPARE(m_transactions->transactions().size(), 4);   // l'historique reste
}

void TestMetier::recurrenceReactivationSauteLePasse()
{
    const int banque = nouveauCompte(QStringLiteral("Banque"));
    const QDate aujourdhui = QDate::currentDate();
    Recurrence r(0, banque, TRANSPORT, TypeTransaction::Depense, 500, QStringLiteral("Taxi"),
                 Frequence::Hebdomadaire, aujourdhui.addDays(-60), QDate(), 0, false);
    m_recurrences->ajouter(r);
    m_recurrences->basculerActivation(r.id());
    const RecurrencePtr relue = m_recurrences->recurrence(r.id());
    QVERIFY(relue->estActive());
    QVERIFY(relue->nombreGenerees() >= 8);
    QVERIFY(m_recurrences->genererEcheances(aujourdhui) <= 1);   // seulement aujourd'hui, pas le passe
    m_recurrences->basculerActivation(r.id());
    QVERIFY(!m_recurrences->recurrence(r.id())->estActive());
}

void TestMetier::objectifsProgression()
{
    const int epargne = nouveauCompte(QStringLiteral("Épargne"), 20000);
    const QDate ref(2026, 12, 11);
    ObjectifEpargne moto(0, QStringLiteral("Moto"), 100000, epargne, QDate(2027, 5, 11));
    QSignalSpy signal(m_objectifs.get(), &ObjectifService::donneesModifiees);
    m_objectifs->ajouter(moto);
    QCOMPARE(signal.count(), 1);

    auto p = m_objectifs->progression(moto, ref);
    QCOMPARE(p.reuni(), qint64(20000));
    QCOMPARE(p.reste(), qint64(80000));
    QCOMPARE(p.moisRestants(), 5);
    QCOMPARE(p.effortMensuel(), qint64(16000));

    nouvelleTransaction(TypeTransaction::Revenu, epargne, SALAIRE, 90000, QDate(2026, 12, 1));
    QVERIFY(m_objectifs->progression(moto, ref).estAtteint());

    ObjectifEpargne depasse(0, QStringLiteral("Passé"), 999999, epargne, QDate(2026, 1, 1));
    QCOMPARE(m_objectifs->progression(depasse, ref).moisRestants(), 1);   // echeance depassee

    ObjectifEpargne nonEnregistre(0, QStringLiteral("X"), 10, epargne);
    QVERIFY_EXCEPTION_THROWN(m_objectifs->modifier(nonEnregistre), ValidationException);
    m_objectifs->supprimer(moto.id());
    QVERIFY(m_objectifs->objectifs().isEmpty());
}

void TestMetier::devisesConversion()
{
    QCOMPARE(m_convertisseur->convertir(1.0, QStringLiteral("EUR"), QStringLiteral("XOF")), 655.957);
    QVERIFY(qAbs(m_convertisseur->convertir(655.957, QStringLiteral("XOF"), QStringLiteral("EUR")) - 1.0) < 1e-9);
    QCOMPARE(m_convertisseur->convertir(1000.0, QStringLiteral("XAF"), QStringLiteral("XOF")), 1000.0);
    QVERIFY(ConvertisseurDevises::estFixe(QStringLiteral("eur")));
    QVERIFY(!ConvertisseurDevises::estFixe(QStringLiteral("USD")));

    QVERIFY_EXCEPTION_THROWN(m_convertisseur->convertir(1, QStringLiteral("USD"), QStringLiteral("XOF")),
                             ValidationException);
    m_convertisseur->definirTaux(QStringLiteral("USD"), 600.0);
    QCOMPARE(m_convertisseur->convertir(10, QStringLiteral("USD"), QStringLiteral("XOF")), 6000.0);
    m_convertisseur->definirTaux(QStringLiteral("USD"), 610.0);   // meme jour : remplace
    QCOMPARE(m_convertisseur->taux(QStringLiteral("usd")), 610.0);
    QVERIFY_EXCEPTION_THROWN(m_convertisseur->definirTaux(QStringLiteral("EUR"), 700), ValidationException);
    QVERIFY_EXCEPTION_THROWN(m_convertisseur->definirTaux(QStringLiteral("GBP"), -1), ValidationException);

    bool usdConnu = false;
    for (const auto &t : m_convertisseur->tauxConnus()) {
        usdConnu = usdConnu || t.code() == QStringLiteral("USD");
    }
    QVERIFY(usdConnu);

    const CatalogueDevises &catalogue = CatalogueDevises::instance();
    QVERIFY(catalogue.devises().size() > 100);
    QCOMPARE(catalogue.devise(QStringLiteral("XOF")).decimales(), 0);
    QCOMPARE(catalogue.devise(QStringLiteral("EUR")).decimales(), 2);
    QVERIFY(catalogue.devise(QStringLiteral("USD")).nom().contains(QStringLiteral("Dollar")));
    const QString euros = ConvertisseurDevises::formater(1234.5, QStringLiteral("EUR"));
    QVERIFY2(euros.contains(QStringLiteral("234,50")), qPrintable(euros));
}

void TestMetier::codePin()
{
    QVERIFY(CodePinService::estFormatValide(QStringLiteral("1234")));
    QVERIFY(CodePinService::estFormatValide(QStringLiteral("12345678")));
    QVERIFY(!CodePinService::estFormatValide(QStringLiteral("123")));
    QVERIFY(!CodePinService::estFormatValide(QStringLiteral("123456789")));
    QVERIFY(!CodePinService::estFormatValide(QStringLiteral("12a4")));

    CodePinService pin;
    pin.desactiver();
    QVERIFY(!pin.estActive());
    QVERIFY(!pin.verifier(QStringLiteral("1234")));
    QVERIFY_EXCEPTION_THROWN(pin.definir(QStringLiteral("abc")), ValidationException);

    pin.definir(QStringLiteral("2026"));
    QVERIFY(pin.estActive());
    QVERIFY(pin.verifier(QStringLiteral("2026")));
    QVERIFY(!pin.verifier(QStringLiteral("2027")));
    QVERIFY(QSettings().value(QStringLiteral("securite/pinEmpreinte")).toString() != QStringLiteral("2026"));

    pin.desactiver();
    QVERIFY(!pin.estActive());
    QVERIFY(!pin.verifier(QStringLiteral("2026")));
}

// ===========================================================================
// F. Sauvegarde, rapport, bourse
// ===========================================================================

void TestMetier::sauvegardeEtRestauration()
{
    SauvegardeService sauvegardes;
    QCOMPARE(QFileInfo(sauvegardes.cheminBase()).absoluteFilePath(),
             QFileInfo(m_cheminBase).absoluteFilePath());

    const int avant = nouveauCompte(QStringLiteral("Avant"), 1234);
    nouvelleTransaction(TypeTransaction::Revenu, avant, SALAIRE, 100, QDate(2026, 12, 1));
    const QString fichier = m_dossier.filePath(QStringLiteral("ma sauvegarde d'essai.db"));
    sauvegardes.sauvegarder(fichier);
    QVERIFY(QFile::exists(fichier));

    nouveauCompte(QStringLiteral("Après"));
    QCOMPARE(m_comptes->comptes().size(), 2);

    sauvegardes.restaurer(fichier);
    QVERIFY(DatabaseManager::instance().estOuverte());
    const auto comptes = m_comptes->comptes();
    QCOMPARE(comptes.size(), 1);
    QCOMPARE(comptes.first()->nom(), QStringLiteral("Avant"));
    QCOMPARE(m_transactions->solde(avant), qint64(1334));
    QVERIFY(QFile::exists(sauvegardes.copieSecurite()));

    QVERIFY_EXCEPTION_THROWN(sauvegardes.sauvegarder(m_cheminBase), ValidationException);
    QVERIFY_EXCEPTION_THROWN(sauvegardes.sauvegarder(QString()), ValidationException);
    QVERIFY_EXCEPTION_THROWN(sauvegardes.restaurer(m_dossier.filePath(QStringLiteral("absent.db"))),
                             ValidationException);
    const QString texte = m_dossier.filePath(QStringLiteral("pas_une_base.db"));
    {
        QFile f(texte);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("ceci n'est pas une base SQLite");
    }
    QVERIFY_EXCEPTION_THROWN(sauvegardes.restaurer(texte), ValidationException);
    QCOMPARE(m_comptes->comptes().size(), 1);   // la base courante est intacte
}

void TestMetier::rapportMensuelEtPdf()
{
    const int banque = nouveauCompte(QStringLiteral("Banque"), 0);
    nouvelleTransaction(TypeTransaction::Revenu, banque, SALAIRE, 100000, QDate(2026, 12, 1));
    nouvelleTransaction(TypeTransaction::Depense, banque, ALIMENTATION, 30000, QDate(2026, 12, 3));
    nouvelleTransaction(TypeTransaction::Depense, banque, TRANSPORT, 10000, QDate(2026, 12, 31));
    nouvelleTransaction(TypeTransaction::Revenu, banque, SALAIRE, 80000, QDate(2026, 11, 30));
    nouvelleTransaction(TypeTransaction::Depense, banque, ALIMENTATION, 20000, QDate(2026, 11, 2));
    auto budget = std::make_shared<Budget>(0, QStringLiteral("Courses"), 25000, Periode::Mensuelle,
                                           QDate(2026, 1, 1));
    budget->ajouterCategorie(ALIMENTATION);
    m_budgets->ajouter(*budget);

    const ConstructeurRapport constructeur(m_comptes.get(), m_transactions.get(), m_categories.get(),
                                           m_budgets.get());
    const RapportMensuel rapport = constructeur.construire(QDate(2026, 12, 15));
    QCOMPARE(rapport.debut(), QDate(2026, 12, 1));
    QCOMPARE(rapport.fin(), QDate(2026, 12, 31));
    QCOMPARE(rapport.revenus(), qint64(100000));
    QCOMPARE(rapport.depenses(), qint64(40000));
    QCOMPARE(rapport.solde(), qint64(60000));
    QCOMPARE(rapport.revenusMoisPrecedent(), qint64(80000));
    QCOMPARE(rapport.depensesMoisPrecedent(), qint64(20000));
    QCOMPARE(rapport.tauxEpargne(), 0.6);
    QCOMPARE(rapport.transactions().size(), 3);
    qint64 totalCategories = 0;
    for (const auto &ligne : rapport.categories()) {
        totalCategories += ligne.montant();
    }
    QCOMPARE(totalCategories, rapport.depenses());
    QCOMPARE(rapport.budgets().size(), 1);
    QCOMPARE(rapport.budgets().first().etat(), EtatBudget::Depasse);   // 30000 / 25000
    QCOMPARE(rapport.comptes().size(), 1);
    QCOMPARE(rapport.comptes().first().solde(), qint64(120000));

    QVERIFY(constructeur.construire(QDate(2025, 6, 1)).estVide());

    const QString pdf = m_dossier.filePath(QStringLiteral("rapport.pdf"));
    RapportPdf().ecrire(rapport, pdf);
    QFile fichier(pdf);
    QVERIFY(fichier.open(QIODevice::ReadOnly));
    QVERIFY(fichier.size() > 2000);
    QVERIFY(fichier.read(5) == "%PDF-");
    QVERIFY(RapportPdf::montant(1234567).startsWith(QStringLiteral("1 234 567")));
    QVERIFY(RapportPdf::montant(-500).startsWith(QStringLiteral("-500")));
}

void TestMetier::bourseImportCours()
{
    ImporteurCours importeur;
    const SerieCours serie = importeur.lireTexte(QStringLiteral(
        "Date,Open,Close,Adj Close\n"
        "2026-01-02,1,10,9.5\n"
        "2026-01-05,1,11,10.5\n"
        "ligne,cassee\n"
        "2026-01-06,1,12,11.5\n"));
    QCOMPARE(serie.size(), 3);
    QCOMPARE(serie.first().date(), QDate(2026, 1, 2));
    QCOMPARE(serie.first().cloture(), 9.5);   // "Adj Close" prioritaire sur "Close"
    QCOMPARE(serie.last().cloture(), 11.5);
    QCOMPARE(importeur.lignesIgnorees(), 1);

    const SerieCours francais = importeur.lireTexte(QStringLiteral(
        "Date;Ouverture;Clôture\n02/01/2026;1;1234,5\n05/01/2026;1;1300\n"));
    QCOMPARE(francais.size(), 2);
    QCOMPARE(francais.first().cloture(), 1234.5);

    QVERIFY_EXCEPTION_THROWN(importeur.lireTexte(QStringLiteral("\n\n")), ValidationException);
    QVERIFY_EXCEPTION_THROWN(importeur.lireTexte(QStringLiteral("Jour,Volume\n1,2\n")), ValidationException);
}

void TestMetier::bourseSimulationEtAnalyse()
{
    std::vector<double> cours;
    SerieCours serie;
    for (int i = 0; i < 300; ++i) {
        const double valeur = 100.0 * std::pow(1.001, i) * (i % 2 ? 1.004 : 0.996);
        cours.push_back(valeur);
        serie.append(PointCours(QDate(2025, 1, 1).addDays(i), valeur));
    }
    const StatistiquesRendements stats = StatistiquesRendements::depuisCours(cours);
    QCOMPARE(stats.nombre(), 299);
    QVERIFY(stats.ecartType() > 0.0);

    const SimulateurMonteCarlo a(stats, 42u);
    const SimulateurMonteCarlo b(stats, 42u);
    const auto projA = a.projeter(100.0, 60);
    const auto projB = b.projeter(100.0, 60);
    QVERIFY(!projA.empty());
    QCOMPARE(projA.size(), projB.size());
    for (size_t i = 0; i < projA.size(); ++i) {
        QCOMPARE(projA[i].mediane, projB[i].mediane);   // meme graine : meme resultat
        QVERIFY(projA[i].bas <= projA[i].mediane && projA[i].mediane <= projA[i].haut);
    }
    const Fourchette versements = a.simulerVersements(1000.0, 12);
    QVERIFY(versements.bas > 0.0 && versements.bas <= versements.mediane
            && versements.mediane <= versements.haut);

    const AnalyseTitre analyse(serie);
    QVERIFY(analyse.estExploitable());
    QCOMPARE(analyse.nombrePoints(), 300);
    QCOMPARE(analyse.debut(), QDate(2025, 1, 1));
    QCOMPARE(analyse.dernierCours(), cours.back());
    QCOMPARE(analyse.tendance(), AnalyseTitre::Tendance::Haussiere);
    QVERIFY(analyse.rendementAnnuel() > 0.0);
    QVERIFY(!analyse.projeter(2).empty());

    SerieCours courte = serie.mid(0, 10);
    QVERIFY(!AnalyseTitre(courte).estExploitable());
    QVERIFY(!AnalyseTitre(SerieCours()).estExploitable());   // ne plante pas sur une serie vide
}

void TestMetier::bourseConseiller()
{
    using R = ProfilInvestisseur::Reaction;
    using P = PlanInvestissement::Profil;
    QCOMPARE(ConseillerInvestissement::evaluer(ProfilInvestisseur(10, R::Racheter, false, 50000, 100000, 0.03)),
             P::Prudent);   // pas d'epargne de precaution
    QCOMPARE(ConseillerInvestissement::evaluer(ProfilInvestisseur(2, R::Racheter, true, 50000, 100000, 0.03)),
             P::Prudent);   // horizon trop court
    QCOMPARE(ConseillerInvestissement::evaluer(ProfilInvestisseur(5, R::Vendre, true, 50000, 100000, 0.03)),
             P::Prudent);
    QCOMPARE(ConseillerInvestissement::evaluer(ProfilInvestisseur(5, R::Attendre, true, 50000, 100000, 0.03)),
             P::Equilibre);
    QCOMPARE(ConseillerInvestissement::evaluer(ProfilInvestisseur(10, R::Racheter, true, 50000, 100000, 0.03)),
             P::Dynamique);

    const ConseillerInvestissement conseiller;
    const PlanInvestissement plan = conseiller.construirePlan(
        ProfilInvestisseur(10, R::Attendre, true, 50000, 100000, 0.03), {});
    QCOMPARE(plan.horizonAnnees(), 10);
    QVERIFY(plan.partActions() >= 0.0 && plan.partActions() <= 1.0);
    QVERIFY(!plan.conseils().isEmpty());
}

void TestMetier::bourseServicePersistance()
{
    Instrument sonatel(0, QStringLiteral("SNTS"), QStringLiteral("Sonatel"), QStringLiteral("XOF"));
    m_bourse->ajouter(sonatel);
    QVERIFY(sonatel.id() > 0);
    Instrument doublon(0, QStringLiteral("snts"), QStringLiteral("Autre"), QStringLiteral("XOF"));
    QVERIFY_EXCEPTION_THROWN(m_bourse->ajouter(doublon), ValidationException);
    Instrument espace(0, QStringLiteral("SN TS"), QStringLiteral("x"), QStringLiteral("XOF"));
    QVERIFY_EXCEPTION_THROWN(m_bourse->ajouter(espace), ValidationException);

    SerieCours serie{PointCours(QDate(2026, 1, 5), 25000), PointCours(QDate(2026, 1, 2), 24000),
                     PointCours(QDate(2026, 1, 6), -1), PointCours(QDate(2026, 1, 7), 25500)};
    QCOMPARE(m_bourse->enregistrerCours(sonatel.id(), serie), 3);   // le cours negatif est ignore
    const SerieCours relue = m_bourse->cours(sonatel.id());
    QCOMPARE(relue.size(), 3);
    QCOMPARE(relue.first().date(), QDate(2026, 1, 2));   // trie par date
    QCOMPARE(m_bourse->enregistrerCours(sonatel.id(), {PointCours(QDate(2026, 1, 2), 24100)}), 1);
    QCOMPARE(m_bourse->cours(sonatel.id()).first().cloture(), 24100.0);   // remplace, pas de doublon
    QVERIFY(m_bourse->statistiquesMensuelles().empty());   // moins d'un an d'historique

    m_bourse->supprimer(sonatel.id());
    QVERIFY(m_bourse->instruments().isEmpty());
    QVERIFY(m_bourse->cours(sonatel.id()).isEmpty());   // cours supprimes en cascade
}

// ===========================================================================
// G. Robustesse de l'ouverture
// ===========================================================================

void TestMetier::baseCorrompueCheminImpose()
{
    const QString corrompue = m_dossier.filePath(QStringLiteral("corrompue.db"));
    {
        QFile f(corrompue);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray(8192, '\x5A'));
    }
    DatabaseManager &base = DatabaseManager::instance();
    base.fermer();
    QVERIFY_EXCEPTION_THROWN(base.ouvrir(corrompue), BaseDeDonneesException);
    QVERIFY(!base.estOuverte());
    QVERIFY(QFile::exists(corrompue));   // chemin impose : le fichier n'est pas deplace

    base.ouvrir(m_cheminBase);   // on repart sur la base de test
    QVERIFY(base.estOuverte());
    QCOMPARE(m_categories->categories().size(), 12);
}

QTEST_MAIN(TestMetier)
#include "tst_metier.moc"
