#include "ui/pages/pagebourse.h"

#include "bourse/analysetitre.h"
#include "bourse/bourseservice.h"
#include "bourse/conseillerinvestissement.h"
#include "bourse/importeurcours.h"
#include "bourse/telechargeurcours.h"
#include "core/cashfloodexception.h"
#include "services/recurrenceservice.h"
#include "ui/dialogs/dialogueinstrument.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/graphiqueprojection.h"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTabWidget>
#include <QVBoxLayout>

#include <cmath>

namespace {
enum Indicateur { DERNIER, UN_AN, RENDEMENT, VOLATILITE, CHUTE, TENDANCE };

QString pourcentage(double valeur, bool signe = true)
{
    if (std::isnan(valeur)) {
        return QStringLiteral("—");
    }
    const QString texte = QLocale(QLocale::French).toString(valeur * 100.0, 'f', 1);
    return (signe && valeur > 0 ? QStringLiteral("+") : QString()) + texte + QStringLiteral(" %");
}

QString fcfa(double montant)
{
    return QStringLiteral("%1 FCFA").arg(QLocale(QLocale::French).toString(montant, 'f', 0));
}

/** @brief Petite carte « titre / valeur » reutilisant le style des cartes de budget. */
QFrame *carte(const QString &titre, QLabel **valeur, QWidget *parent)
{
    auto *cadre = new QFrame(parent);
    cadre->setObjectName(QStringLiteral("carteBudget"));
    auto *etiquette = new QLabel(titre, cadre);
    etiquette->setObjectName(QStringLiteral("detailIndicateur"));
    *valeur = new QLabel(QStringLiteral("—"), cadre);
    QFont police = (*valeur)->font();
    police.setPointSize(police.pointSize() + 4);
    police.setBold(true);
    (*valeur)->setFont(police);
    auto *disposition = new QVBoxLayout(cadre);
    disposition->setContentsMargins(14, 10, 14, 10);
    disposition->setSpacing(2);
    disposition->addWidget(etiquette);
    disposition->addWidget(*valeur);
    return cadre;
}

/** @brief Curseur d'attente pendant un calcul, retabli quoi qu'il arrive. */
class CurseurAttente
{
public:
    CurseurAttente() { QApplication::setOverrideCursor(Qt::WaitCursor); }
    ~CurseurAttente() { QApplication::restoreOverrideCursor(); }
    CurseurAttente(const CurseurAttente &) = delete;
    CurseurAttente &operator=(const CurseurAttente &) = delete;
};
} // namespace

PageBourse::PageBourse(BourseService *bourse, RecurrenceService *recurrences, QWidget *parent)
    : PageBase(parent),
      m_bourse(bourse),
      m_recurrences(recurrences),
      m_telechargeur(new TelechargeurCours(this)),
      m_titres(new QListWidget(this)),
      m_boutonTelecharger(new QPushButton(tr("Télécharger"), this)),
      m_boutonImporter(new QPushButton(tr("Importer CSV…"), this)),
      m_boutonSupprimer(new QPushButton(tr("Supprimer"), this)),
      m_etat(new QLabel(this))
{
    auto *ajouter = new QPushButton(tr("Ajouter"), this);
    m_boutonTelecharger->setToolTip(tr("Historique quotidien depuis Stooq (internet nécessaire)"));
    m_boutonImporter->setToolTip(tr("Fichier CSV avec une colonne Date et une colonne de cours"));
    m_etat->setObjectName(QStringLiteral("detailIndicateur"));
    m_etat->setWordWrap(true);

    auto *barre = new QHBoxLayout();
    barre->addWidget(ajouter);
    barre->addWidget(m_boutonImporter);
    barre->addWidget(m_boutonTelecharger);
    barre->addStretch();
    barre->addWidget(m_boutonSupprimer);

    m_titres->setObjectName(QStringLiteral("listeTitres"));
    m_titres->setFixedWidth(210);

    auto *onglets = new QTabWidget(this);
    onglets->addTab(construireOngletAnalyse(), tr("Analyse et projection"));
    onglets->addTab(construireOngletPlan(), tr("Plan d'investissement"));

    auto *centre = new QHBoxLayout();
    centre->setSpacing(14);
    centre->addWidget(m_titres);
    centre->addWidget(onglets, 1);

    auto *avertissement = new QLabel(
        tr("Simulation pédagogique fondée sur l'historique des cours : ce n'est pas un conseil en "
           "investissement. Les performances passées ne préjugent pas des performances futures."),
        this);
    avertissement->setWordWrap(true);
    avertissement->setObjectName(QStringLiteral("detailIndicateur"));

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(0, 0, 0, 0);
    principal->addLayout(barre);
    principal->addWidget(m_etat);
    principal->addLayout(centre, 1);
    principal->addWidget(avertissement);

    connect(ajouter, &QPushButton::clicked, this, &PageBourse::ajouterTitre);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &PageBourse::supprimerTitre);
    connect(m_boutonImporter, &QPushButton::clicked, this, &PageBourse::importerCsv);
    connect(m_boutonTelecharger, &QPushButton::clicked, this, &PageBourse::telecharger);
    connect(m_titres, &QListWidget::currentRowChanged, this, [this](int) { afficherAnalyse(); });
    connect(m_horizon, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { afficherAnalyse(); });
    connect(m_telechargeur, &TelechargeurCours::termine, this, [this](const SerieCours &serie) {
        m_boutonTelecharger->setEnabled(true);
        // Le titre demande, et non celui selectionne entre-temps.
        enregistrerSerie(m_idTelechargement, serie, tr("téléchargés"));
    });
    connect(m_telechargeur, &TelechargeurCours::echec, this, [this](const QString &message) {
        m_boutonTelecharger->setEnabled(true);
        m_etat->clear();
        QMessageBox::warning(this, tr("Téléchargement impossible"), message);
    });
    // Le graphique reprend les couleurs du theme quand on passe en clair ou en sombre.
    connect(&ThemeManager::instance(), &ThemeManager::themeChange, m_graphique,
            [this] { m_graphique->update(); });

    rafraichir();
    proposerCapacite();
}

QWidget *PageBourse::construireOngletAnalyse()
{
    auto *onglet = new QWidget(this);
    auto *cartes = new QGridLayout();
    cartes->setSpacing(10);
    const QStringList titres{tr("Dernier cours"), tr("Sur un an"), tr("Rendement annuel moyen"),
                             tr("Volatilité annuelle"), tr("Pire chute"), tr("Tendance (MM 50/200)")};
    for (int i = 0; i < titres.size(); ++i) {
        cartes->addWidget(carte(titres.at(i), &m_valeurs[i], onglet), i / 3, i % 3);
    }

    m_horizon = new QComboBox(onglet);
    for (int annees : {1, 3, 5, 10}) {
        m_horizon->addItem(annees == 1 ? tr("1 an") : tr("%1 ans").arg(annees), annees);
    }
    m_horizon->setCurrentIndex(2);
    m_graphique = new GraphiqueProjection(onglet);
    m_fiabilite = new QLabel(onglet);
    m_fiabilite->setWordWrap(true);

    auto *ligneHorizon = new QHBoxLayout();
    ligneHorizon->addWidget(new QLabel(tr("Projection sur"), onglet));
    ligneHorizon->addWidget(m_horizon);
    ligneHorizon->addStretch();

    auto *disposition = new QVBoxLayout(onglet);
    disposition->addLayout(cartes);
    disposition->addLayout(ligneHorizon);
    disposition->addWidget(m_graphique, 1);
    disposition->addWidget(m_fiabilite);
    return onglet;
}

QWidget *PageBourse::construireOngletPlan()
{
    auto *onglet = new QWidget(this);
    m_horizonPlan = new QSpinBox(onglet);
    m_horizonPlan->setRange(1, 40);
    m_horizonPlan->setValue(10);
    m_horizonPlan->setSuffix(tr(" ans"));
    m_reaction = new QComboBox(onglet);
    m_reaction->addItem(tr("Je vends pour limiter la perte"),
                        static_cast<int>(ProfilInvestisseur::Reaction::Vendre));
    m_reaction->addItem(tr("J'attends que ça remonte"),
                        static_cast<int>(ProfilInvestisseur::Reaction::Attendre));
    m_reaction->addItem(tr("J'en profite pour racheter"),
                        static_cast<int>(ProfilInvestisseur::Reaction::Racheter));
    m_reaction->setCurrentIndex(1);
    m_fondsUrgence = new QComboBox(onglet);
    m_fondsUrgence->addItem(tr("Non, pas encore"), false);
    m_fondsUrgence->addItem(tr("Oui, au moins 3 mois de dépenses"), true);
    m_capacite = new QSpinBox(onglet);
    m_capacite->setRange(-100000000, 100000000);
    m_capacite->setSingleStep(5000);
    m_capacite->setSuffix(tr(" FCFA"));
    m_capacite->setGroupSeparatorShown(true);
    m_tauxSur = new QDoubleSpinBox(onglet);
    m_tauxSur->setRange(0.0, 20.0);
    m_tauxSur->setDecimals(1);
    m_tauxSur->setValue(QSettings().value(QStringLiteral("bourse/tauxSur"), 3.5).toDouble());
    m_tauxSur->setSuffix(tr(" % par an"));

    auto *calculer = new QPushButton(tr("Calculer mon plan"), onglet);
    calculer->setObjectName(QStringLiteral("boutonPlan"));
    calculer->setProperty("role", QStringLiteral("principal"));

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Dans combien d'années aurez-vous besoin de cet argent ?"), m_horizonPlan);
    formulaire->addRow(tr("Si votre placement perd 20 % en quelques mois…"), m_reaction);
    formulaire->addRow(tr("Avez-vous une épargne de précaution ?"), m_fondsUrgence);
    formulaire->addRow(tr("Ce qui vous reste chaque mois"), m_capacite);
    formulaire->addRow(tr("Rendement de votre épargne sûre"), m_tauxSur);

    m_resultatPlan = new QLabel(onglet);
    m_resultatPlan->setWordWrap(true);
    m_resultatPlan->setTextFormat(Qt::RichText);
    m_resultatPlan->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    auto *cadre = new QFrame(onglet);
    cadre->setObjectName(QStringLiteral("carteBudget"));
    auto *dispositionCadre = new QVBoxLayout(cadre);
    dispositionCadre->setContentsMargins(18, 14, 18, 14);
    dispositionCadre->addWidget(m_resultatPlan);

    auto *contenu = new QWidget(onglet);
    auto *dispositionContenu = new QVBoxLayout(contenu);
    dispositionContenu->setContentsMargins(0, 0, 6, 0);
    dispositionContenu->addLayout(formulaire);
    dispositionContenu->addWidget(calculer, 0, Qt::AlignLeft);
    dispositionContenu->addWidget(cadre);
    dispositionContenu->addStretch();
    auto *defilement = new QScrollArea(onglet);
    defilement->setObjectName(QStringLiteral("defilementParametres"));
    defilement->setFrameShape(QFrame::NoFrame);
    defilement->setWidgetResizable(true);
    defilement->setWidget(contenu);

    auto *disposition = new QVBoxLayout(onglet);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->addWidget(defilement);

    connect(calculer, &QPushButton::clicked, this, &PageBourse::calculerPlan);
    m_resultatPlan->setText(tr("Répondez aux questions puis cliquez sur « Calculer mon plan »."));
    return onglet;
}

QString PageBourse::titre() const
{
    return tr("Bourse");
}

int PageBourse::titreSelectionne() const
{
    const QListWidgetItem *element = m_titres->currentItem();
    return element ? element->data(Qt::UserRole).toInt() : 0;
}

QString PageBourse::deviseSelectionnee() const
{
    const QListWidgetItem *element = m_titres->currentItem();
    return element ? element->data(Qt::UserRole + 1).toString() : QString();
}

void PageBourse::rafraichir()
{
    const int selection = titreSelectionne();
    m_titres->blockSignals(true);
    m_titres->clear();
    try {
        for (const InstrumentPtr &instrument : m_bourse->instruments()) {
            if (!instrument) {
                continue;
            }
            auto *element = new QListWidgetItem(
                QStringLiteral("%1\n%2").arg(instrument->nom(), instrument->symbole()), m_titres);
            element->setData(Qt::UserRole, instrument->id());
            element->setData(Qt::UserRole + 1, instrument->devise());
            if (instrument->id() == selection) {
                m_titres->setCurrentItem(element);
            }
        }
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Lecture impossible"), QString::fromStdString(exception.what()));
    }
    if (!m_titres->currentItem() && m_titres->count() > 0) {
        m_titres->setCurrentRow(0);
    }
    m_titres->blockSignals(false);
    const bool selectionne = titreSelectionne() > 0;
    m_boutonImporter->setEnabled(selectionne);
    m_boutonTelecharger->setEnabled(selectionne && !m_telechargeur->estOccupe());
    m_boutonSupprimer->setEnabled(selectionne);
    if (m_titres->count() == 0) {
        m_etat->setText(tr("Ajoutez un titre (une action, un indice) pour suivre son cours."));
    }
    afficherAnalyse();
}

void PageBourse::afficherAnalyse()
{
    const int id = titreSelectionne();
    m_boutonImporter->setEnabled(id > 0);
    m_boutonTelecharger->setEnabled(id > 0 && !m_telechargeur->estOccupe());
    m_boutonSupprimer->setEnabled(id > 0);
    for (QLabel *valeur : m_valeurs) {
        valeur->setText(QStringLiteral("—"));
    }
    m_fiabilite->clear();
    if (id <= 0) {
        m_graphique->vider();
        return;
    }
    try {
        CurseurAttente attente;
        const AnalyseTitre analyse = m_bourse->analyser(id);
        if (!analyse.estExploitable()) {
            m_graphique->vider();
            m_fiabilite->setText(tr("Il faut au moins 30 cours pour analyser ce titre "
                                    "(%1 enregistré(s)).").arg(analyse.nombrePoints()));
            return;
        }
        const QLocale francais(QLocale::French);
        const QString devise = deviseSelectionnee();
        m_valeurs[DERNIER]->setText(QStringLiteral("%1 %2").arg(
            francais.toString(analyse.dernierCours(), 'f', analyse.dernierCours() >= 1000 ? 0 : 2),
            devise));
        m_valeurs[UN_AN]->setText(pourcentage(analyse.variationUnAn()));
        m_valeurs[RENDEMENT]->setText(pourcentage(analyse.rendementAnnuel()));
        m_valeurs[VOLATILITE]->setText(pourcentage(analyse.volatiliteAnnuelle(), false));
        m_valeurs[CHUTE]->setText(pourcentage(-analyse.chuteMaximale()));
        m_valeurs[TENDANCE]->setText(AnalyseTitre::texteTendance(analyse.tendance()));

        int pasParPoint = 1;
        const int annees = m_horizon->currentData().toInt();
        m_graphique->definir(m_bourse->cours(id), analyse.projeter(annees, &pasParPoint),
                             pasParPoint, devise);

        // Fiabilite mesuree sur le passe : la preuve que la fourchette n'est pas inventee.
        const SimulateurMonteCarlo::Validation validation = analyse.valider();
        QString texte = tr("Historique du %1 au %2 (%3 cours). ")
                            .arg(analyse.debut().toString(QStringLiteral("dd/MM/yyyy")),
                                 analyse.fin().toString(QStringLiteral("dd/MM/yyyy")))
                            .arg(analyse.nombrePoints());
        if (validation.taux >= 0.0) {
            texte += tr("<b>Fiabilité vérifiée sur le passé :</b> sur %1 dates testées, le cours réel "
                        "un an plus tard est tombé %2 fois sur 10 dans la fourchette prévue "
                        "(objectif : 8 sur 10).")
                         .arg(validation.essais)
                         .arg(francais.toString(validation.taux * 10.0, 'f', 1));
        } else {
            texte += tr("Historique trop court pour vérifier la fiabilité (il faut au moins 2 ans).");
        }
        m_fiabilite->setText(texte);
    } catch (const CashfloodException &exception) {
        m_graphique->vider();
        m_fiabilite->setText(QString::fromStdString(exception.what()));
    }
}

void PageBourse::ajouterTitre()
{
    DialogueInstrument dialogue(this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }
    try {
        Instrument instrument = dialogue.instrument();
        m_bourse->ajouter(instrument);
        rafraichir();
        for (int i = 0; i < m_titres->count(); ++i) {
            if (m_titres->item(i)->data(Qt::UserRole).toInt() == instrument.id()) {
                m_titres->setCurrentRow(i);
            }
        }
        m_etat->setText(tr("Titre ajouté. Importez un fichier CSV ou téléchargez son historique."));
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Ajout impossible"), QString::fromStdString(exception.what()));
    }
}

void PageBourse::supprimerTitre()
{
    const int id = titreSelectionne();
    if (id <= 0) {
        return;
    }
    const auto reponse = QMessageBox::question(
        this, tr("Ne plus suivre ce titre"),
        tr("Le titre et tout son historique de cours seront supprimés. Continuer ?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reponse != QMessageBox::Yes) {
        return;
    }
    try {
        m_bourse->supprimer(id);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Suppression impossible"), QString::fromStdString(exception.what()));
    }
    m_etat->clear();
    rafraichir();
}

void PageBourse::importerCsv()
{
    const int id = titreSelectionne();
    if (id <= 0) {
        return;
    }
    QSettings reglages;
    const QString chemin = QFileDialog::getOpenFileName(
        this, tr("Importer un historique de cours"),
        reglages.value(QStringLiteral("bourse/dossier"),
                       QStandardPaths::writableLocation(QStandardPaths::DownloadLocation))
            .toString(),
        tr("Fichiers CSV (*.csv *.txt);;Tous les fichiers (*)"));
    if (chemin.isEmpty()) {
        return;
    }
    reglages.setValue(QStringLiteral("bourse/dossier"), QFileInfo(chemin).absolutePath());
    try {
        ImporteurCours importeur;
        const SerieCours serie = importeur.lireFichier(chemin);
        enregistrerSerie(id, serie, tr("importés"));
        if (importeur.lignesIgnorees() > 0) {
            m_etat->setText(m_etat->text() + QLatin1Char(' ')
                            + tr("%1 ligne(s) illisible(s) ignorée(s).").arg(importeur.lignesIgnorees()));
        }
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Import impossible"), QString::fromStdString(exception.what()));
    }
}

void PageBourse::telecharger()
{
    const QListWidgetItem *element = m_titres->currentItem();
    if (!element || m_telechargeur->estOccupe()) {
        return;
    }
    const QString symbole = element->text().section(QLatin1Char('\n'), 1, 1);
    m_idTelechargement = titreSelectionne();
    m_boutonTelecharger->setEnabled(false);
    m_etat->setText(tr("Téléchargement de l'historique de %1…").arg(symbole));
    m_telechargeur->telecharger(symbole);
}

void PageBourse::enregistrerSerie(int instrumentId, const SerieCours &serie, const QString &origine)
{
    if (instrumentId <= 0 || serie.isEmpty()) {
        return;
    }
    try {
        CurseurAttente attente;
        const int nombre = m_bourse->enregistrerCours(instrumentId, serie);
        m_etat->setText(tr("%1 cours %2, du %3 au %4.")
                            .arg(QLocale(QLocale::French).toString(nombre), origine,
                                 serie.first().date().toString(QStringLiteral("dd/MM/yyyy")),
                                 serie.last().date().toString(QStringLiteral("dd/MM/yyyy"))));
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Enregistrement impossible"),
                             QString::fromStdString(exception.what()));
        return;
    }
    afficherAnalyse();
}

void PageBourse::proposerCapacite()
{
    if (!m_recurrences) {
        return;
    }
    try {
        const qint64 reste = m_recurrences->totalMensuel(TypeTransaction::Revenu)
                             - m_recurrences->totalMensuel(TypeTransaction::Depense);
        if (reste != 0) {
            m_capacite->setValue(static_cast<int>(qBound<qint64>(-100000000, reste, 100000000)));
        }
    } catch (const CashfloodException &) {
        // Sans recurrences lisibles, l'utilisateur saisit lui-meme sa capacite.
    }
}

void PageBourse::calculerPlan()
{
    QSettings().setValue(QStringLiteral("bourse/tauxSur"), m_tauxSur->value());
    qint64 depenses = 0;
    try {
        depenses = m_recurrences ? m_recurrences->totalMensuel(TypeTransaction::Depense) : 0;
    } catch (const CashfloodException &) {
        depenses = 0;
    }
    const ProfilInvestisseur profil(
        m_horizonPlan->value(),
        static_cast<ProfilInvestisseur::Reaction>(m_reaction->currentData().toInt()),
        m_fondsUrgence->currentData().toBool(), m_capacite->value(), depenses,
        m_tauxSur->value() / 100.0);

    PlanInvestissement plan;
    try {
        CurseurAttente attente;
        plan = ConseillerInvestissement().construirePlan(profil, m_bourse->statistiquesMensuelles());
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Calcul impossible"), QString::fromStdString(exception.what()));
        return;
    }

    const QString neon = ThemeManager::NEON;
    QString html = tr("<p><span style=\"font-size:15pt; font-weight:700;\">Profil %1</span><br>"
                      "Répartition conseillée : <b>%2 % en actions diversifiées</b>, "
                      "%3 % en épargne sûre.</p>")
                       .arg(plan.nomProfil())
                       .arg(qRound(plan.partActions() * 100))
                       .arg(100 - qRound(plan.partActions() * 100));
    if (plan.versementMensuel() > 0) {
        html += tr("<p>À placer chaque mois : <b>%1</b> pendant %2 an(s), soit %3 versés au total.</p>")
                    .arg(fcfa(plan.versementMensuel()))
                    .arg(plan.horizonAnnees())
                    .arg(fcfa(plan.totalVerse()));
    }
    if (plan.aProjection()) {
        const Fourchette capital = plan.capitalFinal();
        html += tr("<p>Capital possible dans %1 an(s) :<br>"
                   "&nbsp;&nbsp;scénario pessimiste <b>%2</b> · médian "
                   "<b style=\"color:%5;\">%3</b> · optimiste <b>%4</b><br>"
                   "<small>8 simulations sur 10 se situent entre le pessimiste et l'optimiste.</small></p>")
                    .arg(plan.horizonAnnees())
                    .arg(fcfa(capital.bas), fcfa(capital.mediane), fcfa(capital.haut), neon);
    }
    if (!plan.conseils().isEmpty()) {
        html += QStringLiteral("<ul>");
        for (const QString &conseil : plan.conseils()) {
            html += QStringLiteral("<li>%1</li>").arg(conseil.toHtmlEscaped());
        }
        html += QStringLiteral("</ul>");
    }
    m_resultatPlan->setText(html);
}
