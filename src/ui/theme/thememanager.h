#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QColor>
#include <QObject>
#include <QVector>
#include <QString>

/** @brief Themes disponibles, tous deux construits sur la palette de marque de Qt. */
enum class Theme
{
    Clair,
    Sombre
};

/**
 * @brief Applique le theme visuel de l'application (singleton).
 *
 * Le theme est une feuille de style QSS chargee depuis les ressources
 * (:/styles/clair.qss ou :/styles/sombre.qss). Les deux s'appuient sur les
 * couleurs de marque de Qt : Neon (#2CDE85) et Pine (#00414A).
 * Le choix de l'utilisateur est memorise avec QSettings.
 */
class ThemeManager final : public QObject
{
    Q_OBJECT

public:
    /** @brief Couleurs de marque Qt, reutilisables dans le code (graphiques, etats). */
    static const QString NEON;
    static const QString PINE;

    /** @brief Unique instance (singleton de Meyers). */
    static ThemeManager &instance();

    ThemeManager(const ThemeManager &) = delete;
    ThemeManager &operator=(const ThemeManager &) = delete;

    /** @brief Applique un theme a toute l'application et le memorise. */
    void appliquer(Theme theme);

    /** @brief Applique le theme memorise (Clair au premier lancement). */
    void appliquerThemeEnregistre();

    Theme themeCourant() const;

    /**
     * @brief Donne aux widgets d'une page l'allure commune de l'application :
     * tableaux sans quadrillage aux lignes aerees, bouton « Ajouter » principal,
     * bouton « Supprimer » en rouge. Appele une fois par page par MainWindow.
     */
    static void harmoniser(QWidget *racine);

    /** @brief Couleurs du theme courant, pour les widgets dessines en code (graphiques). */
    QColor couleurSurface() const;
    QColor couleurTexte() const;
    QColor couleurGrille() const;
    /** @brief Texte secondaire (elements inactifs, messages discrets). */
    QColor couleurTexteDoux() const;

    /**
     * @brief Couleurs d'etat, communes a toutes les pages et lisibles (WCAG AA, 4,5:1)
     * sur les surfaces du theme courant : montants positifs, montants negatifs et
     * depassements, alertes de budget.
     */
    QColor couleurRevenu() const;
    QColor couleurDanger() const;
    QColor couleurAlerte() const;
    /** @brief Texte lisible pose sur un aplat de couleur (badge, barre). */
    static QColor couleurTexteSur(const QColor &fond);
    /** @brief Suite de couleurs pour les series de graphiques, ouverte par le Neon de Qt. */
    QVector<QColor> paletteGraphiques() const;

signals:
    /** @brief Emis apres chaque changement de theme. */
    void themeChange(Theme theme);

private:
    ThemeManager() = default;

    static QString cheminFeuille(Theme theme);
    /** @brief Palette Qt (QPalette) du theme : couvre ce que la feuille de style ne decrit pas. */
    static void appliquerPalette(Theme theme);

    Theme m_theme = Theme::Clair;
};

#endif // THEMEMANAGER_H
