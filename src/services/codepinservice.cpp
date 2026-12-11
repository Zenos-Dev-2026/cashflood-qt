#include "services/codepinservice.h"

#include "core/validationexception.h"

#include <QCryptographicHash>
#include <QObject>
#include <QRandomGenerator>
#include <QSettings>

namespace {
const char *const CLE_EMPREINTE = "securite/pinEmpreinte";
const char *const CLE_SEL = "securite/pinSel";
const char *const CLE_VERSION = "securite/pinVersion";   // absente : ancienne empreinte (1 tour)
const int VERSION_ACTUELLE = 2;
} // namespace

bool CodePinService::estActive() const
{
    return !QSettings().value(QLatin1String(CLE_EMPREINTE)).toString().isEmpty();
}

bool CodePinService::estFormatValide(const QString &pin)
{
    if (pin.size() < LONGUEUR_MIN || pin.size() > LONGUEUR_MAX) {
        return false;
    }
    for (const QChar caractere : pin) {
        if (caractere < QLatin1Char('0') || caractere > QLatin1Char('9')) {
            return false;
        }
    }
    return true;
}

void CodePinService::definir(const QString &pin)
{
    if (!estFormatValide(pin)) {
        throw ValidationException(QObject::tr("Le code PIN doit contenir de %1 à %2 chiffres.")
                                      .arg(LONGUEUR_MIN)
                                      .arg(LONGUEUR_MAX));
    }
    // Nouveau sel a chaque changement : deux installations au meme PIN n'ont pas la meme empreinte.
    QByteArray sel(16, Qt::Uninitialized);
    for (char &octet : sel) {
        octet = static_cast<char>(QRandomGenerator::system()->bounded(256));
    }
    const QString selTexte = QString::fromLatin1(sel.toHex());
    QSettings reglages;
    reglages.setValue(QLatin1String(CLE_SEL), selTexte);
    reglages.setValue(QLatin1String(CLE_EMPREINTE), empreinteRenforcee(selTexte, pin));
    reglages.setValue(QLatin1String(CLE_VERSION), VERSION_ACTUELLE);
}

bool CodePinService::verifier(const QString &pin) const
{
    QSettings reglages;
    const QString attendue = reglages.value(QLatin1String(CLE_EMPREINTE)).toString();
    if (attendue.isEmpty() || !estFormatValide(pin)) {
        return false;
    }
    const QString sel = reglages.value(QLatin1String(CLE_SEL)).toString();
    // Un PIN enregistre par une version precedente reste valable tant qu'il n'est pas redefini.
    const bool renforce = reglages.value(QLatin1String(CLE_VERSION), 1).toInt() >= VERSION_ACTUELLE;
    return (renforce ? empreinteRenforcee(sel, pin) : empreinte(sel, pin)) == attendue;
}

void CodePinService::desactiver()
{
    QSettings reglages;
    reglages.remove(QLatin1String(CLE_EMPREINTE));
    reglages.remove(QLatin1String(CLE_SEL));
    reglages.remove(QLatin1String(CLE_VERSION));
}

QString CodePinService::empreinteRenforcee(const QString &sel, const QString &pin)
{
    const QByteArray selOctets = sel.toUtf8();
    QByteArray valeur = QCryptographicHash::hash(selOctets + pin.toUtf8(), QCryptographicHash::Sha256);
    for (int tour = 1; tour < ITERATIONS; ++tour) {
        valeur = QCryptographicHash::hash(valeur + selOctets, QCryptographicHash::Sha256);
    }
    return QString::fromLatin1(valeur.toHex());
}

QString CodePinService::empreinte(const QString &sel, const QString &pin)
{
    return QString::fromLatin1(
        QCryptographicHash::hash((sel + pin).toUtf8(), QCryptographicHash::Sha256).toHex());
}
