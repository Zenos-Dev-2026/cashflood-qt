#ifndef POINTCOURS_H
#define POINTCOURS_H

#include <QDate>
#include <QVector>

/** @brief Cours de cloture d'un titre a une date. */
class PointCours
{
public:
    PointCours(const QDate &date = QDate(), double cloture = 0.0) : m_date(date), m_cloture(cloture) {}

    QDate date() const { return m_date; }
    double cloture() const { return m_cloture; }
    bool estValide() const { return m_date.isValid() && m_cloture > 0.0; }

private:
    QDate m_date;
    double m_cloture;
};

using SerieCours = QVector<PointCours>;

#endif // POINTCOURS_H
