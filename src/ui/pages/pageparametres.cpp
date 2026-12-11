#include "ui/pages/pageparametres.h"

#include "core/cashfloodexception.h"
#include "data/databasemanager.h"
#include "export/constructeurrapport.h"
#include "export/rapportpdf.h"
#include "services/convertisseurdevises.h"
#include "services/sauvegardeservice.h"
#include "services/transactionservice.h"
#include "ui/dialogs/dialoguedevises.h"
#include "ui/dialogs/dialoguecodepin.h"
#include "ui/dialogs/dialogueverrouillage.h"
#include "ui/theme/thememanager.h"

#include <QApplication>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

namespace {
/** @brief Bouton mis en avant (vert Neon) par la feuille de style. */
QPushButton *boutonPrincipal(const QString &texte, const QString &nom, QWidget *parent)
{
    auto *bouton = new QPushButton(texte, parent);
    bouton->setObjectName(nom);
    bouton->setProperty("role", QStringLiteral("principal"));
    return bouton;
}

/** @brief Texte explicatif d'un groupe, sur plusieurs lignes. */
QLabel *explication(const QString &texte, QWidget *parent)
{
    auto *etiquette = new QLabel(texte, parent);
    etiquette->setWordWrap(true);
    return etiquette;
}

/** @brief Dernier dossier utilise pour une cle donnee, sinon « Documents ». */
QString dossierMemorise(const QString &cle)
{
    return QSettings()
        .value(cle, QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .toString();
}

/** @brief Curseur d'attente pendant une operation longue, retabli quoi qu'il arrive. */
class CurseurAttente
{
public:
    CurseurAttente() { QApplication::setOverrideCursor(Qt::WaitCursor); }
    ~CurseurAttente() { QApplication::restoreOverrideCursor(); }
    CurseurAttente(const CurseurAttente &) = delete;
    CurseurAttente &operator=(const CurseurAttente &) = delete;
};
} // namespace

PageParametres::PageParametres(const ConstructeurRapport *constructeur,
                               SauvegardeService *sauvegardes, ConvertisseurDevises *devises,
                               const TransactionService *transactions, QWidget *parent)
    : PageBase(parent)
    , m_constructeur(constructeur)
    , m_sauvegardes(sauvegardes)
    , m_theme(nullptr)
    , m_moisRapport(nullptr)
    , m_derniereSauvegarde(nullptr)
    , m_devises(devises)
    , m_transactions(transactions)
    , m_deviseAffichage(nullptr)
    , m_patrimoine(nullptr)
    , m_patrimoineConverti(nullptr)
    , m_etatPin(nullptr)
    , m_boutonPin(nullptr)
    , m_boutonRetirerPin(nullptr)
{
    // Deux colonnes dans une zone defilante : la page reste lisible sur un petit ecran.
    auto *contenu = new QWidget(this);
    m_grille = new QGridLayout(contenu);
    m_grille->setContentsMargins(0, 0, 6, 0);
    m_grille->setHorizontalSpacing(16);
    m_grille->setVerticalSpacing(4);
    m_groupes = {construireGroupeRapport(), construireGroupeSauvegarde(),
                 construireGroupeApparence(), construireGroupeDevises(),
                 construireGroupeSecurite(), construireGroupeRaccourcis()};
    auto *apropos = new QLabel(
        tr("<b>Ca$hfl00d</b> — gestion de finances personnelles<br>"
           "C++ / Qt %1, base SQLite intégrée").arg(QString::fromLatin1(qVersion())),
        contenu);
    m_groupesLargeur = {construireGroupeReinitialisation(), apropos};
    disposerGroupes(2);

    auto *defilement = new QScrollArea(this);
    defilement->setObjectName(QStringLiteral("defilementParametres"));
    defilement->setFrameShape(QFrame::NoFrame);
    defilement->setWidgetResizable(true);
    defilement->setWidget(contenu);

    auto *disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->addWidget(defilement);

    afficherDerniereSauvegarde();
    afficherEtatCodePin();
    afficherPatrimoine();
}

void PageParametres::resizeEvent(QResizeEvent *evenement)
{
    PageBase::resizeEvent(evenement);
    // En dessous de cette largeur, deux colonnes ecrasent les boutons et les listes.
    disposerGroupes(width() >= 820 ? 2 : 1);
}

void PageParametres::disposerGroupes(int colonnes)
{
    if (!m_grille || colonnes == m_colonnes) {
        return;
    }
    m_colonnes = colonnes;
    for (QWidget *groupe : m_groupes + m_groupesLargeur) {
        m_grille->removeWidget(groupe);
    }
    int ligne = 0;
    for (int i = 0; i < m_groupes.size(); ++i) {
        m_grille->addWidget(m_groupes.at(i), ligne, i % colonnes);
        if (i % colonnes == colonnes - 1) {
            ++ligne;
        }
    }
    ligne += (m_groupes.size() % colonnes) ? 1 : 0;
    for (QWidget *groupe : m_groupesLargeur) {
        m_grille->addWidget(groupe, ligne++, 0, 1, colonnes);
    }
    for (int ligneVide = 0; ligneVide <= ligne + m_groupes.size(); ++ligneVide) {
        m_grille->setRowStretch(ligneVide, 0);
    }
    m_grille->setRowStretch(ligne, 1);
    m_grille->setColumnStretch(0, 1);
    m_grille->setColumnStretch(1, colonnes == 2 ? 1 : 0);
}

QWidget *PageParametres::construireGroupeDevises()
{
    auto *groupe = new QGroupBox(tr("Devises"), this);
    groupe->setObjectName(QStringLiteral("groupeDevises"));
    m_patrimoine = new QLabel(groupe);
    m_patrimoineConverti = new QLabel(groupe);
    QFont police = m_patrimoineConverti->font();
    police.setPointSize(police.pointSize() + 4);
    police.setBold(true);
    m_patrimoineConverti->setFont(police);
    m_patrimoineConverti->setWordWrap(true);

    m_deviseAffichage = DialogueDevises::creerListeDevises(groupe);
    const QString choix = QSettings().value(QStringLiteral("devises/affichage"),
                                            QStringLiteral("EUR")).toString();
    m_deviseAffichage->setCurrentIndex(qMax(0, m_deviseAffichage->findData(choix)));
    connect(m_deviseAffichage,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
            [this](int) {
                QSettings().setValue(QStringLiteral("devises/affichage"),
                                     m_deviseAffichage->currentData().toString());
                afficherPatrimoine();
            });

    auto *convertisseur = new QPushButton(tr("Convertisseur et taux…"), groupe);
    convertisseur->setObjectName(QStringLiteral("boutonDevises"));
    connect(convertisseur, &QPushButton::clicked, this, [this] {
        if (!m_devises) {
            return;
        }
        DialogueDevises dialogue(m_devises, this);
        dialogue.exec();
        afficherPatrimoine();
    });

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Afficher aussi en"), m_deviseAffichage);
    auto *disposition = new QVBoxLayout(groupe);
    disposition->addWidget(m_patrimoine);
    disposition->addWidget(m_patrimoineConverti);
    disposition->addLayout(formulaire);
    disposition->addWidget(convertisseur, 0, Qt::AlignLeft);
    return groupe;
}

void PageParametres::afficherPatrimoine()
{
    if (!m_transactions || !m_devises || !m_patrimoine) {
        return;
    }
    try {
        const qint64 total = m_transactions->soldeTotal();
        m_patrimoine->setText(tr("Patrimoine total : %1")
                                  .arg(ConvertisseurDevises::formater(total, Devise::reference())));
        const QString code = m_deviseAffichage->currentData().toString();
        m_patrimoineConverti->setText(
            QStringLiteral("≈ %1").arg(ConvertisseurDevises::formater(
                m_devises->convertir(static_cast<double>(total), Devise::reference(), code), code)));
    } catch (const CashfloodException &exception) {
        m_patrimoineConverti->setText(QString::fromStdString(exception.what()));
    }
}

QWidget *PageParametres::construireGroupeSecurite()
{
    auto *groupe = new QGroupBox(tr("Sécurité"), this);
    groupe->setObjectName(QStringLiteral("groupeSecurite"));
    m_etatPin = explication(QString(), groupe);
    // Bouton secondaire : un seul bouton Neon par page (le rapport PDF).
    m_boutonPin = new QPushButton(groupe);
    m_boutonPin->setObjectName(QStringLiteral("boutonCodePin"));
    m_boutonRetirerPin = new QPushButton(tr("Désactiver"), groupe);
    connect(m_boutonPin, &QPushButton::clicked, this, &PageParametres::changerCodePin);
    connect(m_boutonRetirerPin, &QPushButton::clicked, this, &PageParametres::desactiverCodePin);

    auto *ligne = new QHBoxLayout();
    ligne->addWidget(m_boutonPin);
    ligne->addWidget(m_boutonRetirerPin);
    ligne->addStretch();

    auto *disposition = new QVBoxLayout(groupe);
    disposition->addWidget(m_etatPin);
    disposition->addLayout(ligne);
    disposition->addStretch();
    return groupe;
}

void PageParametres::afficherEtatCodePin()
{
    const bool actif = m_pins.estActive();
    m_etatPin->setText(actif ? tr("Un code PIN est demandé à chaque ouverture de l'application.")
                             : tr("Aucun code PIN : l'application s'ouvre directement. "
                                  "Protégez vos comptes si l'ordinateur est partagé."));
    m_boutonPin->setText(actif ? tr("Changer le code…") : tr("Définir un code PIN…"));
    m_boutonRetirerPin->setVisible(actif);
}

bool PageParametres::confirmerCodeActuel()
{
    if (!m_pins.estActive()) {
        return true;
    }
    DialogueVerrouillage confirmation(&m_pins, DialogueVerrouillage::Mode::Confirmation, this);
    return confirmation.exec() == QDialog::Accepted;
}

void PageParametres::changerCodePin()
{
    if (!confirmerCodeActuel()) {
        return;
    }
    DialogueCodePin dialogue(this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }
    try {
        m_pins.definir(dialogue.code());
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Code PIN"), QString::fromStdString(exception.what()));
        return;
    }
    afficherEtatCodePin();
    QMessageBox::information(this, tr("Code PIN enregistré"),
                             tr("Le code sera demandé à la prochaine ouverture de Ca$hfl00d."));
}

void PageParametres::desactiverCodePin()
{
    if (!confirmerCodeActuel()) {
        return;
    }
    m_pins.desactiver();
    afficherEtatCodePin();
}

QWidget *PageParametres::construireGroupeRapport()
{
    auto *groupe = new QGroupBox(tr("Rapport mensuel"), this);
    groupe->setObjectName(QStringLiteral("groupeRapport"));

    m_moisRapport = new QDateEdit(QDate::currentDate(), groupe);
    m_moisRapport->setLocale(QLocale(QLocale::French));
    m_moisRapport->setDisplayFormat(QStringLiteral("MMMM yyyy"));
    m_moisRapport->setMaximumDate(QDate::currentDate().addMonths(12));
    m_moisRapport->setToolTip(tr("Choisissez le mois avec les flèches ou la molette"));

    auto *bouton = boutonPrincipal(tr("Générer le PDF"), QStringLiteral("boutonRapport"), groupe);
    bouton->setToolTip(tr("Ctrl+P"));
    connect(bouton, &QPushButton::clicked, this, &PageParametres::genererRapport);

    auto *ligne = new QHBoxLayout();
    ligne->addWidget(m_moisRapport, 1);
    ligne->addWidget(bouton);

    auto *disposition = new QVBoxLayout(groupe);
    disposition->addWidget(explication(
        tr("Un bilan PDF prêt à imprimer : revenus, dépenses et solde comparés au mois "
           "précédent, dépenses par catégorie, budgets, soldes et détail des opérations."),
        groupe));
    disposition->addLayout(ligne);
    return groupe;
}

QWidget *PageParametres::construireGroupeSauvegarde()
{
    auto *groupe = new QGroupBox(tr("Sauvegarde et restauration"), this);
    groupe->setObjectName(QStringLiteral("groupeSauvegarde"));

    m_derniereSauvegarde = new QLabel(groupe);
    m_derniereSauvegarde->setObjectName(QStringLiteral("detailIndicateur"));

    auto *sauvegarde = new QPushButton(tr("Sauvegarder…"), groupe);
    sauvegarde->setObjectName(QStringLiteral("boutonSauvegarde"));
    sauvegarde->setToolTip(tr("Ctrl+S"));
    auto *restauration = new QPushButton(tr("Restaurer…"), groupe);
    restauration->setObjectName(QStringLiteral("boutonRestauration"));
    connect(sauvegarde, &QPushButton::clicked, this, &PageParametres::sauvegarder);
    connect(restauration, &QPushButton::clicked, this, &PageParametres::restaurer);

    auto *ligne = new QHBoxLayout();
    ligne->addWidget(sauvegarde);
    ligne->addWidget(restauration);
    ligne->addStretch();

    auto *disposition = new QVBoxLayout(groupe);
    disposition->addWidget(explication(
        tr("Copiez toutes vos données dans un fichier pour les mettre à l'abri, "
           "ou retrouvez-les sur un autre ordinateur."),
        groupe));
    disposition->addWidget(m_derniereSauvegarde);
    disposition->addLayout(ligne);
    return groupe;
}

QWidget *PageParametres::construireGroupeApparence()
{
    // Apparence : deux themes, tous deux aux couleurs de marque de Qt.
    auto *groupe = new QGroupBox(tr("Apparence et aide"), this);
    groupe->setObjectName(QStringLiteral("groupeApparence"));
    m_theme = new QComboBox(groupe);
    m_theme->addItem(tr("Clair"));
    m_theme->addItem(tr("Sombre"));
    m_theme->setCurrentIndex(ThemeManager::instance().themeCourant() == Theme::Sombre ? 1 : 0);
    connect(m_theme, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, &PageParametres::changerTheme);

    auto *boutonVisite = new QPushButton(tr("Revoir la visite guidée"), groupe);
    connect(boutonVisite, &QPushButton::clicked, this, &PageParametres::visiteDemandee);

    auto *disposition = new QFormLayout(groupe);
    disposition->addRow(tr("Thème"), m_theme);
    disposition->addRow(QString(), boutonVisite);
    return groupe;
}

QWidget *PageParametres::construireGroupeRaccourcis()
{
    // Aide-memoire des raccourcis clavier (installes par MainWindow).
    auto *groupe = new QGroupBox(tr("Raccourcis clavier"), this);
    auto *raccourcis = new QLabel(
        tr("<table cellspacing='4' cellpadding='2'>"
           "<tr><td style='padding-right:16px'><b>Ctrl+1 … Ctrl+9</b></td><td>Aller à une page</td></tr>"
           "<tr><td><b>Ctrl+N</b></td><td>Ajouter sur la page affichée</td></tr>"
           "<tr><td><b>Ctrl+F</b></td><td>Filtrer les transactions</td></tr>"
           "<tr><td><b>Ctrl+E / Ctrl+I</b></td><td>Exporter / importer des transactions</td></tr>"
           "<tr><td><b>Ctrl+P</b></td><td>Rapport PDF du mois</td></tr>"
           "<tr><td><b>Ctrl+S</b></td><td>Sauvegarder les données</td></tr>"
           "<tr><td><b>F1</b></td><td>Visite guidée</td></tr></table>"),
        groupe);
    raccourcis->setTextFormat(Qt::RichText);
    auto *disposition = new QVBoxLayout(groupe);
    disposition->addWidget(raccourcis);
    disposition->addStretch();
    return groupe;
}

QWidget *PageParametres::construireGroupeReinitialisation()
{
    auto *groupe = new QGroupBox(tr("Réinitialisation"), this);
    auto *bouton = new QPushButton(tr("Réinitialiser toutes les données"), groupe);
    bouton->setObjectName(QStringLiteral("boutonDanger"));
    connect(bouton, &QPushButton::clicked, this, &PageParametres::reinitialiser);

    auto *disposition = new QHBoxLayout(groupe);
    disposition->addWidget(explication(
        tr("Supprime tous les comptes, transactions, catégories, budgets, virements, "
           "opérations récurrentes, objectifs, titres suivis et taux de change, puis recrée "
           "les catégories par défaut. Pensez à sauvegarder avant : c'est irréversible."),
        groupe), 1);
    disposition->addWidget(bouton, 0, Qt::AlignVCenter);
    return groupe;
}

QString PageParametres::titre() const
{
    return tr("Paramètres");
}

void PageParametres::rafraichir()
{
    afficherDerniereSauvegarde();
    afficherPatrimoine();
}

void PageParametres::afficherDerniereSauvegarde()
{
    const QDateTime derniere =
        QSettings().value(QStringLiteral("sauvegarde/derniere")).toDateTime();
    m_derniereSauvegarde->setText(
        derniere.isValid()
            ? tr("Dernière sauvegarde : le %1 à %2")
                  .arg(derniere.toString(QStringLiteral("dd/MM/yyyy")),
                       derniere.toString(QStringLiteral("HH:mm")))
            : tr("Aucune sauvegarde pour l'instant."));
}

void PageParametres::changerTheme(int index)
{
    ThemeManager::instance().appliquer(index == 1 ? Theme::Sombre : Theme::Clair);
}

void PageParametres::genererRapport()
{
    if (!m_constructeur) {
        return;
    }
    const QDate mois = m_moisRapport->date();
    const QString nomFichier = QStringLiteral("Cashflood_rapport_%1.pdf")
                                   .arg(mois.toString(QStringLiteral("yyyy-MM")));
    QString chemin = QFileDialog::getSaveFileName(
        this, tr("Enregistrer le rapport"),
        QDir(dossierMemorise(QStringLiteral("rapport/dossier"))).filePath(nomFichier),
        tr("Document PDF (*.pdf)"));
    if (chemin.isEmpty()) {
        return;
    }
    if (!chemin.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) {
        chemin += QStringLiteral(".pdf");
    }

    QString titreMois;
    try {
        CurseurAttente attente;
        const RapportMensuel rapport = m_constructeur->construire(mois);
        titreMois = rapport.titre();
        RapportPdf().ecrire(rapport, chemin);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Rapport impossible"),
                             QString::fromStdString(exception.what()));
        return;
    }
    QSettings().setValue(QStringLiteral("rapport/dossier"), QFileInfo(chemin).absolutePath());

    QMessageBox boite(QMessageBox::Information, tr("Rapport généré"),
                      tr("Le rapport de %1 a été enregistré :\n%2")
                          .arg(titreMois, QDir::toNativeSeparators(chemin)),
                      QMessageBox::NoButton, this);
    QPushButton *ouvrir = boite.addButton(tr("Ouvrir le PDF"), QMessageBox::AcceptRole);
    boite.addButton(tr("Fermer"), QMessageBox::RejectRole);
    boite.setDefaultButton(ouvrir);
    boite.exec();
    if (boite.clickedButton() == ouvrir) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(chemin));
    }
}

void PageParametres::sauvegarder()
{
    if (!m_sauvegardes) {
        return;
    }
    QString chemin = QFileDialog::getSaveFileName(
        this, tr("Sauvegarder les données"),
        QDir(dossierMemorise(QStringLiteral("sauvegarde/dossier")))
            .filePath(SauvegardeService::nomPropose()),
        tr("Sauvegarde Cashflood (*.db)"));
    if (chemin.isEmpty()) {
        return;
    }
    if (!chemin.endsWith(QStringLiteral(".db"), Qt::CaseInsensitive)) {
        chemin += QStringLiteral(".db");
    }

    try {
        CurseurAttente attente;
        m_sauvegardes->sauvegarder(chemin);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Sauvegarde impossible"),
                             QString::fromStdString(exception.what()));
        return;
    }
    QSettings reglages;
    reglages.setValue(QStringLiteral("sauvegarde/dossier"), QFileInfo(chemin).absolutePath());
    reglages.setValue(QStringLiteral("sauvegarde/derniere"), QDateTime::currentDateTime());
    afficherDerniereSauvegarde();
    QMessageBox::information(this, tr("Sauvegarde terminée"),
                             tr("Vos données ont été sauvegardées dans :\n%1")
                                 .arg(QDir::toNativeSeparators(chemin)));
}

void PageParametres::restaurer()
{
    if (!m_sauvegardes) {
        return;
    }
    const QString chemin = QFileDialog::getOpenFileName(
        this, tr("Restaurer une sauvegarde"),
        dossierMemorise(QStringLiteral("sauvegarde/dossier")),
        tr("Sauvegarde Cashflood (*.db);;Tous les fichiers (*)"));
    if (chemin.isEmpty()) {
        return;
    }
    const auto reponse = QMessageBox::warning(
        this, tr("Restaurer cette sauvegarde ?"),
        tr("Toutes vos données actuelles vont être remplacées par celles de « %1 ».\n"
           "Une copie de sécurité de vos données actuelles sera conservée.\n\nContinuer ?")
            .arg(QFileInfo(chemin).fileName()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reponse != QMessageBox::Yes) {
        return;
    }

    try {
        CurseurAttente attente;
        m_sauvegardes->restaurer(chemin);
    } catch (const CashfloodException &exception) {
        if (!DatabaseManager::instance().estOuverte()) {
            // Cas extreme : la base n'a pas pu etre rouverte apres l'echec.
            QMessageBox::critical(this, tr("Restauration impossible"),
                                  tr("%1\n\nLa base n'a pas pu être rouverte. Fermez puis relancez "
                                     "Ca$hfl00d ; une copie de sécurité de vos données se trouve "
                                     "à côté du fichier de la base.")
                                      .arg(QString::fromStdString(exception.what())));
            return;
        }
        QMessageBox::warning(this, tr("Restauration impossible"),
                             tr("%1\n\nVos données actuelles n'ont pas été modifiées.")
                                 .arg(QString::fromStdString(exception.what())));
        return;
    }

    emit donneesReinitialisees();
    QMessageBox::information(this, tr("Restauration terminée"),
                             tr("Vos données ont été restaurées.\n\n"
                                "Copie de sécurité des données précédentes :\n%1")
                                 .arg(QDir::toNativeSeparators(m_sauvegardes->copieSecurite())));
}

void PageParametres::reinitialiser()
{
    const auto premiere = QMessageBox::warning(
        this, tr("Réinitialiser les données"),
        tr("Toutes vos données vont être supprimées définitivement.\nContinuer ?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (premiere != QMessageBox::Yes) {
        return;
    }

    const auto seconde = QMessageBox::critical(
        this, tr("Confirmation finale"),
        tr("Dernière confirmation : cette action ne peut pas être annulée.\n"
           "Réinitialiser maintenant ?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (seconde != QMessageBox::Yes) {
        return;
    }

    try {
        DatabaseManager::instance().reinitialiserDonnees();
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Réinitialisation impossible"),
                             QString::fromStdString(exception.what()));
        return;
    }

    emit donneesReinitialisees();
    QMessageBox::information(this, tr("Réinitialisation terminée"),
                             tr("Les données ont été réinitialisées."));
}
