#include "export/rapportpdf.h"

#include "core/exportexception.h"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QObject>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPainterPath>
#include <QPdfWriter>
#include <QStringList>
#include <QTextDocument>
#include <QUrl>
#include <QVariant>

#include <algorithm>

namespace {
// Couleurs de marque de Qt, reprises de l'interface.
const QString NEON = QStringLiteral("#2CDE85");
const QString PINE = QStringLiteral("#00414A");
// Memes couleurs d'etat que l'application (ThemeManager, theme clair).
const QString VERT = QStringLiteral("#18794E");
const QString ORANGE = QStringLiteral("#E68A00");
const QString ROUGE = QStringLiteral("#B42318");
const QString GRIS = QStringLiteral("#5F7377");
const QString FOND = QStringLiteral("#F2F7F7");
const QString FOND_LIGNE = QStringLiteral("#F7FAFA");

// Largeur utile d'une page A4 avec 2 cm de marge, en pixels de mise en page (96 ppp).
const int LARGEUR_UTILE = 640;
const int CATEGORIES_AFFICHEES = 6;
const int HAUTEUR_BARRE = 30;
const char *const URL_GRAPHIQUE = "cashflood://depenses-par-categorie";

QString echapper(const QString &texte)
{
    return texte.toHtmlEscaped();
}

QString pourcentage(double taux)
{
    return QStringLiteral("%1 %").arg(qRound(taux * 100.0));
}
} // namespace

QString RapportPdf::montant(qint64 valeur)
{
    QString chiffres = QString::number(qAbs(valeur));
    for (int i = chiffres.size() - 3; i > 0; i -= 3) {
        chiffres.insert(i, QChar(0x00A0));
    }
    return (valeur < 0 ? QStringLiteral("-") : QString()) + chiffres
           + QStringLiteral(" FCFA");
}

void RapportPdf::ecrire(const RapportMensuel &rapport, const QString &chemin) const
{
    if (chemin.trimmed().isEmpty()) {
        throw ExportException(QObject::tr("Aucun fichier de destination n'a été choisi."));
    }
    {
        // QPdfWriter ne signale pas les erreurs d'ecriture : on verifie avant.
        QFile essai(chemin);
        if (!essai.open(QIODevice::WriteOnly)) {
            throw ExportException(QObject::tr("Impossible d'écrire le fichier « %1 » : %2")
                                      .arg(QFileInfo(chemin).fileName(), essai.errorString()));
        }
    }

    QTextDocument document;
    document.setDefaultFont(QFont(QStringLiteral("Segoe UI"), 9));
    if (!rapport.categories().isEmpty()) {
        document.addResource(QTextDocument::ImageResource,
                             QUrl(QString::fromLatin1(URL_GRAPHIQUE)),
                             QVariant(graphiqueCategories(rapport)));
    }
    document.setHtml(html(rapport));

    {
        QPdfWriter pdf(chemin);
        pdf.setTitle(QObject::tr("Ca$hfl00d — rapport de %1").arg(rapport.titre()));
        pdf.setCreator(QStringLiteral("Ca$hfl00d"));
        // Marges nulles : QTextDocument::print ajoute lui-meme 2 cm et numerote les pages.
        pdf.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Portrait,
                                      QMarginsF(0, 0, 0, 0)));
        document.print(&pdf);
    }

    if (QFileInfo(chemin).size() == 0) {
        throw ExportException(QObject::tr("Le PDF n'a pas pu être généré."));
    }
}

QString RapportPdf::html(const RapportMensuel &rapport) const
{
    QString contenu;
    contenu += enTete(rapport);
    contenu += indicateurs(rapport);
    contenu += synthese(rapport);
    contenu += sectionCategories(rapport);
    contenu += sectionBudgets(rapport);
    contenu += sectionComptes(rapport);
    contenu += sectionOperations(rapport);
    contenu += QStringLiteral("<p style=\"color:%1; font-size:7.5pt;\" align=\"center\"><br>%2</p>")
                   .arg(GRIS, QObject::tr("Document généré par Ca$hfl00d (C++ / Qt %1). "
                                          "Montants en francs CFA.")
                                  .arg(QString::fromLatin1(qVersion())));
    return QStringLiteral("<html><body>%1</body></html>").arg(contenu);
}

QString RapportPdf::enTete(const RapportMensuel &rapport) const
{
    const QString genere = QDateTime::currentDateTime().toString(QStringLiteral("dd/MM/yyyy à HH:mm"));
    return QStringLiteral(
               "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"14\" bgcolor=\"%1\"><tr>"
               "<td><span style=\"font-size:20pt; font-weight:700; color:white;\">Ca"
               "<span style=\"color:%2;\">$</span>hfl<span style=\"color:%2;\">00</span>d</span><br>"
               "<span style=\"font-size:10pt; color:#CFE3E4;\">%3</span></td>"
               "<td align=\"right\" valign=\"bottom\">"
               "<span style=\"font-size:16pt; font-weight:700; color:%2;\">%4</span><br>"
               "<span style=\"font-size:8pt; color:#CFE3E4;\">%5</span></td>"
               "</tr></table><br>")
        .arg(PINE, NEON, QObject::tr("Rapport mensuel de finances personnelles"),
             echapper(rapport.titre()), QObject::tr("Généré le %1").arg(genere));
}

QString RapportPdf::evolution(qint64 maintenant, qint64 avant, bool hausseFavorable,
                              const QString &moisAvant)
{
    if (avant <= 0) {
        return QStringLiteral("<span style=\"color:%1;\">%2</span>")
            .arg(GRIS, QObject::tr("rien en %1").arg(moisAvant));
    }
    const double ecart = 100.0 * static_cast<double>(maintenant - avant) / static_cast<double>(avant);
    const bool hausse = ecart >= 0;
    const QString couleur = (hausse == hausseFavorable) ? VERT : ROUGE;
    return QStringLiteral("<span style=\"color:%1;\">%2 %3 %</span>"
                          "<span style=\"color:%4;\"> %5</span>")
        .arg(couleur, hausse ? QStringLiteral("▲") : QStringLiteral("▼"))
        .arg(qAbs(qRound(ecart)))
        .arg(GRIS, QObject::tr("par rapport à %1").arg(moisAvant));
}

QString RapportPdf::indicateurs(const RapportMensuel &rapport) const
{
    const QString moisAvant = rapport.nomMoisPrecedent();
    const auto carte = [](const QString &titre, const QString &valeur, const QString &couleur,
                          const QString &detail) {
        return QStringLiteral("<td width=\"25%\" bgcolor=\"%1\">"
                              "<span style=\"font-size:8pt; color:%2;\">%3</span><br>"
                              "<span style=\"font-size:13pt; font-weight:700; color:%4;\">%5</span><br>"
                              "<span style=\"font-size:7.5pt;\">%6</span></td>")
            .arg(FOND, GRIS, titre.toUpper(), couleur, valeur, detail);
    };

    const qint64 soldeAvant = rapport.revenusMoisPrecedent() - rapport.depensesMoisPrecedent();
    QString cartes;
    cartes += carte(QObject::tr("Revenus"), montant(rapport.revenus()), PINE,
                    evolution(rapport.revenus(), rapport.revenusMoisPrecedent(), true, moisAvant));
    cartes += carte(QObject::tr("Dépenses"), montant(rapport.depenses()), PINE,
                    evolution(rapport.depenses(), rapport.depensesMoisPrecedent(), false, moisAvant));
    cartes += carte(QObject::tr("Solde du mois"), montant(rapport.solde()),
                    rapport.solde() < 0 ? ROUGE : VERT,
                    QStringLiteral("<span style=\"color:%1;\">%2</span>")
                        .arg(GRIS, QObject::tr("%1 en %2").arg(montant(soldeAvant), moisAvant)));
    cartes += carte(QObject::tr("Taux d'épargne"), pourcentage(rapport.tauxEpargne()),
                    rapport.tauxEpargne() > 0 ? VERT : GRIS,
                    QStringLiteral("<span style=\"color:%1;\">%2</span>")
                        .arg(GRIS, QObject::tr("des revenus mis de côté")));
    return QStringLiteral("<table width=\"100%\" cellspacing=\"6\" cellpadding=\"10\"><tr>%1</tr></table>")
        .arg(cartes);
}

QString RapportPdf::synthese(const RapportMensuel &rapport) const
{
    QStringList phrases;
    if (rapport.estVide()) {
        phrases << QObject::tr("Aucune opération n'a été enregistrée en %1.")
                       .arg(rapport.titre().toLower());
    } else if (rapport.solde() >= 0) {
        phrases << QObject::tr("Vous avez dépensé %1 pour %2 de revenus : il vous reste %3.")
                       .arg(montant(rapport.depenses()), montant(rapport.revenus()),
                            montant(rapport.solde()));
    } else {
        phrases << QObject::tr("Vos dépenses dépassent vos revenus de %1 ce mois-ci.")
                       .arg(montant(-rapport.solde()));
    }
    if (!rapport.categories().isEmpty() && rapport.depenses() > 0) {
        const RapportMensuel::LigneCategorie &premiere = rapport.categories().first();
        phrases << QObject::tr("Premier poste de dépense : %1 (%2 des dépenses).")
                       .arg(echapper(premiere.nom()),
                            pourcentage(static_cast<double>(premiere.montant())
                                        / static_cast<double>(rapport.depenses())));
    }
    int depasses = 0;
    int alertes = 0;
    for (const RapportMensuel::LigneBudget &budget : rapport.budgets()) {
        depasses += budget.etat() == EtatBudget::Depasse ? 1 : 0;
        alertes += budget.etat() == EtatBudget::Alerte ? 1 : 0;
    }
    if (depasses > 0) {
        phrases << QObject::tr("%1 budget(s) dépassé(s).").arg(depasses);
    }
    if (alertes > 0) {
        phrases << QObject::tr("%1 budget(s) proche(s) du plafond.").arg(alertes);
    }
    if (!rapport.budgets().isEmpty() && depasses == 0 && alertes == 0) {
        phrases << QObject::tr("Tous vos budgets sont respectés.");
    }
    return QStringLiteral("<table width=\"100%\" cellspacing=\"6\" cellpadding=\"10\"><tr>"
                          "<td bgcolor=\"#E6FAF0\"><b style=\"color:%1;\">%2</b> %3</td>"
                          "</tr></table>")
        .arg(PINE, QObject::tr("En bref."), phrases.join(QLatin1Char(' ')));
}

QString RapportPdf::titreSection(const QString &titre)
{
    return QStringLiteral("<p style=\"font-size:12pt; font-weight:700; color:%1;\"><br>%2</p>")
        .arg(PINE, titre);
}

QString RapportPdf::sectionCategories(const RapportMensuel &rapport) const
{
    QString section = titreSection(QObject::tr("Répartition des dépenses"));
    if (rapport.categories().isEmpty()) {
        return section + QStringLiteral("<p style=\"color:%1;\">%2</p>")
                             .arg(GRIS, QObject::tr("Aucune dépense ce mois-ci."));
    }
    // Meme hauteur que l'image dessinee par graphiqueCategories (une ligne par barre).
    const int barres = std::min<int>(rapport.categories().size(), CATEGORIES_AFFICHEES)
                       + (rapport.categories().size() > CATEGORIES_AFFICHEES ? 1 : 0);
    section += QStringLiteral("<p><img src=\"%1\" width=\"%2\" height=\"%3\"></p>")
                   .arg(QString::fromLatin1(URL_GRAPHIQUE))
                   .arg(LARGEUR_UTILE)
                   .arg(barres * HAUTEUR_BARRE + 8);
    return section;
}

QString RapportPdf::sectionBudgets(const RapportMensuel &rapport) const
{
    if (rapport.budgets().isEmpty()) {
        return QString();
    }
    QString lignes = QStringLiteral(
                         "<tr bgcolor=\"%1\"><td><b style=\"color:white;\">%2</b></td>"
                         "<td align=\"right\"><b style=\"color:white;\">%3</b></td>"
                         "<td align=\"right\"><b style=\"color:white;\">%4</b></td>"
                         "<td align=\"right\"><b style=\"color:white;\">%5</b></td>"
                         "<td><b style=\"color:white;\">%6</b></td></tr>")
                         .arg(PINE, QObject::tr("Budget"), QObject::tr("Plafond"),
                              QObject::tr("Dépensé"), QObject::tr("Consommé"), QObject::tr("État"));
    int rang = 0;
    for (const RapportMensuel::LigneBudget &budget : rapport.budgets()) {
        QString couleur = VERT;
        QString etat = QObject::tr("Respecté");
        if (budget.etat() == EtatBudget::Depasse) {
            couleur = ROUGE;
            etat = QObject::tr("Dépassé");
        } else if (budget.etat() == EtatBudget::Alerte) {
            couleur = ORANGE;
            etat = QObject::tr("Bientôt atteint");
        }
        lignes += QStringLiteral("<tr bgcolor=\"%1\"><td>%2</td><td align=\"right\">%3</td>"
                                 "<td align=\"right\">%4</td>"
                                 "<td align=\"right\"><b style=\"color:%5;\">%6</b></td>"
                                 "<td><span style=\"color:%5;\">● %7</span></td></tr>")
                      .arg(rang++ % 2 ? FOND_LIGNE : QStringLiteral("#FFFFFF"),
                           echapper(budget.nom()), montant(budget.plafond()),
                           montant(budget.depense()), couleur, pourcentage(budget.taux()), etat);
    }
    return titreSection(QObject::tr("Suivi des budgets"))
           + QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"6\">%1</table>")
                 .arg(lignes);
}

QString RapportPdf::sectionComptes(const RapportMensuel &rapport) const
{
    if (rapport.comptes().isEmpty()) {
        return QString();
    }
    QString lignes;
    qint64 total = 0;
    int rang = 0;
    for (const RapportMensuel::LigneCompte &compte : rapport.comptes()) {
        total += compte.solde();
        lignes += QStringLiteral("<tr bgcolor=\"%1\"><td>%2</td>"
                                 "<td align=\"right\"><span style=\"color:%3;\">%4</span></td></tr>")
                      .arg(rang++ % 2 ? FOND_LIGNE : QStringLiteral("#FFFFFF"),
                           echapper(compte.nom()), compte.solde() < 0 ? ROUGE : PINE,
                           montant(compte.solde()));
    }
    lignes += QStringLiteral("<tr bgcolor=\"%1\"><td><b>%2</b></td>"
                             "<td align=\"right\"><b>%3</b></td></tr>")
                  .arg(FOND, QObject::tr("Total"), montant(total));
    return titreSection(QObject::tr("Soldes actuels des comptes"))
           + QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"6\">%1</table>")
                 .arg(lignes);
}

QString RapportPdf::sectionOperations(const RapportMensuel &rapport) const
{
    QString section = titreSection(QObject::tr("Détail des opérations (%1)")
                                       .arg(rapport.transactions().size()));
    if (rapport.estVide()) {
        return section + QStringLiteral("<p style=\"color:%1;\">%2</p>")
                             .arg(GRIS, QObject::tr("Aucune opération ce mois-ci."));
    }
    QString lignes = QStringLiteral(
                         "<thead><tr bgcolor=\"%1\"><td><b style=\"color:white;\">%2</b></td>"
                         "<td><b style=\"color:white;\">%3</b></td>"
                         "<td><b style=\"color:white;\">%4</b></td>"
                         "<td><b style=\"color:white;\">%5</b></td>"
                         "<td align=\"right\"><b style=\"color:white;\">%6</b></td></tr></thead>")
                         .arg(PINE, QObject::tr("Date"), QObject::tr("Libellé"),
                              QObject::tr("Compte"), QObject::tr("Catégorie"),
                              QObject::tr("Montant"));
    int rang = 0;
    for (const LigneExport &ligne : rapport.transactions()) {
        const bool revenu = ligne.type == TypeTransaction::Revenu;
        lignes += QStringLiteral("<tr bgcolor=\"%1\"><td>%2</td><td>%3</td><td>%4</td><td>%5</td>"
                                 "<td align=\"right\"><span style=\"color:%6;\">%7%8</span></td></tr>")
                      .arg(rang++ % 2 ? FOND_LIGNE : QStringLiteral("#FFFFFF"),
                           ligne.date.toString(QStringLiteral("dd/MM/yyyy")),
                           echapper(ligne.libelle), echapper(ligne.compte),
                           echapper(ligne.categorie), revenu ? VERT : ROUGE,
                           revenu ? QStringLiteral("+") : QStringLiteral("-"),
                           montant(ligne.montant));
    }
    return section
           + QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"5\">%1</table>")
                 .arg(lignes);
}

QImage RapportPdf::graphiqueCategories(const RapportMensuel &rapport) const
{
    // Les plus grosses categories, puis le reste regroupe dans « Autres ».
    QVector<RapportMensuel::LigneCategorie> lignes;
    qint64 autres = 0;
    for (int i = 0; i < rapport.categories().size(); ++i) {
        if (i < CATEGORIES_AFFICHEES) {
            lignes.append(rapport.categories().at(i));
        } else {
            autres += rapport.categories().at(i).montant();
        }
    }
    if (autres > 0) {
        lignes.append(RapportMensuel::LigneCategorie(QObject::tr("Autres"), QColor(0xB0, 0xBE, 0xC5),
                                                     autres));
    }
    qint64 maximum = 1;
    for (const RapportMensuel::LigneCategorie &ligne : lignes) {
        maximum = std::max(maximum, ligne.montant());
    }
    const double total = static_cast<double>(std::max<qint64>(1, rapport.depenses()));

    // Dessin en double resolution pour un rendu net une fois imprime.
    const int echelle = 2;
    const int hauteurLigne = HAUTEUR_BARRE;
    const int largeurNom = 150;
    const int largeurMontant = 150;
    const int hauteur = lignes.size() * hauteurLigne + 8;
    QImage image(LARGEUR_UTILE * echelle, hauteur * echelle, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);

    QPainter peintre(&image);
    peintre.setRenderHint(QPainter::Antialiasing, true);
    peintre.setRenderHint(QPainter::TextAntialiasing, true);
    peintre.scale(echelle, echelle);

    QFont police(QStringLiteral("Segoe UI"));
    police.setPixelSize(12);
    peintre.setFont(police);
    const QFontMetrics mesures(police);
    const int largeurBarreMax = LARGEUR_UTILE - largeurNom - largeurMontant - 16;

    for (int i = 0; i < lignes.size(); ++i) {
        const RapportMensuel::LigneCategorie &ligne = lignes.at(i);
        const int y = 4 + i * hauteurLigne;
        const QRect zoneNom(0, y, largeurNom - 8, hauteurLigne);

        peintre.setPen(QColor(PINE));
        peintre.drawText(zoneNom, Qt::AlignVCenter | Qt::AlignLeft,
                         mesures.elidedText(ligne.nom(), Qt::ElideRight, zoneNom.width()));

        // Piste grise, puis barre a la couleur de la categorie.
        const QRectF piste(largeurNom, y + 9, largeurBarreMax, 12);
        QPainterPath fondBarre;
        fondBarre.addRoundedRect(piste, 6, 6);
        peintre.fillPath(fondBarre, QColor(FOND));
        const double longueur = std::max(12.0, largeurBarreMax * static_cast<double>(ligne.montant())
                                                   / static_cast<double>(maximum));
        QPainterPath barre;
        barre.addRoundedRect(QRectF(piste.left(), piste.top(), longueur, piste.height()), 6, 6);
        peintre.fillPath(barre, ligne.couleur().isValid() ? ligne.couleur() : QColor(NEON));

        const QString texte = QStringLiteral("%1  ·  %2")
                                  .arg(montant(ligne.montant()),
                                       pourcentage(static_cast<double>(ligne.montant()) / total));
        peintre.setPen(QColor(GRIS));
        peintre.drawText(QRect(LARGEUR_UTILE - largeurMontant, y, largeurMontant, hauteurLigne),
                         Qt::AlignVCenter | Qt::AlignRight, texte);
    }
    peintre.end();
    return image;
}
