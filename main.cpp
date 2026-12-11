#include "core/cashfloodexception.h"
#include "data/databasemanager.h"
#include "services/codepinservice.h"
#include "ui/dialogs/dialogueverrouillage.h"
#include "ui/applicationcashflood.h"
#include "ui/mainwindow.h"
#include "ui/theme/thememanager.h"

#include <QMessageBox>

#include <exception>
#include <memory>

#include <exception>

int main(int argc, char *argv[])
{
    ApplicationCashflood application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Cashflood"));
    QApplication::setOrganizationName(QStringLiteral("Cashflood"));

    // Theme aux couleurs de Qt (Neon et Pine), applique avant toute fenetre.
    ThemeManager::instance().appliquerThemeEnregistre();

    // Code PIN (Parametres > Securite) : rien ne s'ouvre tant qu'il n'est pas saisi.
    {
        const CodePinService pins;
        if (pins.estActive()) {
            DialogueVerrouillage verrou(&pins, DialogueVerrouillage::Mode::Ouverture);
            if (verrou.exec() != QDialog::Accepted) {
                return 0;
            }
        }
    }

    // La base doit etre ouverte avant de creer la fenetre : les pages
    // chargent leurs donnees des leur construction.
    try {
        DatabaseManager::instance().ouvrir();
    } catch (const CashfloodException &exception) {
        QMessageBox::critical(nullptr, QObject::tr("Base de données indisponible"),
                              QObject::tr("Impossible d'ouvrir la base de données :\n%1")
                                  .arg(QString::fromStdString(exception.what())));
        return 1;
    }

    if (DatabaseManager::instance().baseRecreee()) {
        QMessageBox::warning(nullptr, QObject::tr("Base de données recréée"),
                             QObject::tr("La base de données était endommagée et a été recréée.\n"
                                         "Une copie de l'ancienne base a été conservée :\n%1")
                                 .arg(DatabaseManager::instance().copieSauvegarde()));
    }

    // Une exception levee pendant la construction des pages (avant la boucle
    // d'evenements) ne passe pas par ApplicationCashflood::notify : on l'affiche ici.
    try {
        MainWindow fenetre;
        fenetre.show();
        return application.exec();
    } catch (const std::exception &exception) {
        QMessageBox::critical(nullptr, QObject::tr("Erreur au démarrage"),
                              QObject::tr("L'application n'a pas pu démarrer :\n%1")
                                  .arg(QString::fromStdString(exception.what())));
        return 1;
    }
}
