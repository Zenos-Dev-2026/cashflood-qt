#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

/**
 * @brief Fenêtre principale de Ca$hfl00d.
 *
 * Squelette de départ : la navigation latérale, le QStackedWidget et les pages
 * (PageBase) seront ajoutés pendant la phase 1.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;
};

#endif // MAINWINDOW_H
