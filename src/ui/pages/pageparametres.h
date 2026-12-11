#ifndef PAGEPARAMETRES_H
#define PAGEPARAMETRES_H

#include "services/codepinservice.h"
#include "ui/pagebase.h"

#include <QVector>

class ConstructeurRapport;
class ConvertisseurDevises;
class TransactionService;
class QComboBox;
class QDateEdit;
class QGridLayout;
class QLabel;
class QPushButton;
class QResizeEvent;
class SauvegardeService;

/**
 * @brief Page Parametres : rapport mensuel PDF, sauvegarde et restauration,
 * devises, code PIN, apparence, raccourcis et reinitialisation des donnees.
 *
 * La reinitialisation vide la base puis remet les categories par defaut
 * (DatabaseManager::reinitialiserDonnees). Elle demande deux confirmations.
 * Apres une reinitialisation ou une restauration reussie, la page emet
 * donneesReinitialisees() pour que MainWindow rafraichisse toutes les pages.
 */
class PageParametres final : public PageBase
{
    Q_OBJECT

public:
    /**
     * @param constructeur calcule le bilan d'un mois (non possede).
     * @param sauvegardes sauvegarde et restauration de la base (non possede).
     */
    PageParametres(const ConstructeurRapport *constructeur, SauvegardeService *sauvegardes,
                   ConvertisseurDevises *devises, const TransactionService *transactions,
                   QWidget *parent = nullptr);

    void rafraichir() override;
    QString titre() const override;

signals:
    /** @brief Emis apres une reinitialisation ou une restauration reussie. */
    void donneesReinitialisees();
    /** @brief Emis quand l'utilisateur demande a revoir la visite guidee. */
    void visiteDemandee();

private slots:
    void reinitialiser();
    /** @brief Applique le theme choisi dans la liste (Clair ou Sombre). */
    void changerTheme(int index);
    /** @brief Construit le bilan du mois choisi et l'enregistre en PDF. */
    void genererRapport();
    /** @brief Copie la base dans un fichier choisi par l'utilisateur. */
    void sauvegarder();
    /** @brief Remplace les donnees par celles d'une sauvegarde, apres confirmation. */
    void restaurer();
    /** @brief Definit ou change le code PIN (le code actuel est redemande). */
    void changerCodePin();
    /** @brief Retire le code PIN apres confirmation du code actuel. */
    void desactiverCodePin();

protected:
    /** @brief Passe a une seule colonne quand la fenetre est etroite. */
    void resizeEvent(QResizeEvent *evenement) override;

private:
    /** @brief Range les groupes sur une ou deux colonnes. */
    void disposerGroupes(int colonnes);
    QWidget *construireGroupeRapport();
    QWidget *construireGroupeSauvegarde();
    QWidget *construireGroupeApparence();
    QWidget *construireGroupeRaccourcis();
    QWidget *construireGroupeReinitialisation();
    QWidget *construireGroupeSecurite();
    QWidget *construireGroupeDevises();
    /** @brief Patrimoine total en FCFA et dans la devise d'affichage choisie. */
    void afficherPatrimoine();
    /** @brief Met a jour le texte et les boutons du groupe Securite. */
    void afficherEtatCodePin();
    /** @brief Redemande le code actuel ; vrai s'il est correct (ou s'il n'y en a pas). */
    bool confirmerCodeActuel();
    /** @brief Affiche la date de la derniere sauvegarde (memorisee dans QSettings). */
    void afficherDerniereSauvegarde();

    const ConstructeurRapport *m_constructeur;
    SauvegardeService *m_sauvegardes;
    QComboBox *m_theme;
    QDateEdit *m_moisRapport;
    QLabel *m_derniereSauvegarde;
    ConvertisseurDevises *m_devises;
    const TransactionService *m_transactions;
    QComboBox *m_deviseAffichage;
    QLabel *m_patrimoine;
    QLabel *m_patrimoineConverti;
    CodePinService m_pins;
    QLabel *m_etatPin;
    QPushButton *m_boutonPin;
    QPushButton *m_boutonRetirerPin;
    QGridLayout *m_grille = nullptr;
    /** @brief Groupes ranges deux par deux, puis ceux qui occupent toute la largeur. */
    QVector<QWidget *> m_groupes;
    QVector<QWidget *> m_groupesLargeur;
    int m_colonnes = 0;
};

#endif // PAGEPARAMETRES_H
