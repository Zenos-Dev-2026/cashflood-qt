#include "ui/widgets/messagetablevide.h"

#include "ui/theme/thememanager.h"

#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QCoreApplication>
#include <QEvent>
#include <QPainter>
#include <QVariant>

namespace {
const char PROPRIETE_MESSAGE[] = "messageTableVide";
} // namespace

MessageTableVide::MessageTableVide(QAbstractItemView *vue)
    : QObject(vue)
    , m_vue(vue)
{
}

void MessageTableVide::installer(QAbstractItemView *vue, const QString &message)
{
    if (!vue) {
        return;
    }
    // Pas de findChild<MessageTableVide *> : sans Q_OBJECT, il trouverait n'importe quel enfant.
    const bool dejaInstalle = vue->property(PROPRIETE_MESSAGE).isValid();
    vue->setProperty(PROPRIETE_MESSAGE, message);
    if (!dejaInstalle) {
        vue->viewport()->installEventFilter(new MessageTableVide(vue));
    }
    vue->viewport()->update();
}

void MessageTableVide::definirMessage(QAbstractItemView *vue, const QString &message)
{
    if (vue && vue->property(PROPRIETE_MESSAGE).toString() != message) {
        vue->setProperty(PROPRIETE_MESSAGE, message);
        vue->viewport()->update();
    }
}

bool MessageTableVide::eventFilter(QObject *objet, QEvent *evenement)
{
    if (m_enCours || evenement->type() != QEvent::Paint || objet != m_vue->viewport()
        || (m_vue->model() && m_vue->model()->rowCount() > 0)) {
        return QObject::eventFilter(objet, evenement);
    }
    const QString message = m_vue->property(PROPRIETE_MESSAGE).toString();
    if (message.isEmpty()) {
        return QObject::eventFilter(objet, evenement);
    }
    // La feuille de style peint le fond du tableau pendant son propre dessin :
    // on laisse d'abord le tableau se dessiner, puis on ecrit le message par-dessus.
    m_enCours = true;
    QCoreApplication::sendEvent(m_vue->viewport(), evenement);
    m_enCours = false;

    QPainter peintre(m_vue->viewport());
    peintre.setPen(ThemeManager::instance().couleurTexteDoux());
    peintre.setFont(m_vue->font());
    const QRect zone = m_vue->viewport()->rect().adjusted(48, 24, -48, -24);
    peintre.drawText(zone, Qt::AlignCenter | Qt::TextWordWrap, message);
    return true;
}
