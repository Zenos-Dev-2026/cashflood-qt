#include "bourse/telechargeurcours.h"

#include "bourse/importeurcours.h"
#include "core/cashfloodexception.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslSocket>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

TelechargeurCours::TelechargeurCours(QObject *parent)
    : QObject(parent), m_reseau(new QNetworkAccessManager(this)), m_delai(new QTimer(this))
{
    m_delai->setSingleShot(true);
    connect(m_delai, &QTimer::timeout, this, [this] {
        if (m_reponse) {
            m_reponse->abort();   // finished() suivra, avec une erreur d'annulation
        }
    });
}

void TelechargeurCours::telecharger(const QString &symbole)
{
    if (estOccupe()) {
        return;
    }
    if (!QSslSocket::supportsSsl()) {
        emit echec(tr("Le téléchargement sécurisé (HTTPS) n'est pas disponible : les bibliothèques "
                      "OpenSSL 1.1.1 ne sont pas installées à côté de l'application. "
                      "Importez plutôt un fichier CSV."));
        return;
    }
    m_symbole = symbole.trimmed().toLower();
    QUrl adresse(QStringLiteral("https://stooq.com/q/d/l/"));
    QUrlQuery parametres;
    parametres.addQueryItem(QStringLiteral("s"), m_symbole);
    parametres.addQueryItem(QStringLiteral("i"), QStringLiteral("d"));
    adresse.setQuery(parametres);

    QNetworkRequest requete(adresse);
    requete.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    requete.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Cashflood/1.0"));
    m_reponse = m_reseau->get(requete);
    connect(m_reponse.data(), &QNetworkReply::finished, this, &TelechargeurCours::traiterReponse);
    m_delai->start(20000);
}

void TelechargeurCours::traiterReponse()
{
    m_delai->stop();
    QNetworkReply *reponse = m_reponse.data();
    m_reponse.clear();
    if (!reponse) {
        return;
    }
    reponse->deleteLater();

    if (reponse->error() != QNetworkReply::NoError) {
        emit echec(reponse->error() == QNetworkReply::OperationCanceledError
                       ? tr("Le serveur ne répond pas (délai de 20 s dépassé).")
                       : tr("Téléchargement impossible : %1").arg(reponse->errorString()));
        return;
    }
    const QString texte = QString::fromUtf8(reponse->readAll());
    if (texte.trimmed().startsWith(QLatin1Char('<'))) {
        // Page web au lieu d'un CSV : le site exige une verification de navigateur.
        emit echec(tr("Le service de cours refuse pour l'instant les téléchargements automatiques "
                      "(vérification de navigateur). Téléchargez le fichier CSV depuis votre "
                      "navigateur, puis importez-le."));
        return;
    }
    if (!texte.trimmed().startsWith(QStringLiteral("Date"), Qt::CaseInsensitive)) {
        emit echec(tr("Aucune donnée pour « %1 ». Vérifiez le symbole (ex. aapl.us, mc.fr, ^spx) "
                      "ou importez un fichier CSV.").arg(m_symbole));
        return;
    }
    try {
        ImporteurCours importeur;
        emit termine(importeur.lireTexte(texte));
    } catch (const CashfloodException &exception) {
        emit echec(QString::fromStdString(exception.what()));
    }
}
