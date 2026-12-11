#include "ui/theme/iconesnavigation.h"

#include "ui/theme/thememanager.h"

#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>
#include <QtMath>

namespace {
const int TAILLE = 24;     // grille de dessin, en unites logiques
const qreal ECHELLE = 2.0; // rendu net sur les ecrans haute densite
}

QIcon IconesNavigation::creer(Forme forme)
{
    QIcon icone;
    icone.addPixmap(dessiner(forme, QColor(QStringLiteral("#CFE3E4"))), QIcon::Normal);
    icone.addPixmap(dessiner(forme, QColor(ThemeManager::PINE)), QIcon::Selected);
    return icone;
}

QIcon IconesNavigation::logo()
{
    QIcon icone;
    for (int taille : {16, 24, 32, 48, 64, 128, 256}) {
        QPixmap image(taille, taille);
        image.fill(Qt::transparent);
        QPainter peintre(&image);
        peintre.setRenderHint(QPainter::Antialiasing);
        peintre.setRenderHint(QPainter::TextAntialiasing);
        peintre.setPen(Qt::NoPen);
        peintre.setBrush(QColor(ThemeManager::NEON));
        peintre.drawRoundedRect(QRectF(0, 0, taille, taille), taille * 0.24, taille * 0.24);

        QFont police;
        police.setBold(true);
        police.setPixelSize(qMax(10, static_cast<int>(taille * 0.72)));
        peintre.setFont(police);
        peintre.setPen(QColor(ThemeManager::PINE));
        peintre.drawText(QRectF(0, 0, taille, taille), Qt::AlignCenter, QStringLiteral("$"));
        peintre.end();
        icone.addPixmap(image);
    }
    return icone;
}

QPixmap IconesNavigation::dessiner(Forme forme, const QColor &couleur)
{
    QPixmap image(static_cast<int>(TAILLE * ECHELLE), static_cast<int>(TAILLE * ECHELLE));
    image.fill(Qt::transparent);
    image.setDevicePixelRatio(ECHELLE);

    QPainter peintre(&image);
    peintre.setRenderHint(QPainter::Antialiasing);
    QPen stylo(couleur, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    peintre.setPen(stylo);
    peintre.setBrush(Qt::NoBrush);

    switch (forme) {
    case Forme::TableauDeBord:
        peintre.drawRoundedRect(QRectF(3, 3, 8, 8), 2, 2);
        peintre.drawRoundedRect(QRectF(13, 3, 8, 8), 2, 2);
        peintre.drawRoundedRect(QRectF(3, 13, 8, 8), 2, 2);
        peintre.drawRoundedRect(QRectF(13, 13, 8, 8), 2, 2);
        break;
    case Forme::Comptes:
        peintre.drawRoundedRect(QRectF(3, 6, 18, 14), 3, 3);
        peintre.drawLine(QPointF(6, 6), QPointF(16, 3));
        peintre.drawRoundedRect(QRectF(14, 10.5, 7, 5), 2, 2);
        break;
    case Forme::Transactions:
        peintre.drawLine(QPointF(4, 8), QPointF(19, 8));
        peintre.drawPolyline(QPolygonF({QPointF(15, 4), QPointF(19, 8), QPointF(15, 12)}));
        peintre.drawLine(QPointF(20, 16), QPointF(5, 16));
        peintre.drawPolyline(QPolygonF({QPointF(9, 12), QPointF(5, 16), QPointF(9, 20)}));
        break;
    case Forme::Categories: {
        peintre.drawPolygon(QPolygonF({QPointF(3, 3), QPointF(12, 3), QPointF(21, 12),
                                       QPointF(12, 21), QPointF(3, 12)}));
        peintre.setBrush(couleur);
        peintre.drawEllipse(QPointF(7.5, 7.5), 1.3, 1.3);
        break;
    }
    case Forme::Budgets:
        peintre.drawEllipse(QPointF(12, 12), 9, 9);
        peintre.setBrush(couleur);
        peintre.drawPie(QRectF(3, 3, 18, 18), 90 * 16, -90 * 16);
        break;
    case Forme::Recurrences: {
        // Fleche circulaire autour d'une horloge : ce qui revient a date fixe.
        peintre.drawArc(QRectF(4, 4, 16, 16), 30 * 16, 300 * 16);
        const QPointF pointe(12 + 8 * qCos(qDegreesToRadians(330.0)),
                             12 - 8 * qSin(qDegreesToRadians(330.0)));
        peintre.drawPolyline(QPolygonF({QPointF(pointe.x() - 3.6, pointe.y() + 1.3), pointe,
                                        QPointF(pointe.x() + 0.5, pointe.y() + 3.9)}));
        peintre.drawPolyline(QPolygonF({QPointF(12, 8), QPointF(12, 12), QPointF(14.5, 13.5)}));
        break;
    }
    case Forme::Objectifs:
        // Cible : trois cercles concentriques.
        peintre.drawEllipse(QPointF(12, 12), 9, 9);
        peintre.drawEllipse(QPointF(12, 12), 5, 5);
        peintre.setBrush(couleur);
        peintre.drawEllipse(QPointF(12, 12), 1.6, 1.6);
        break;
    case Forme::Bourse:
        // Courbe qui monte, terminee par une fleche.
        peintre.drawPolyline(QPolygonF({QPointF(4, 17), QPointF(9, 12), QPointF(13, 15),
                                        QPointF(20, 7)}));
        peintre.drawPolyline(QPolygonF({QPointF(15.5, 7), QPointF(20, 7), QPointF(20, 11.5)}));
        break;
    case Forme::Parametres: {
        peintre.drawEllipse(QPointF(12, 12), 3, 3);
        peintre.drawEllipse(QPointF(12, 12), 6.5, 6.5);
        QPen dent(couleur, 3.0, Qt::SolidLine, Qt::RoundCap);
        peintre.setPen(dent);
        for (int i = 0; i < 8; ++i) {
            const qreal angle = qDegreesToRadians(45.0 * i);
            peintre.drawLine(QPointF(12 + 7.5 * qCos(angle), 12 + 7.5 * qSin(angle)),
                             QPointF(12 + 9.5 * qCos(angle), 12 + 9.5 * qSin(angle)));
        }
        break;
    }
    }
    return image;
}
