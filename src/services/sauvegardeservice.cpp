#include "services/sauvegardeservice.h"

#include "core/basededonneesexception.h"
#include "core/cashfloodexception.h"
#include "core/validationexception.h"
#include "data/databasemanager.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QStringList>
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>
#include <QVariant>

namespace {
bool memeFichier(const QString &a, const QString &b)
{
    return QFileInfo(a).absoluteFilePath().compare(QFileInfo(b).absoluteFilePath(),
                                                   Qt::CaseInsensitive) == 0;
}
} // namespace

QString SauvegardeService::cheminBase() const
{
    if (!DatabaseManager::instance().estOuverte() || !QSqlDatabase::contains()) {
        throw BaseDeDonneesException(QObject::tr("lecture du chemin de la base"),
                                     QObject::tr("la base n'est pas ouverte"));
    }
    return QSqlDatabase::database(QSqlDatabase::defaultConnection, false).databaseName();
}

QString SauvegardeService::nomPropose()
{
    return QStringLiteral("cashflood_sauvegarde_%1.db")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmm")));
}

void SauvegardeService::sauvegarder(const QString &destination) const
{
    if (destination.trimmed().isEmpty()) {
        throw ValidationException(QObject::tr("Aucun fichier de destination n'a été choisi."));
    }
    const QString base = cheminBase();
    if (memeFichier(destination, base)) {
        throw ValidationException(QObject::tr("La sauvegarde ne peut pas remplacer la base elle-même."));
    }
    if (QFile::exists(destination) && !QFile::remove(destination)) {
        throw BaseDeDonneesException(QObject::tr("sauvegarde de la base"),
                                     QObject::tr("impossible de remplacer « %1 »")
                                         .arg(QFileInfo(destination).fileName()));
    }

    // VACUUM INTO (SQLite 3.27+) ecrit une copie compacte et coherente de la base ouverte.
    bool copiee = false;
    {
        QString chemin = QDir::fromNativeSeparators(destination);
        chemin.replace(QLatin1Char('\''), QStringLiteral("''"));
        QSqlQuery requete;
        copiee = requete.exec(QStringLiteral("VACUUM INTO '%1'").arg(chemin));
    }
    // Sinon, copie du fichier : sans transaction en cours, il est coherent.
    if (!copiee) {
        QFile::remove(destination);
        if (!QFile::copy(base, destination)) {
            throw BaseDeDonneesException(QObject::tr("sauvegarde de la base"),
                                         QObject::tr("impossible d'écrire « %1 »")
                                             .arg(QFileInfo(destination).fileName()));
        }
    }
    verifier(destination);
}

void SauvegardeService::restaurer(const QString &source)
{
    // 1. La sauvegarde doit etre valide avant de toucher a quoi que ce soit.
    verifier(source);
    const QString base = cheminBase();
    if (memeFichier(source, base)) {
        throw ValidationException(QObject::tr("Ce fichier est déjà la base utilisée par l'application."));
    }

    // 2. Copie de securite de la base actuelle, a cote d'elle.
    const QString securite = QFileInfo(base).absoluteDir().filePath(
        QStringLiteral("cashflood_avant_restauration_%1.db")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"))));
    sauvegarder(securite);

    // 3. Remplacement du fichier, base fermee ; en cas d'echec on remet la copie de securite.
    // On rouvre toujours ce meme fichier, et non le chemin par defaut.
    DatabaseManager &gestionnaire = DatabaseManager::instance();
    gestionnaire.fermer();
    if (!remplacerFichier(source, base)) {
        remplacerFichier(securite, base);
        gestionnaire.ouvrir(base);
        throw BaseDeDonneesException(QObject::tr("restauration de la sauvegarde"),
                                     QObject::tr("impossible de remplacer le fichier de la base"));
    }
    try {
        gestionnaire.ouvrir(base);
    } catch (const CashfloodException &) {
        gestionnaire.fermer();
        remplacerFichier(securite, base);
        gestionnaire.ouvrir(base);
        throw;
    }
    m_copieSecurite = securite;

    // Seules les COPIES_CONSERVEES copies de securite les plus recentes sont gardees.
    const QFileInfoList copies = QFileInfo(base).absoluteDir().entryInfoList(
        {QStringLiteral("cashflood_avant_restauration_*.db")}, QDir::Files, QDir::Name | QDir::Reversed);
    for (int i = COPIES_CONSERVEES; i < copies.size(); ++i) {
        QFile::remove(copies.at(i).absoluteFilePath());
    }
}

void SauvegardeService::verifier(const QString &chemin) const
{
    const QString nomFichier = QFileInfo(chemin).fileName();
    if (!QFileInfo::exists(chemin)) {
        throw ValidationException(QObject::tr("Le fichier « %1 » n'existe pas.").arg(nomFichier));
    }

    // Connexion separee, en lecture seule : la base de l'application n'est pas concernee.
    const QString connexion = QStringLiteral("cashflood_verification_sauvegarde");
    QString probleme;
    {
        QSqlDatabase fichier = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connexion);
        fichier.setDatabaseName(chemin);
        fichier.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        if (!fichier.open()) {
            probleme = fichier.lastError().text();
        } else {
            {
                QSqlQuery controle(fichier);
                if (!controle.exec(QStringLiteral("PRAGMA quick_check")) || !controle.next()
                    || controle.value(0).toString().compare(QStringLiteral("ok"),
                                                            Qt::CaseInsensitive) != 0) {
                    probleme = QObject::tr("ce n'est pas une base SQLite, ou elle est endommagée");
                }
            }
            if (probleme.isEmpty()) {
                const QStringList tables = fichier.tables();
                const QStringList requises{QStringLiteral("comptes"), QStringLiteral("categories"),
                                           QStringLiteral("transactions"), QStringLiteral("budgets")};
                for (const QString &table : requises) {
                    if (!tables.contains(table)) {
                        probleme = QObject::tr("la table « %1 » est absente, ce n'est pas "
                                               "une sauvegarde Cashflood").arg(table);
                        break;
                    }
                }
            }
            fichier.close();
        }
    }
    QSqlDatabase::removeDatabase(connexion);

    if (!probleme.isEmpty()) {
        throw ValidationException(QObject::tr("« %1 » n'est pas une sauvegarde valide : %2.")
                                      .arg(nomFichier, probleme));
    }
}

bool SauvegardeService::remplacerFichier(const QString &source, const QString &cible)
{
    const QStringList compagnons{QStringLiteral("-journal"), QStringLiteral("-wal"),
                                 QStringLiteral("-shm")};
    for (const QString &suffixe : compagnons) {
        QFile::remove(cible + suffixe);
    }
    if (QFile::exists(cible) && !QFile::remove(cible)) {
        return false;
    }
    if (!QFile::copy(source, cible)) {
        return false;
    }
    // Une copie garde les droits de la source : on s'assure que la base reste modifiable.
    QFile::setPermissions(cible, QFile::permissions(cible) | QFileDevice::WriteOwner
                                     | QFileDevice::WriteUser);
    return true;
}
