#include "ui/pages/pagetransactions.h"

#include "models/compte.h"
#include "models/transaction.h"
#include "models/transactionfactory.h"
#include "models/categorie.h"
#include "core/cashfloodexception.h"
#include "export/exporterfactory.h"
#include "export/importeurcsv.h"
#include "services/categorieservice.h"
#include "services/compteservice.h"
#include "services/transactionservice.h"
#include "ui/dialogs/dialoguetransaction.h"
#include "ui/widgets/messagetablevide.h"
#include "ui/widgets/panneaurecherche.h"
#include "ui/theme/thememanager.h"

#include <QAbstractItemView>
#include <QFileDialog>
#include <QFileInfo>
#include <QStandardPaths>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

PageTransactions::PageTransactions(CompteService *comptes,
                                   TransactionService *transactions,
                                   CategorieService *categories,
                                   QWidget *parent)
    : PageBase(parent)
    , m_comptes(comptes)
    , m_transactions(transactions)
    , m_categories(categories)
    , m_recherche(new PanneauRecherche(this))
    , m_messageFiltre(new QLabel(this))
    , m_table(new QTableWidget(this))
    , m_boutonAjouter(new QPushButton(tr("Ajouter"), this))
    , m_boutonModifier(new QPushButton(tr("Modifier"), this))
    , m_boutonSupprimer(new QPushButton(tr("Supprimer"), this))
{
    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({tr("Date"), tr("Libellé"), tr("Compte"),
                                        tr("Catégorie"), tr("Type"), tr("Montant")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);

    // Les filtres restent replies tant qu'on ne les demande pas : la liste garde la place.
    m_boutonFiltres = new QPushButton(tr("Filtres"), this);
    m_boutonFiltres->setObjectName(QStringLiteral("boutonFiltres"));
    m_boutonFiltres->setCheckable(true);
    m_recherche->setVisible(false);
    connect(m_boutonFiltres, &QPushButton::toggled, m_recherche, &QWidget::setVisible);

    m_boutonExporter = new QPushButton(tr("Exporter"), this);
    m_boutonImporter = new QPushButton(tr("Importer"), this);
    m_boutonExporter->setObjectName(QStringLiteral("boutonExporter"));
    m_boutonImporter->setObjectName(QStringLiteral("boutonImporter"));
    m_boutonExporter->setToolTip(tr("Exporter en CSV, JSON ou XML (Ctrl+E)"));
    m_boutonImporter->setToolTip(tr("Importer un fichier CSV (Ctrl+I)"));
    m_boutonFiltres->setToolTip(tr("Afficher les filtres de recherche (Ctrl+F)"));
    connect(m_boutonExporter, &QPushButton::clicked, this, &PageTransactions::exporterTransactions);
    connect(m_boutonImporter, &QPushButton::clicked, this, &PageTransactions::importerTransactions);

    QHBoxLayout *barre = new QHBoxLayout;
    barre->addWidget(m_boutonAjouter);
    barre->addWidget(m_boutonFiltres);
    barre->addWidget(m_boutonImporter);
    barre->addWidget(m_boutonExporter);
    barre->addStretch();
    barre->addWidget(m_boutonModifier);
    barre->addWidget(m_boutonSupprimer);

    QVBoxLayout *principal = new QVBoxLayout(this);
    principal->setContentsMargins(0, 0, 0, 0);
    principal->addLayout(barre);
    principal->addWidget(m_recherche);
    principal->addWidget(m_messageFiltre);
    principal->addWidget(m_table);

    MessageTableVide::installer(m_table, QString());
    m_messageFiltre->setObjectName(QStringLiteral("messageErreur"));
    m_messageFiltre->hide();

    connect(m_boutonAjouter, &QPushButton::clicked,
            this, &PageTransactions::ajouterTransaction);
    connect(m_boutonModifier, &QPushButton::clicked,
            this, &PageTransactions::modifierTransaction);
    connect(m_boutonSupprimer, &QPushButton::clicked,
            this, &PageTransactions::supprimerTransaction);
    connect(m_table, &QTableWidget::itemSelectionChanged,
            this, &PageTransactions::mettreAJourBoutons);
    connect(m_recherche, &PanneauRecherche::filtreChanged,
            this, &PageTransactions::appliquerFiltre);

    rafraichir();
}

QString PageTransactions::titre() const
{
    return tr("Transactions");
}

void PageTransactions::rafraichir()
{
    // Listes du panneau de recherche : signaux bloques pour ne pas relancer
    // la recherche pendant le remplissage.
    QVector<QPair<int, QString>> comptes;
    for (const ComptePtr &compte : m_comptes->comptes()) {
        comptes.append(qMakePair(compte->id(), compte->nom()));
    }
    QVector<QPair<int, QString>> categories;
    for (const std::shared_ptr<Categorie> &categorie : m_categories->categories()) {
        categories.append(qMakePair(categorie->id(), categorie->nom()));
    }
    m_recherche->blockSignals(true);
    m_recherche->setComptes(comptes);
    m_recherche->setCategories(categories);
    m_recherche->blockSignals(false);
    m_filtre = m_recherche->filtre();

    remplirTable();
}

void PageTransactions::appliquerFiltre(const FiltreTransaction &filtre)
{
    QString erreur;
    if (!filtre.estCoherent(&erreur)) {
        m_messageFiltre->setText(erreur);
        m_messageFiltre->show();
        return;
    }
    m_messageFiltre->hide();
    m_filtre = filtre;
    remplirTable();
}

void PageTransactions::exporterTransactions()
{
    // Lignes a plat, avec les noms de compte et de categorie (fichier lisible et reimportable).
    QVector<LigneExport> lignes;
    try {
        QHash<int, QString> nomsComptes;
        for (const ComptePtr &compte : m_comptes->comptes()) {
            nomsComptes.insert(compte->id(), compte->nom());
        }
        QHash<int, QString> nomsCategories;
        for (const std::shared_ptr<Categorie> &categorie : m_categories->categories()) {
            nomsCategories.insert(categorie->id(), categorie->nom());
        }
        for (const TransactionPtr &transaction : m_transactions->transactions()) {
            if (!m_filtre.estVide() && !m_filtre.correspond(*transaction)) {
                continue;   // on exporte ce que l'utilisateur voit
            }
            LigneExport ligne;
            ligne.date = transaction->date();
            ligne.libelle = transaction->libelle();
            ligne.compte = nomsComptes.value(transaction->compteId());
            ligne.categorie = nomsCategories.value(transaction->categorieId());
            ligne.type = transaction->type();
            ligne.montant = transaction->montant();
            lignes.append(ligne);
        }
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Export impossible"), QString::fromStdString(exception.what()));
        return;
    }
    if (lignes.isEmpty()) {
        QMessageBox::information(this, tr("Exporter"), tr("Aucune transaction à exporter."));
        return;
    }

    QString filtreChoisi;
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString chemin = QFileDialog::getSaveFileName(
        this, tr("Exporter les transactions"),
        dossier + QStringLiteral("/cashflood-transactions.csv"),
        ExporterFactory::filtresFichiers(), &filtreChoisi);
    if (chemin.isEmpty()) {
        return;
    }

    // Le format suit l'extension du fichier, ou a defaut le filtre choisi.
    QString extension = QFileInfo(chemin).suffix();
    if (ExporterFactory::creer(extension) == nullptr) {
        extension = filtreChoisi.section(QStringLiteral("*."), 1).section(QLatin1Char(')'), 0, 0);
    }
    const std::unique_ptr<IExporter> exporteur = ExporterFactory::creer(extension);
    if (!exporteur) {
        QMessageBox::warning(this, tr("Exporter"), tr("Format de fichier non reconnu."));
        return;
    }
    try {
        exporteur->exporter(lignes, chemin);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Export impossible"), QString::fromStdString(exception.what()));
        return;
    }
    QMessageBox::information(this, tr("Export terminé"),
                             tr("%n transaction(s) exportée(s) au format %1.", "", lignes.size())
                                 .arg(exporteur->nom()));
}

void PageTransactions::importerTransactions()
{
    const QString chemin = QFileDialog::getOpenFileName(
        this, tr("Importer des transactions"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
        tr("CSV (*.csv)"));
    if (chemin.isEmpty()) {
        return;
    }

    QHash<QString, int> comptes;
    QHash<QString, int> categories;
    // Un meme nom peut exister en revenu et en depense : on choisit, ligne par
    // ligne, la categorie dont la nature correspond au type de la transaction.
    QHash<QString, int> categoriesRevenu;
    QHash<QString, int> categoriesDepense;
    try {
        for (const ComptePtr &compte : m_comptes->comptes()) {
            comptes.insert(compte->nom().toLower(), compte->id());
        }
        for (const std::shared_ptr<Categorie> &categorie : m_categories->categories()) {
            categories.insert(categorie->nom().toLower(), categorie->id());
            (categorie->nature() == NatureCategorie::Revenu ? categoriesRevenu : categoriesDepense)
                .insert(categorie->nom().toLower(), categorie->id());
        }
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Import impossible"), QString::fromStdString(exception.what()));
        return;
    }

    ImporteurCsv importeur(comptes, categories);
    try {
        if (!importeur.lire(chemin)) {
            const QStringList erreurs = importeur.erreurs();
            QString details = erreurs.mid(0, 8).join(QLatin1Char('\n'));
            if (erreurs.size() > 8) {
                details += tr("\n... et %1 autre(s) erreur(s).").arg(erreurs.size() - 8);
            }
            QMessageBox::warning(this, tr("Import refusé"),
                                 tr("Le fichier contient des erreurs : rien n'a été importé.\n\n%1")
                                     .arg(details));
            return;
        }
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Import impossible"), QString::fromStdString(exception.what()));
        return;
    }

    // Tout ou rien, comme la validation du fichier : le service enregistre l'ensemble
    // dans une seule transaction SQL.
    QVector<TransactionPtr> aImporter;
    for (const LigneExport &ligne : importeur.lignes()) {
        const QHash<QString, int> &memeNature =
            ligne.type == TypeTransaction::Revenu ? categoriesRevenu : categoriesDepense;
        const int categorie =
            memeNature.value(ligne.categorie.toLower(), importeur.idCategorie(ligne.categorie));
        aImporter.append(TransactionFactory::creer(ligne.type, 0, importeur.idCompte(ligne.compte),
                                                   categorie, ligne.montant, ligne.date,
                                                   ligne.libelle));
    }
    QString erreur;
    if (!m_transactions->ajouterTout(aImporter, &erreur)) {
        QMessageBox::warning(this, tr("Import refusé"),
                             tr("%1\nRien n'a été importé.").arg(erreur));
        return;
    }
    const int importees = aImporter.size();
    rafraichir();
    emit transactionsModifiees();
    QMessageBox::information(this, tr("Import terminé"),
                             tr("%n transaction(s) importée(s).", "", importees));
}

void PageTransactions::remplirTable()
{
    const int selection = idSelectionne();

    QHash<int, QString> nomsCategories;
    for (const std::shared_ptr<Categorie> &categorie : m_categories->categories()) {
        nomsCategories.insert(categorie->id(), categorie->nom());
    }

    QVector<TransactionPtr> liste;
    const QVector<TransactionPtr> toutes = m_transactions->transactions();
    for (const TransactionPtr &transaction : toutes) {
        if (m_filtre.estVide() || m_filtre.correspond(*transaction)) {
            liste.append(transaction);
        }
    }
    m_table->setRowCount(liste.size());
    MessageTableVide::definirMessage(
        m_table, toutes.isEmpty()
                     ? tr("Aucune transaction pour l'instant.\nAjoutez une dépense ou un revenu "
                          "avec « Ajouter », ou reprenez un relevé avec « Importer ».")
                     : tr("Aucune transaction ne correspond aux filtres."));
    const QColor couleurRevenu = ThemeManager::instance().couleurRevenu();
    const QColor couleurDepense = ThemeManager::instance().couleurDanger();

    for (int ligne = 0; ligne < liste.size(); ++ligne) {
        const TransactionPtr &transaction = liste.at(ligne);

        QTableWidgetItem *itemDate =
            new QTableWidgetItem(transaction->date().toString(QStringLiteral("dd/MM/yyyy")));
        itemDate->setData(Qt::UserRole, transaction->id());
        m_table->setItem(ligne, 0, itemDate);

        m_table->setItem(ligne, 1, new QTableWidgetItem(transaction->libelle()));

        const ComptePtr compte = m_comptes->compte(transaction->compteId());
        m_table->setItem(ligne, 2,
                         new QTableWidgetItem(compte ? compte->nom() : tr("(supprimé)")));

        m_table->setItem(ligne, 3,
                         new QTableWidgetItem(nomsCategories.value(transaction->categorieId(),
                                                                   tr("(inconnue)"))));

        m_table->setItem(ligne, 4,
                         new QTableWidgetItem(transaction->libelleType()));

        // Le signe vient du polymorphisme : Revenu renvoie +montant,
        // Depense renvoie -montant. L'interface ne teste jamais le type.
        const qint64 impact = transaction->impactSur(transaction->compteId());

        QTableWidgetItem *itemMontant =
            new QTableWidgetItem(tr("%1 FCFA").arg(impact));
        itemMontant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        itemMontant->setForeground(impact < 0 ? couleurDepense : couleurRevenu);
        m_table->setItem(ligne, 5, itemMontant);
    }

    selectionnerId(selection);
    mettreAJourBoutons();
}

void PageTransactions::ajouterTransaction()
{
    const QVector<ComptePtr> comptes = m_comptes->comptes();
    if (comptes.isEmpty()) {
        QMessageBox::information(
            this,
            tr("Aucun compte"),
            tr("Ajoutez d'abord un compte avant de saisir une transaction."));
        return;
    }

    DialogueTransaction dialogue(comptes, this);
    dialogue.definirCategories(m_categories->categories());
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    const TransactionPtr nouvelle = TransactionFactory::creer(
        dialogue.type(), 0, dialogue.compteId(), dialogue.categorieId(),
        dialogue.montant(), dialogue.date(), dialogue.libelle());

    QString erreur;
    if (!m_transactions->ajouter(nouvelle, &erreur)) {
        QMessageBox::warning(this, tr("Ajout impossible"), erreur);
        return;
    }

    rafraichir();
    emit transactionsModifiees();
}

void PageTransactions::modifierTransaction()
{
    const int id = idSelectionne();
    TransactionPtr transaction = m_transactions->transaction(id);
    if (!transaction) {
        return;
    }

    DialogueTransaction dialogue(m_comptes->comptes(), this);
    dialogue.definirCategories(m_categories->categories());
    dialogue.charger(transaction);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    transaction->setCompteId(dialogue.compteId());
    transaction->setCategorieId(dialogue.categorieId());
    transaction->setMontant(dialogue.montant());
    transaction->setDate(dialogue.date());
    transaction->setLibelle(dialogue.libelle());

    QString erreur;
    if (!m_transactions->modifier(transaction, &erreur)) {
        QMessageBox::warning(this, tr("Modification impossible"), erreur);
        return;
    }

    rafraichir();
    emit transactionsModifiees();
}

void PageTransactions::supprimerTransaction()
{
    const int id = idSelectionne();
    const TransactionPtr transaction = m_transactions->transaction(id);
    if (!transaction) {
        return;
    }

    // Meme choix que pour les comptes : boutons en francais.
    QMessageBox boite(this);
    boite.setWindowTitle(tr("Supprimer la transaction"));
    boite.setIcon(QMessageBox::Question);
    boite.setText(tr("Supprimer definitivement \"%1\" du %2 ?")
                      .arg(transaction->libelle(),
                           transaction->date().toString(QStringLiteral("dd/MM/yyyy"))));

    QPushButton *oui = boite.addButton(tr("Oui"), QMessageBox::AcceptRole);
    QPushButton *non = boite.addButton(tr("Non"), QMessageBox::RejectRole);
    boite.setDefaultButton(non);
    boite.exec();

    if (boite.clickedButton() != oui) {
        return;
    }

    m_transactions->supprimer(id);
    rafraichir();
    emit transactionsModifiees();
}

void PageTransactions::mettreAJourBoutons()
{
    const bool actif = idSelectionne() > 0;

    m_boutonModifier->setEnabled(actif);
    m_boutonSupprimer->setEnabled(actif);
}

int PageTransactions::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0) {
        return 0;
    }

    QTableWidgetItem *item = m_table->item(ligne, 0);
    return item ? item->data(Qt::UserRole).toInt() : 0;
}

void PageTransactions::selectionnerId(int id)
{
    for (int ligne = 0; ligne < m_table->rowCount(); ++ligne) {
        QTableWidgetItem *item = m_table->item(ligne, 0);
        if (item && item->data(Qt::UserRole).toInt() == id) {
            m_table->selectRow(ligne);
            return;
        }
    }

    m_table->clearSelection();
}
