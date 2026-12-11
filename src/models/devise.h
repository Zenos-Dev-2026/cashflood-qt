#ifndef DEVISE_H
#define DEVISE_H

#include <QString>

/** @brief Une monnaie : code ISO 4217 (XOF, EUR, USD...), nom, symbole et nombre de decimales. */
class Devise
{
public:
    Devise(const QString &code = QString(), const QString &nom = QString(),
           const QString &symbole = QString(), int decimales = 2);

    QString code() const { return m_code; }
    QString nom() const { return m_nom; }
    QString symbole() const { return m_symbole; }
    int decimales() const { return m_decimales; }
    /** @brief Texte pour une liste : « USD — Dollar des États-Unis ». */
    QString libelle() const;

    /** @brief Code de la monnaie de reference de l'application : le franc CFA (XOF). */
    static QString reference();

private:
    QString m_code;
    QString m_nom;
    QString m_symbole;
    int m_decimales;
};

#endif // DEVISE_H
