#ifndef TELECHARGEURCOURS_H
#define TELECHARGEURCOURS_H

#include "bourse/pointcours.h"

#include <QObject>
#include <QPointer>

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

/**
 * @brief Telecharge l'historique quotidien d'un titre depuis Stooq (gratuit, sans cle).
 *
 * L'appel est asynchrone : l'interface reste utilisable et le resultat arrive par
 * le signal termine() ou echec(). Sans internet ou sans OpenSSL (indispensable au
 * HTTPS avec Qt 5.12 sous Windows), l'import CSV reste disponible.
 */
class TelechargeurCours final : public QObject
{
    Q_OBJECT

public:
    explicit TelechargeurCours(QObject *parent = nullptr);

    /** @param symbole symbole Stooq : « aapl.us », « mc.fr », « ^spx »... */
    void telecharger(const QString &symbole);
    bool estOccupe() const { return !m_reponse.isNull(); }

signals:
    void termine(const SerieCours &serie);
    void echec(const QString &message);

private:
    void traiterReponse();

    QNetworkAccessManager *m_reseau;
    QTimer *m_delai;
    QPointer<QNetworkReply> m_reponse;
    QString m_symbole;
};

#endif // TELECHARGEURCOURS_H
