#include "models/devise.h"

Devise::Devise(const QString &code, const QString &nom, const QString &symbole, int decimales)
    : m_code(code.toUpper()), m_nom(nom), m_symbole(symbole.isEmpty() ? code : symbole),
      m_decimales(decimales)
{
}

QString Devise::libelle() const
{
    return m_nom.isEmpty() ? m_code : QStringLiteral("%1 — %2").arg(m_code, m_nom);
}

QString Devise::reference()
{
    return QStringLiteral("XOF");
}
