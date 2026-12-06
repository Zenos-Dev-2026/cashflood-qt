#include <QApplication>

#include "ui/mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Cashflood"));
    QApplication::setOrganizationName(QStringLiteral("Cashflood"));

    MainWindow fenetre;
    fenetre.show();

    return application.exec();
}
