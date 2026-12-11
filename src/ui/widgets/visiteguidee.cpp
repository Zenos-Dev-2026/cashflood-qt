#include "ui/widgets/visiteguidee.h"

#include "ui/theme/thememanager.h"

#include <QEasingCurve>
#include <QEvent>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>

namespace {
const int MARGE_DECOUPE = 8;    // espace entre l'element et le bord de la decoupe
const int LARGEUR_BULLE = 380;
const int ECART_BULLE = 22;
}

VisiteGuidee::VisiteGuidee(QWidget *fenetre, const QVector<EtapeVisite> &etapes)
    : QWidget(fenetre)
    , m_etapes(etapes)
    , m_animation(new QVariantAnimation(this))
    , m_bulle(new QFrame(this))
    , m_compteur(new QLabel(m_bulle))
    , m_titre(new QLabel(m_bulle))
    , m_texte(new QLabel(m_bulle))
    , m_boutonPasser(new QPushButton(tr("Passer"), m_bulle))
    , m_boutonPrecedent(new QPushButton(tr("Précédent"), m_bulle))
    , m_boutonSuivant(new QPushButton(tr("Suivant"), m_bulle))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setFocusPolicy(Qt::StrongFocus);
    setGeometry(fenetre->rect());
    fenetre->installEventFilter(this);   // suit les redimensionnements de la fenetre

    // --- Bulle d'explication
    m_bulle->setObjectName(QStringLiteral("bulleVisite"));
    m_bulle->setFixedWidth(LARGEUR_BULLE);
    m_compteur->setObjectName(QStringLiteral("etapeVisite"));
    m_titre->setObjectName(QStringLiteral("titreVisite"));
    m_texte->setObjectName(QStringLiteral("texteVisite"));
    m_titre->setWordWrap(true);
    m_texte->setWordWrap(true);
    m_boutonPasser->setObjectName(QStringLiteral("boutonPasserVisite"));
    m_boutonSuivant->setObjectName(QStringLiteral("boutonPrincipal"));
    for (QPushButton *bouton : {m_boutonPasser, m_boutonPrecedent, m_boutonSuivant}) {
        bouton->setCursor(Qt::PointingHandCursor);
    }

    auto *boutons = new QHBoxLayout();
    boutons->addWidget(m_boutonPasser);
    boutons->addStretch();
    boutons->addWidget(m_boutonPrecedent);
    boutons->addWidget(m_boutonSuivant);

    auto *disposition = new QVBoxLayout(m_bulle);
    disposition->setContentsMargins(22, 18, 22, 18);
    disposition->setSpacing(8);
    disposition->addWidget(m_compteur);
    disposition->addWidget(m_titre);
    disposition->addWidget(m_texte);
    disposition->addSpacing(6);
    disposition->addLayout(boutons);

    auto *ombre = new QGraphicsDropShadowEffect(m_bulle);
    ombre->setBlurRadius(36);
    ombre->setOffset(0, 10);
    ombre->setColor(QColor(0, 0, 0, 110));
    m_bulle->setGraphicsEffect(ombre);

    connect(m_boutonSuivant, &QPushButton::clicked, this, &VisiteGuidee::suivante);
    connect(m_boutonPrecedent, &QPushButton::clicked, this, &VisiteGuidee::precedente);
    connect(m_boutonPasser, &QPushButton::clicked, this, &VisiteGuidee::passer);

    // --- Glissement de la decoupe d'un element a l'autre
    m_animation->setDuration(420);
    m_animation->setEasingCurve(QEasingCurve::InOutCubic);
    connect(m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &valeur) {
        m_decoupe = valeur.toRectF();
        update();
    });
}

void VisiteGuidee::demarrer()
{
    show();
    raise();
    setFocus();
    afficherEtape(0);
}

void VisiteGuidee::afficherEtape(int index)
{
    if (index < 0 || index >= m_etapes.size()) {
        return;
    }
    m_index = index;
    const EtapeVisite &etape = m_etapes.at(index);

    m_compteur->setText(tr("ÉTAPE %1 SUR %2").arg(index + 1).arg(m_etapes.size()));
    m_titre->setText(etape.titre);
    m_texte->setText(etape.texte);
    m_boutonPrecedent->setVisible(index > 0);
    m_boutonSuivant->setText(index == m_etapes.size() - 1 ? tr("Terminer") : tr("Suivant"));

    if (etape.preparer) {
        etape.preparer();   // ex. ouvrir la page concernee
    }
    // Laisse la page s'afficher et se mettre en page avant de mesurer la cible.
    QTimer::singleShot(90, this, &VisiteGuidee::actualiser);
}

void VisiteGuidee::actualiser()
{
    if (m_index < 0) {
        return;
    }
    const EtapeVisite &etape = m_etapes.at(m_index);
    const QRect cible = etape.cible ? etape.cible() : QRect();
    const QRectF arrivee = cible.isNull()
            ? QRectF()
            : QRectF(cible.adjusted(-MARGE_DECOUPE, -MARGE_DECOUPE, MARGE_DECOUPE, MARGE_DECOUPE));

    m_animation->stop();
    if (m_decoupe.isNull() || arrivee.isNull()) {
        m_decoupe = arrivee;   // pas de glissement depuis ou vers le centre
        update();
    } else {
        m_animation->setStartValue(m_decoupe);
        m_animation->setEndValue(arrivee);
        m_animation->start();
    }
    placerBulle(arrivee.toRect());
}

void VisiteGuidee::placerBulle(const QRect &cible)
{
    m_bulle->adjustSize();
    const int largeur = m_bulle->width();
    const int hauteur = m_bulle->height();
    QPoint position;

    if (cible.isNull()) {
        position = QPoint((width() - largeur) / 2, (height() - hauteur) / 2);
    } else if (cible.right() + ECART_BULLE + largeur < width() && cible.left() < width() / 3) {
        // Cible a gauche (barre laterale) : bulle a sa droite.
        position = QPoint(cible.right() + ECART_BULLE, cible.top());
    } else if (cible.bottom() + ECART_BULLE + hauteur < height()) {
        position = QPoint(cible.left(), cible.bottom() + ECART_BULLE);   // en dessous
    } else {
        position = QPoint(cible.left(), cible.top() - ECART_BULLE - hauteur);   // au-dessus
    }

    // Toujours entierement visible dans la fenetre.
    position.setX(qBound(16, position.x(), qMax(16, width() - largeur - 16)));
    position.setY(qBound(16, position.y(), qMax(16, height() - hauteur - 16)));
    m_bulle->move(position);
    m_bulle->raise();
}

void VisiteGuidee::paintEvent(QPaintEvent *)
{
    QPainter peintre(this);
    peintre.setRenderHint(QPainter::Antialiasing);

    QPainterPath voile;
    voile.addRect(QRectF(rect()));
    if (!m_decoupe.isNull()) {
        QPainterPath decoupe;
        decoupe.addRoundedRect(m_decoupe, 12, 12);
        voile = voile.subtracted(decoupe);
    }
    peintre.fillPath(voile, QColor(0, 20, 24, 175));

    if (!m_decoupe.isNull()) {
        peintre.setPen(QPen(QColor(ThemeManager::NEON), 2.5));
        peintre.setBrush(Qt::NoBrush);
        peintre.drawRoundedRect(m_decoupe, 12, 12);
    }
}

void VisiteGuidee::keyPressEvent(QKeyEvent *evenement)
{
    switch (evenement->key()) {
    case Qt::Key_Escape:
        passer();
        break;
    case Qt::Key_Right:
    case Qt::Key_Return:
    case Qt::Key_Enter:
        suivante();
        break;
    case Qt::Key_Left:
        precedente();
        break;
    default:
        QWidget::keyPressEvent(evenement);
    }
}

bool VisiteGuidee::eventFilter(QObject *objet, QEvent *evenement)
{
    if (objet == parentWidget() && evenement->type() == QEvent::Resize) {
        setGeometry(parentWidget()->rect());
        actualiser();
    }
    return QWidget::eventFilter(objet, evenement);
}

void VisiteGuidee::suivante()
{
    if (m_index >= m_etapes.size() - 1) {
        fermer(true);
    } else {
        afficherEtape(m_index + 1);
    }
}

void VisiteGuidee::precedente()
{
    afficherEtape(m_index - 1);
}

void VisiteGuidee::passer()
{
    fermer(false);
}

void VisiteGuidee::fermer(bool complete)
{
    parentWidget()->removeEventFilter(this);
    emit terminee(complete);
    close();   // WA_DeleteOnClose : le widget se detruit
}
