#include "ui/widgets/carteobjectif.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

CarteObjectif::CarteObjectif(const ObjectifEpargne &objectif, const QString &nomCompte,
                             const ObjectifService::Progression &progression, QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("carteBudget"));   // meme style que les cartes de budget
    const int id = objectif.id();
    const int pourcentage = qRound(progression.taux() * 100.0);

    auto *nom = new QLabel(objectif.nom(), this);
    QFont policeNom = nom->font();
    policeNom.setPointSize(policeNom.pointSize() + 3);
    policeNom.setBold(true);
    nom->setFont(policeNom);

    auto *compte = new QLabel(tr("sur « %1 »").arg(nomCompte), this);
    compte->setObjectName(QStringLiteral("detailIndicateur"));

    auto *taux = new QLabel(QStringLiteral("%1 %").arg(pourcentage), this);
    QFont policeTaux = taux->font();
    policeTaux.setPointSize(policeTaux.pointSize() + 6);
    policeTaux.setBold(true);
    taux->setFont(policeTaux);
    taux->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto *barre = new QProgressBar(this);
    barre->setRange(0, 100);
    barre->setValue(pourcentage);
    barre->setTextVisible(false);

    auto *montants = new QLabel(tr("%1 réunis sur %2")
                                    .arg(montant(progression.reuni()),
                                         montant(objectif.montantCible())),
                                this);

    // Phrase d'accompagnement : atteint, sans date, ou effort mensuel pour tenir la date.
    QString conseil;
    if (progression.estAtteint()) {
        conseil = tr("Objectif atteint, bravo !");
    } else if (!objectif.dateLimite().isValid()) {
        conseil = tr("Encore %1 à mettre de côté.").arg(montant(progression.reste()));
    } else if (objectif.dateLimite() < QDate::currentDate()) {
        conseil = tr("Date dépassée : il manque %1.").arg(montant(progression.reste()));
    } else {
        conseil = tr("Mettez %1 de côté par mois pour y arriver d'ici %2.")
                      .arg(montant(progression.effortMensuel()),
                           QLocale(QLocale::French).toString(objectif.dateLimite(),
                                                             QStringLiteral("MMMM yyyy")));
    }
    auto *accompagnement = new QLabel(conseil, this);
    accompagnement->setWordWrap(true);
    accompagnement->setObjectName(progression.estAtteint() ? QStringLiteral("titreSection")
                                                           : QStringLiteral("detailIndicateur"));

    auto *modifier = new QPushButton(tr("Modifier"), this);
    auto *supprimer = new QPushButton(tr("Supprimer"), this);
    supprimer->setObjectName(QStringLiteral("boutonSuppression"));
    connect(modifier, &QPushButton::clicked, this, [this, id] { emit modificationDemandee(id); });
    connect(supprimer, &QPushButton::clicked, this, [this, id] { emit suppressionDemandee(id); });

    auto *entete = new QHBoxLayout();
    auto *titres = new QVBoxLayout();
    titres->setSpacing(2);
    titres->addWidget(nom);
    titres->addWidget(compte);
    entete->addLayout(titres, 1);
    entete->addWidget(taux);

    auto *boutons = new QHBoxLayout();
    boutons->addStretch();
    boutons->addWidget(modifier);
    boutons->addWidget(supprimer);

    auto *disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(18, 16, 18, 14);
    disposition->setSpacing(8);
    disposition->addLayout(entete);
    disposition->addWidget(barre);
    disposition->addWidget(montants);
    disposition->addWidget(accompagnement);
    disposition->addLayout(boutons);
}

QString CarteObjectif::montant(qint64 valeur)
{
    return tr("%1 FCFA").arg(QLocale(QLocale::French).toString(valeur));
}
