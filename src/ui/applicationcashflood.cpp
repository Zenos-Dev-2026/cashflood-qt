#include "ui/applicationcashflood.h"

#include "core/cashfloodexception.h"

#include <QMessageBox>

#include <exception>

ApplicationCashflood::ApplicationCashflood(int &argc, char **argv)
    : QApplication(argc, argv)
{
}

bool ApplicationCashflood::notify(QObject *destinataire, QEvent *evenement)
{
    try {
        return QApplication::notify(destinataire, evenement);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(activeWindow(), tr("Opération impossible"),
                             QString::fromStdString(exception.what()));
    } catch (const std::exception &exception) {
        QMessageBox::critical(activeWindow(), tr("Erreur inattendue"),
                              tr("Une erreur inattendue s'est produite :\n%1")
                                  .arg(QString::fromStdString(exception.what())));
    }
    return false;
}
