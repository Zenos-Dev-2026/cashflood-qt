// Test de fumee de l'interface de Ca$hfl00d.
//
// Construit la vraie fenetre principale sur une base temporaire remplie de
// donnees, puis parcourt toutes les pages, bascule les themes et redimensionne
// la fenetre. Toute boite de dialogue modale qui s'ouvrirait est fermee
// automatiquement et signalee, pour que le test ne reste jamais bloque.

#include "data/budgetrepository.h"
#include "data/compterepository.h"
#include "data/databasemanager.h"
#include "data/recurrencerepository.h"
#include "data/transactionrepository.h"
#include "models/budget.h"
#include "models/compte.h"
#include "models/recurrence.h"
#include "models/transactionfactory.h"
#include "ui/mainwindow.h"
#include "ui/pagebase.h"
#include "ui/theme/thememanager.h"

#include <QApplication>
#include <QDialog>
#include <QListWidget>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

class TestInterface : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dossier;
    QStringList m_dialoguesFermes;
    QTimer m_gardien;

    void remplirBase();

private slots:
    void initTestCase();
    void cleanupTestCase();
    void fenetrePrincipaleEtToutesLesPages();
    void themesEtTailles();
};

void TestInterface::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("CashfloodTestsInterface"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_interface"));
    QSettings().clear();

    QVERIFY(m_dossier.isValid());
    DatabaseManager::instance().ouvrir(m_dossier.filePath(QStringLiteral("ui.db")));
    remplirBase();

    // Ferme toute fenetre modale (QMessageBox, dialogue) et la note.
    m_gardien.setInterval(200);
    connect(&m_gardien, &QTimer::timeout, this, [this] {
        if (QWidget *modale = QApplication::activeModalWidget()) {
            m_dialoguesFermes << modale->windowTitle();
            if (auto *dialogue = qobject_cast<QDialog *>(modale)) {
                dialogue->reject();
            } else {
                modale->close();
            }
        }
    });
    m_gardien.start();
}

void TestInterface::remplirBase()
{
    CompteRepository comptes;
    TransactionRepository transactions;
    BudgetRepository budgets;
    RecurrenceRepository recurrences;

    Compte banque;
    banque.setNom(QStringLiteral("Banque"));
    banque.setSoldeInitial(150000);
    comptes.sauvegarder(banque);
    Compte wave;
    wave.setNom(QStringLiteral("Wave"));
    wave.setType(TypeCompte::MobileMoney);
    wave.setPosition(1);
    comptes.sauvegarder(wave);

    const QDate aujourdhui = QDate::currentDate();
    for (int i = 0; i < 40; ++i) {
        const bool revenu = i % 7 == 0;
        const TransactionPtr t = TransactionFactory::creer(
            revenu ? TypeTransaction::Revenu : TypeTransaction::Depense, 0,
            i % 2 ? banque.id() : wave.id(), revenu ? 1 : 2 + i % 5, 1000 + 250 * i,
            aujourdhui.addDays(-3 * i), QStringLiteral("Opération %1").arg(i));
        transactions.sauvegarder(*t);
    }

    Budget courses(0, QStringLiteral("Courses"), 5000, Periode::Mensuelle,
                   QDate(aujourdhui.year(), aujourdhui.month(), 1));
    courses.setCategorieIds({2, 3});
    budgets.sauvegarder(courses);

    Recurrence loyer(0, banque.id(), 4, TypeTransaction::Depense, 40000, QStringLiteral("Loyer"),
                     Frequence::Mensuelle, aujourdhui.addMonths(-2));
    recurrences.sauvegarder(loyer);
}

void TestInterface::cleanupTestCase()
{
    m_gardien.stop();
    QSettings().clear();
    DatabaseManager::instance().fermer();
}

void TestInterface::fenetrePrincipaleEtToutesLesPages()
{
    MainWindow fenetre;
    fenetre.resize(1280, 800);
    fenetre.show();
    QVERIFY(QTest::qWaitForWindowExposed(&fenetre));
    QTest::qWait(1500);   // echeances recurrentes (400 ms) et visite guidee (700 ms)

    auto *navigation = fenetre.findChild<QListWidget *>();
    auto *pile = fenetre.findChild<QStackedWidget *>();
    QVERIFY(navigation);
    QVERIFY(pile);
    QVERIFY2(navigation->count() >= 9,
             qPrintable(QStringLiteral("%1 pages seulement").arg(navigation->count())));
    QCOMPARE(pile->count(), navigation->count());

    QStringList titres;
    for (int i = 0; i < navigation->count(); ++i) {
        navigation->setCurrentRow(i);
        QTest::qWait(150);
        QCOMPARE(pile->currentIndex(), i);
        auto *page = dynamic_cast<PageBase *>(pile->currentWidget());
        QVERIFY(page);
        QVERIFY(page->isVisible());
        page->rafraichir();
        titres << page->titre();
    }
    qInfo("Pages parcourues : %s", qPrintable(titres.join(QStringLiteral(", "))));

    // Les 2 mois de loyer echus ont ete generes au demarrage.
    TransactionRepository transactions;
    int loyers = 0;
    for (const TransactionPtr &t : transactions.trouverTous()) {
        loyers += t->libelle() == QStringLiteral("Loyer") ? 1 : 0;
    }
    QVERIFY2(loyers >= 2, qPrintable(QStringLiteral("%1 loyer(s) genere(s)").arg(loyers)));

    // Raccourcis Ctrl+1..9 : changent de page.
    QTest::keyClick(&fenetre, Qt::Key_2, Qt::ControlModifier);
    QTest::qWait(100);
    QCOMPARE(pile->currentIndex(), 1);

    fenetre.close();
    QTest::qWait(100);
    if (!m_dialoguesFermes.isEmpty()) {
        qInfo("Fenetres modales fermees automatiquement : %s",
              qPrintable(m_dialoguesFermes.join(QStringLiteral(" | "))));
    }
}

void TestInterface::themesEtTailles()
{
    MainWindow fenetre;
    fenetre.show();
    QVERIFY(QTest::qWaitForWindowExposed(&fenetre));
    auto *navigation = fenetre.findChild<QListWidget *>();
    QVERIFY(navigation);

    for (const Theme theme : {Theme::Sombre, Theme::Clair}) {
        ThemeManager::instance().appliquer(theme);
        for (const QSize taille : {QSize(800, 600), QSize(1920, 1080), QSize(1024, 640)}) {
            fenetre.resize(taille);
            for (int i = 0; i < navigation->count(); ++i) {
                navigation->setCurrentRow(i);
                QTest::qWait(40);
            }
        }
    }
    QVERIFY(fenetre.isVisible());

    // La fenetre doit tenir sur un ecran de portable courant (1366 x 768).
    fenetre.resize(1024, 640);
    QTest::qWait(50);
    qInfo("Taille minimale : %dx%d, taille obtenue pour 1024x640 : %dx%d",
          fenetre.minimumSizeHint().width(), fenetre.minimumSizeHint().height(),
          fenetre.width(), fenetre.height());
    QVERIFY(fenetre.width() <= 1366 && fenetre.height() <= 768);
    fenetre.close();
}

QTEST_MAIN(TestInterface)
#include "tst_interface.moc"
