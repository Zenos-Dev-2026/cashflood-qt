#include "mainwindow.h"

#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Ca$hfl00d"));
    resize(1100, 700);

    auto *accueil = new QLabel(tr("Ca$hfl00d — en construction"), this);
    accueil->setAlignment(Qt::AlignCenter);
    setCentralWidget(accueil);
}
