#include "ui/widgets/graphiqueprojection.h"

#include "ui/theme/thememanager.h"

#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <algorithm>
#include <cmath>

namespace {
const int HISTORIQUE_AFFICHE = 2 * 252;   // deux ans de seances
}

GraphiqueProjection::GraphiqueProjection(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(260);
}

void GraphiqueProjection::definir(const SerieCours &historique,
                                  const std::vector<Fourchette> &projection, int pasParPoint,
                                  const QString &devise)
{
    m_historique = historique.mid(std::max(0, historique.size() - HISTORIQUE_AFFICHE));
    m_projection = projection;
    m_pasParPoint = std::max(1, pasParPoint);
    m_devise = devise;
    update();
}

void GraphiqueProjection::vider()
{
    m_historique.clear();
    m_projection.clear();
    update();
}

void GraphiqueProjection::paintEvent(QPaintEvent *)
{
    QPainter peintre(this);
    peintre.setRenderHint(QPainter::Antialiasing, true);
    const ThemeManager &theme = ThemeManager::instance();
    const QColor texte = theme.couleurTexte();
    const QColor grille = theme.couleurGrille();
    const QColor neon(ThemeManager::NEON);
    const QLocale francais(QLocale::French);

    if (m_historique.size() < 2) {
        peintre.setPen(texte);
        peintre.drawText(rect(), Qt::AlignCenter | Qt::TextWordWrap,
                         tr("Importez ou téléchargez l'historique de ce titre\n"
                            "pour voir son évolution et sa projection."));
        return;
    }

    // Echelles : l'historique occupe 40 % de la largeur, la projection le reste ;
    // y en echelle logarithmique (une hausse de 10 % a la meme hauteur partout).
    const QRectF zone(76, 16, width() - 76 - 118, height() - 16 - 34);
    const int seancesPassees = m_historique.size() - 1;
    const int seancesFutures = m_projection.empty()
                                   ? 0
                                   : static_cast<int>(m_projection.size() - 1) * m_pasParPoint;
    double minimum = m_historique.first().cloture();
    double maximum = minimum;
    for (const PointCours &point : m_historique) {
        minimum = std::min(minimum, point.cloture());
        maximum = std::max(maximum, point.cloture());
    }
    for (const Fourchette &fourchette : m_projection) {
        minimum = std::min(minimum, fourchette.bas);
        maximum = std::max(maximum, fourchette.haut);
    }
    minimum = std::max(1e-9, minimum * 0.95);
    maximum = std::max(minimum * 1.01, maximum * 1.05);
    const double logMin = std::log(minimum);
    const double logMax = std::log(maximum);
    const double partHistorique = seancesFutures > 0 ? 0.4 : 1.0;
    const double xAujourdhui = zone.left() + partHistorique * zone.width();
    const auto x = [&](double seance) {
        if (seance <= 0.0) {
            return xAujourdhui + seance / std::max(1, seancesPassees) * (xAujourdhui - zone.left());
        }
        return xAujourdhui + seance / std::max(1, seancesFutures) * (zone.right() - xAujourdhui);
    };
    const auto y = [&](double cours) {
        return zone.bottom()
               - (std::log(std::max(cours, minimum)) - logMin) / (logMax - logMin) * zone.height();
    };
    const auto nombre = [&](double valeur) {
        return francais.toString(valeur, 'f', valeur >= 1000 ? 0 : 2);
    };

    // Grille horizontale et graduations.
    QFont petite = font();
    if (petite.pointSizeF() > 8.0) {
        petite.setPointSizeF(petite.pointSizeF() - 1.0);
    }
    peintre.setFont(petite);
    for (int i = 0; i <= 4; ++i) {
        const double valeur = std::exp(logMin + (logMax - logMin) * i / 4.0);
        const double ligne = y(valeur);
        peintre.setPen(QPen(grille, 1));
        peintre.drawLine(QPointF(zone.left(), ligne), QPointF(zone.right(), ligne));
        peintre.setPen(texte);
        peintre.drawText(QRectF(0, ligne - 9, zone.left() - 8, 18), Qt::AlignRight | Qt::AlignVCenter,
                         nombre(valeur));
    }

    // Eventail de la projection : zone entre pessimiste et optimiste, puis mediane.
    if (m_projection.size() >= 2) {
        QPolygonF eventail;
        for (std::size_t k = 0; k < m_projection.size(); ++k) {
            eventail << QPointF(x(static_cast<double>(k) * m_pasParPoint), y(m_projection[k].haut));
        }
        for (std::size_t k = m_projection.size(); k-- > 0;) {
            eventail << QPointF(x(static_cast<double>(k) * m_pasParPoint), y(m_projection[k].bas));
        }
        QColor remplissage = neon;
        remplissage.setAlpha(55);
        peintre.setPen(Qt::NoPen);
        peintre.setBrush(remplissage);
        peintre.drawPolygon(eventail);

        QPainterPath mediane;
        mediane.moveTo(x(0), y(m_projection.front().mediane));
        for (std::size_t k = 1; k < m_projection.size(); ++k) {
            mediane.lineTo(x(static_cast<double>(k) * m_pasParPoint), y(m_projection[k].mediane));
        }
        peintre.setBrush(Qt::NoBrush);
        peintre.setPen(QPen(neon, 2.2, Qt::DashLine, Qt::RoundCap));
        peintre.drawPath(mediane);

        // Etiquettes a droite : trois scenarios a l'horizon.
        const Fourchette &finale = m_projection.back();
        const QStringList noms{tr("Optimiste"), tr("Médian"), tr("Pessimiste")};
        const double valeurs[3] = {finale.haut, finale.mediane, finale.bas};
        double dernierY = -100.0;
        for (int i = 0; i < 3; ++i) {
            const double position = std::min(std::max({y(valeurs[i]), dernierY + 30.0, 16.0}),
                                             height() - 16.0);
            dernierY = position;
            peintre.setPen(i == 1 ? neon.darker(130) : texte);
            peintre.drawText(QRectF(zone.right() + 8, position - 15, 112, 30),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             QStringLiteral("%1\n%2 %3").arg(noms.at(i), nombre(valeurs[i]), m_devise));
        }
    }

    // Historique.
    QPainterPath courbe;
    for (int i = 0; i < m_historique.size(); ++i) {
        const QPointF point(x(i - seancesPassees), y(m_historique.at(i).cloture()));
        if (i == 0) {
            courbe.moveTo(point);
        } else {
            courbe.lineTo(point);
        }
    }
    peintre.setPen(QPen(texte, 1.6));
    peintre.drawPath(courbe);

    // Repere « aujourd'hui » et dates.
    peintre.setPen(QPen(grille.darker(140), 1, Qt::DashLine));
    peintre.drawLine(QPointF(x(0), zone.top()), QPointF(x(0), zone.bottom()));
    peintre.setPen(texte);
    const QRectF bas(zone.left(), zone.bottom() + 6, zone.width(), 22);
    peintre.drawText(bas, Qt::AlignLeft | Qt::AlignVCenter,
                     m_historique.first().date().toString(QStringLiteral("MM/yyyy")));
    peintre.drawText(QRectF(x(0) - 60, bas.top(), 120, bas.height()), Qt::AlignCenter,
                     tr("Aujourd'hui"));
    if (seancesFutures > 0) {
        const int annees = qMax(1, qRound(seancesFutures / 252.0));
        peintre.drawText(bas, Qt::AlignRight | Qt::AlignVCenter,
                         annees == 1 ? tr("dans 1 an") : tr("dans %1 ans").arg(annees));
    }
}
