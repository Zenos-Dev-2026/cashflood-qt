#ifndef CARTEINDICATEUR_H
#define CARTEINDICATEUR_H

#include <QFrame>

class QLabel;
class QVariantAnimation;

/**
 * @brief Carte d'indicateur du tableau de bord (revenus, depenses, solde...).
 *
 * Affiche un titre, une grande valeur et un detail. Quand la valeur change,
 * elle defile de l'ancienne a la nouvelle (QVariantAnimation), a la maniere
 * des compteurs animes des interfaces web. La couleur d'accent est une
 * propriete dynamique lue par la feuille de style du theme.
 */
class CarteIndicateur final : public QFrame
{
    Q_OBJECT

public:
    /** @brief Accent visuel de la carte, traduit en couleur par le theme. */
    enum class Accent { Neon, Pine, Alerte, Danger };

    CarteIndicateur(const QString &titre, const QString &suffixe, QWidget *parent = nullptr);

    /** @brief Change la valeur affichee, avec une animation de defilement. */
    void definirValeur(qint64 valeur);
    void definirDetail(const QString &detail);
    void definirAccent(Accent accent);

private:
    void afficher(qint64 valeur);

    QLabel *m_titre;
    QLabel *m_valeur;
    QLabel *m_detail;
    QString m_suffixe;
    qint64 m_valeurAffichee = 0;
    QVariantAnimation *m_animation;
};

#endif // CARTEINDICATEUR_H
