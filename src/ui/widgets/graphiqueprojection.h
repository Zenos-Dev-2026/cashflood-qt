#ifndef GRAPHIQUEPROJECTION_H
#define GRAPHIQUEPROJECTION_H

#include "bourse/pointcours.h"
#include "bourse/simulateurmontecarlo.h"

#include <QWidget>

#include <vector>

/**
 * @brief Graphique « en eventail » : l'historique du cours puis, a partir
 * d'aujourd'hui, la fourchette des cours possibles (zone verte) et la mediane.
 * Dessine avec QPainter, aux couleurs du theme actif.
 */
class GraphiqueProjection final : public QWidget
{
    Q_OBJECT

public:
    explicit GraphiqueProjection(QWidget *parent = nullptr);

    /**
     * @param historique cours passes (seuls les deux derniers ans sont affiches)
     * @param projection fourchettes, la premiere etant le cours d'aujourd'hui
     * @param pasParPoint seances de bourse entre deux fourchettes
     */
    void definir(const SerieCours &historique, const std::vector<Fourchette> &projection,
                 int pasParPoint, const QString &devise);
    void vider();

protected:
    void paintEvent(QPaintEvent *evenement) override;

private:
    SerieCours m_historique;
    std::vector<Fourchette> m_projection;
    int m_pasParPoint = 1;
    QString m_devise;
};

#endif // GRAPHIQUEPROJECTION_H
