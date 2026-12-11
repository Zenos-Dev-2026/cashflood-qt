#include "ui/theme/thememanager.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QHeaderView>
#include <QPalette>
#include <QPushButton>
#include <QTableView>
#include <QtMath>
#include <QSettings>
#include <QStyleFactory>

namespace {
const char CLE_THEME[] = "apparence/theme";
}

const QString ThemeManager::NEON = QStringLiteral("#2CDE85");
const QString ThemeManager::PINE = QStringLiteral("#00414A");

ThemeManager &ThemeManager::instance()
{
    static ThemeManager instanceUnique;
    return instanceUnique;
}

QString ThemeManager::cheminFeuille(Theme theme)
{
    return theme == Theme::Sombre ? QStringLiteral(":/styles/sombre.qss")
                                  : QStringLiteral(":/styles/clair.qss");
}

void ThemeManager::appliquerPalette(Theme theme)
{
    const bool sombre = (theme == Theme::Sombre);
    const QColor fond(sombre ? "#00262B" : "#F4F7F7");
    const QColor surface(sombre ? "#00323A" : "#FFFFFF");
    const QColor surfaceAlt(sombre ? "#002D34" : "#F7FAFA");
    const QColor texte(sombre ? "#E3F1F1" : "#14262A");
    const QColor texteDoux(sombre ? "#93AFB3" : "#5B6E72");
    const QColor bordure(sombre ? "#12505A" : "#D6E0E1");
    const QColor bordureForte(sombre ? "#1D6570" : "#B7C9CB");
    const QColor desactive(sombre ? "#4E6E73" : "#A9B6B8");

    QPalette palette;
    palette.setColor(QPalette::Window, fond);
    palette.setColor(QPalette::WindowText, texte);
    palette.setColor(QPalette::Base, surface);
    palette.setColor(QPalette::AlternateBase, surfaceAlt);
    palette.setColor(QPalette::Text, texte);
    palette.setColor(QPalette::PlaceholderText, texteDoux);
    palette.setColor(QPalette::Button, surface);
    palette.setColor(QPalette::ButtonText, texte);
    palette.setColor(QPalette::BrightText, QColor(NEON));
    palette.setColor(QPalette::Highlight, QColor(NEON));
    palette.setColor(QPalette::HighlightedText, QColor(PINE));
    palette.setColor(QPalette::Link, QColor(NEON));
    palette.setColor(QPalette::ToolTipBase, QColor(PINE));
    palette.setColor(QPalette::ToolTipText, Qt::white);
    palette.setColor(QPalette::Light, surface);
    palette.setColor(QPalette::Midlight, surfaceAlt);
    palette.setColor(QPalette::Mid, bordure);
    palette.setColor(QPalette::Dark, bordureForte);
    palette.setColor(QPalette::Shadow, sombre ? QColor("#001418") : QColor("#9AAEB1"));
    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(QPalette::Disabled, role, desactive);
    }
    QApplication::setPalette(palette);
}

void ThemeManager::harmoniser(QWidget *racine)
{
    for (QTableView *tableau : racine->findChildren<QTableView *>()) {
        tableau->setShowGrid(false);
        tableau->setAlternatingRowColors(true);
        tableau->verticalHeader()->setVisible(false);
        tableau->verticalHeader()->setDefaultSectionSize(40);
        tableau->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        tableau->horizontalHeader()->setHighlightSections(false);
    }
    for (QPushButton *bouton : racine->findChildren<QPushButton *>()) {
        bouton->setCursor(Qt::PointingHandCursor);
        if (bouton->text() == QObject::tr("Ajouter")) {
            bouton->setObjectName(QStringLiteral("boutonPrincipal"));
            bouton->setText(QStringLiteral("+  ") + bouton->text());
        } else if (bouton->text() == QObject::tr("Supprimer")) {
            bouton->setObjectName(QStringLiteral("boutonSuppression"));
        }
    }
}

QColor ThemeManager::couleurSurface() const
{
    return QColor(m_theme == Theme::Sombre ? "#00323A" : "#FFFFFF");
}

QColor ThemeManager::couleurTexte() const
{
    return QColor(m_theme == Theme::Sombre ? "#E3F1F1" : "#14262A");
}

QColor ThemeManager::couleurGrille() const
{
    return QColor(m_theme == Theme::Sombre ? "#12505A" : "#D6E0E1");
}

QColor ThemeManager::couleurTexteDoux() const
{
    return QColor(m_theme == Theme::Sombre ? "#93AFB3" : "#5B6E72");
}

QColor ThemeManager::couleurRevenu() const
{
    // Clair : vert fonce (5,4:1 sur blanc) ; sombre : Neon (8:1 sur la surface).
    return QColor(m_theme == Theme::Sombre ? NEON : QStringLiteral("#18794E"));
}

QColor ThemeManager::couleurDanger() const
{
    // Memes valeurs que « danger » dans tools/generer_themes.py.
    return QColor(m_theme == Theme::Sombre ? "#FF7B72" : "#B42318");
}

QColor ThemeManager::couleurAlerte() const
{
    // Meme valeur que ALERTE dans tools/generer_themes.py et le rapport PDF.
    return QColor("#E68A00");
}

QColor ThemeManager::couleurTexteSur(const QColor &fond)
{
    // Luminance relative (WCAG) : le blanc n'atteint 4,5:1 que sur un fond assez sombre,
    // sinon on prend le texte fonce du theme clair (Neon, orange, rouge pastel).
    const auto canal = [](qreal c) {
        return c <= 0.03928 ? c / 12.92 : qPow((c + 0.055) / 1.055, 2.4);
    };
    const qreal luminance = 0.2126 * canal(fond.redF()) + 0.7152 * canal(fond.greenF())
                            + 0.0722 * canal(fond.blueF());
    return luminance <= 0.18 ? QColor(Qt::white) : QColor(QStringLiteral("#14262A"));
}

QVector<QColor> ThemeManager::paletteGraphiques() const
{
    // Neon et Pine (marque Qt) puis des teintes derivees, lisibles sur chaque fond.
    if (m_theme == Theme::Sombre) {
        return {QColor(NEON), QColor("#7FEBB4"), QColor("#5FA8B0"), QColor("#1FA866"),
                QColor("#B6E3E7"), QColor("#3FBF9F"), QColor("#9CC9CE"), QColor("#E3F1F1")};
    }
    return {QColor(NEON), QColor(PINE), QColor("#7FEBB4"), QColor("#3E7F87"),
            QColor("#1FA866"), QColor("#9CC9CE"), QColor("#0F6B57"), QColor("#C4F5DC")};
}

void ThemeManager::appliquer(Theme theme)
{
    // Le style Fusion dessine les widgets de la meme facon sous Windows et
    // Linux, et respecte mieux les feuilles de style que le style natif.
    static bool styleInitialise = false;
    if (!styleInitialise) {
        QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

        // Titillium Web est la police de marque de Qt : utilisee si elle est
        // installee sur la machine, sinon on se rabat sur la police systeme.
        const QStringList familles = QFontDatabase().families();
        QFont police = QApplication::font();
        if (familles.contains(QStringLiteral("Titillium Web"))) {
            police.setFamily(QStringLiteral("Titillium Web"));
        } else if (familles.contains(QStringLiteral("Segoe UI"))) {
            police.setFamily(QStringLiteral("Segoe UI"));
        }
        police.setPointSize(10);
        QApplication::setFont(police);

        styleInitialise = true;
    }

    m_theme = theme;
    appliquerPalette(theme);

    QFile fichier(cheminFeuille(theme));
    if (fichier.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qApp->setStyleSheet(QString::fromUtf8(fichier.readAll()));
    }

    QSettings().setValue(QString::fromLatin1(CLE_THEME),
                         theme == Theme::Sombre ? QStringLiteral("sombre")
                                                : QStringLiteral("clair"));
    emit themeChange(theme);
}

void ThemeManager::appliquerThemeEnregistre()
{
    const QString enregistre = QSettings()
            .value(QString::fromLatin1(CLE_THEME), QStringLiteral("clair")).toString();
    appliquer(enregistre == QStringLiteral("sombre") ? Theme::Sombre : Theme::Clair);
}

Theme ThemeManager::themeCourant() const
{
    return m_theme;
}
