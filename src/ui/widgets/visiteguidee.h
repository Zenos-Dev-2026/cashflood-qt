#ifndef VISITEGUIDEE_H
#define VISITEGUIDEE_H

#include <QRectF>
#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>

class QLabel;
class QFrame;
class QPushButton;
class QVariantAnimation;

/**
 * @brief Une etape de la visite guidee : ce qu'on montre et ce qu'on en dit.
 *
 * - preparer : action a faire avant d'afficher l'etape (ex. ouvrir une page) ;
 * - cible    : zone a mettre en lumiere, en coordonnees de la fenetre.
 *              Un rectangle vide affiche la bulle au centre, sans decoupe.
 */
struct EtapeVisite
{
    QString titre;
    QString texte;
    std::function<void()> preparer;
    std::function<QRect()> cible;
};

/**
 * @brief Visite guidee de l'application (coach marks).
 *
 * Voile semi-transparent pose sur toute la fenetre, perce d'une decoupe
 * lumineuse autour de l'element presente, avec une bulle d'explication.
 * La decoupe glisse d'un element a l'autre (QVariantAnimation sur un QRectF).
 * Le widget se supprime de lui-meme a la fin et emet terminee().
 */
class VisiteGuidee final : public QWidget
{
    Q_OBJECT

public:
    VisiteGuidee(QWidget *fenetre, const QVector<EtapeVisite> &etapes);

    /** @brief Affiche la premiere etape. */
    void demarrer();

signals:
    /** @brief Emis quand l'utilisateur termine (complete = true) ou passe la visite. */
    void terminee(bool complete);

protected:
    void paintEvent(QPaintEvent *evenement) override;
    void keyPressEvent(QKeyEvent *evenement) override;
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private slots:
    void suivante();
    void precedente();
    void passer();

private:
    void afficherEtape(int index);
    /** @brief Recalcule la cible, anime la decoupe et place la bulle. */
    void actualiser();
    void placerBulle(const QRect &cible);
    void fermer(bool complete);

    QVector<EtapeVisite> m_etapes;
    int m_index = -1;
    QRectF m_decoupe;               // zone eclairee, en cours d'animation
    QVariantAnimation *m_animation;

    QFrame *m_bulle;
    QLabel *m_compteur;
    QLabel *m_titre;
    QLabel *m_texte;
    QPushButton *m_boutonPasser;
    QPushButton *m_boutonPrecedent;
    QPushButton *m_boutonSuivant;
};

#endif // VISITEGUIDEE_H
