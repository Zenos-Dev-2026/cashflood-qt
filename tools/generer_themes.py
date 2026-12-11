"""Génère resources/styles/clair.qss et sombre.qss à partir d'un seul gabarit.

Palette de marque Qt (qt.io/brand/development/brand-colors) :
    Neon #2CDE85 et Pine #00414A, couleurs dominantes ; aplats unis, pas de dégradés.
Usage : python tools/generer_themes.py  (sans Python : node tools/generer_themes.mjs)
"""
from pathlib import Path

NEON, PINE = "#2CDE85", "#00414A"
# Orange d'alerte commun (budgets, cartes, rapport PDF) : voir aussi ThemeManager::couleurAlerte().
ALERTE = "#E68A00"

# Échelle d'arrondis, à respecter partout : indicateurs (cases, poignées) 4 px,
# contrôles (boutons, champs, onglets, navigation) 8 px, conteneurs (cartes, groupes,
# tableaux, zones) 12 px, barres de progression en pilule.

THEMES = {
    "clair": dict(
        fond="#F4F7F7", surface="#FFFFFF", surfaceAlt="#F7FAFA", texte="#14262A", texteDoux="#5B6E72",
        bordure="#D6E0E1", bordureForte="#B7C9CB", laterale=PINE, lateraleTexte="#D9ECEC",
        lateraleSurvol="#0B525C", entete="#E6EFEF", enteteTexte=PINE, selection="#D4F7E6",
        selectionTexte=PINE, survol="#EEFBF4", titre=PINE, desactive="#A9B6B8",
        danger="#B42318", dangerFond="#FDECEA", accentPine=PINE, barreFond="#E3EAEB", scrollPoignee="#B7C9CB",
        focus=PINE, focusSurAccent=PINE, alerte=ALERTE,
    ),
    "sombre": dict(
        fond="#00262B", surface="#00323A", surfaceAlt="#002D34", texte="#E3F1F1", texteDoux="#93AFB3",
        bordure="#12505A", bordureForte="#1D6570", laterale="#001C20", lateraleTexte="#B9D3D5",
        lateraleSurvol="#003A42", entete="#003E47", enteteTexte="#E3F1F1", selection="#0E5A4A",
        selectionTexte="#FFFFFF", survol="#003F48", titre=NEON, desactive="#4E6E73",
        danger="#FF7B72", dangerFond="#3A1C1C", accentPine="#5FA8B0", barreFond="#003E47", scrollPoignee="#1D6570",
        focus=NEON, focusSurAccent="#E3F1F1", alerte=ALERTE,
    ),
}

GABARIT = """/* Ca$hfl00d — thème {nom}, généré par tools/generer_themes.py (ne pas modifier à la main).
   Hommage à Qt : couleurs de marque Neon {NEON} et Pine {PINE}. */

QMainWindow, QDialog, QWidget#zoneContenu, QStackedWidget > QWidget {{
    background-color: {fond};
    color: {texte};
}}

QWidget {{
    color: {texte};
}}

/* ---------- Barre latérale ---------- */
QWidget#barreLaterale {{
    background-color: {laterale};
}}
QLabel#logo {{
    color: #FFFFFF;
    font-size: 20pt;
    font-weight: 700;
    padding: 4px 6px 0 6px;
}}
QLabel#sousTitre {{
    color: {lateraleTexte};
    font-size: 9pt;
    padding: 0 6px 14px 6px;
}}
QLabel#mentionQt {{
    color: {lateraleTexte};
    font-size: 8pt;
    padding: 6px;
}}
QListWidget#navigation {{
    background: transparent;
    border: none;
    outline: 0;
    color: {lateraleTexte};
    font-size: 11pt;
}}
QListWidget#navigation::item {{
    padding: 11px 12px;
    margin: 2px 0;
    border-radius: 8px;
}}
QListWidget#navigation::item:hover {{
    background-color: {lateraleSurvol};
    color: #FFFFFF;
}}
QListWidget#navigation::item:selected {{
    background-color: {NEON};
    color: {PINE};
    font-weight: 700;
}}

/* ---------- En-tête de page ---------- */
QLabel#titrePage {{
    color: {titre};
    font-size: 20pt;
    font-weight: 700;
    padding: 4px 0 8px 0;
}}

QLabel#datePage {{
    color: {texteDoux};
    font-size: 11pt;
}}
QLabel#titreSection {{
    color: {titre};
    font-size: 12pt;
    font-weight: 700;
    padding-top: 4px;
}}

/* ---------- Cartes d'indicateurs (tableau de bord) ---------- */
QFrame#carteIndicateur {{
    background-color: {surface};
    border: 1px solid {bordure};
    border-top: 4px solid {NEON};
    border-radius: 12px;
}}
QFrame#carteIndicateur[accent="pine"] {{
    border-top: 4px solid {accentPine};
}}
QFrame#carteIndicateur[accent="alerte"] {{
    border-top: 4px solid {alerte};
}}
QFrame#carteIndicateur[accent="danger"] {{
    border-top: 4px solid {danger};
}}
QLabel#titreIndicateur {{
    color: {texteDoux};
    font-size: 10pt;
    font-weight: 600;
    background: transparent;
    border: none;
}}
QLabel#valeurIndicateur {{
    color: {texte};
    font-size: 24pt;
    font-weight: 700;
    background: transparent;
    border: none;
}}
QFrame#carteIndicateur[accent="danger"] QLabel#valeurIndicateur {{
    color: {danger};
}}
QLabel#detailIndicateur {{
    color: {texteDoux};
    font-size: 9pt;
    background: transparent;
    border: none;
}}

/* ---------- Visite guidée ---------- */
QFrame#bulleVisite {{
    background-color: {surface};
    border: 2px solid {NEON};
    border-radius: 12px;
}}
QLabel#etapeVisite {{
    color: {titre};
    font-size: 8pt;
    font-weight: 700;
    background: transparent;
    border: none;
}}
QLabel#titreVisite {{
    color: {texte};
    font-size: 15pt;
    font-weight: 700;
    background: transparent;
    border: none;
}}
QLabel#texteVisite {{
    color: {texteDoux};
    font-size: 10pt;
    background: transparent;
    border: none;
}}
QPushButton#boutonPasserVisite {{
    background: transparent;
    border: none;
    color: {texteDoux};
    padding: 7px 4px;
}}
QPushButton#boutonPasserVisite:hover {{
    color: {texte};
    text-decoration: underline;
}}
QPushButton#boutonAide {{
    background: transparent;
    border: 1px solid {lateraleSurvol};
    color: {lateraleTexte};
    border-radius: 8px;
    padding: 8px 12px;
    margin-bottom: 8px;
    text-align: left;
}}
QPushButton#boutonAide:hover {{
    border-color: {NEON};
    color: #FFFFFF;
}}

/* ---------- Boutons ---------- */
QPushButton {{
    background-color: {surface};
    color: {texte};
    border: 1px solid {bordureForte};
    border-radius: 8px;
    padding: 7px 16px;
    min-height: 18px;
}}
QPushButton:hover {{
    border-color: {NEON};
    background-color: {survol};
}}
QPushButton:pressed {{
    background-color: {selection};
}}
QPushButton:disabled {{
    color: {desactive};
    border-color: {bordure};
    background-color: {surfaceAlt};
}}
QPushButton:default {{
    background-color: {NEON};
    color: {PINE};
    border: 1px solid {NEON};
    font-weight: 700;
    padding: 7px 20px;
}}
QPushButton:default:hover {{
    background-color: #25C877;
    border-color: #25C877;
}}
QPushButton#boutonPrincipal, QPushButton[role="principal"] {{
    background-color: {NEON};
    color: {PINE};
    border: 1px solid {NEON};
    font-weight: 700;
    padding: 8px 20px;
}}
QPushButton#boutonPrincipal:hover, QPushButton[role="principal"]:hover {{
    background-color: #25C877;
    border-color: #25C877;
}}
QPushButton#boutonPrincipal:pressed, QPushButton[role="principal"]:pressed {{
    background-color: #1FAF67;
}}
/* Focus clavier : bordure de 2 px (le rembourrage perd 1 px pour ne rien décaler). */
QPushButton:focus {{
    border: 2px solid {focus};
    padding: 6px 15px;
}}
QPushButton:default:focus {{
    border: 2px solid {focusSurAccent};
    padding: 6px 19px;
}}
QPushButton#boutonPrincipal:focus, QPushButton[role="principal"]:focus {{
    border: 2px solid {focusSurAccent};
    padding: 7px 19px;
}}
QPushButton#boutonSuppression {{
    color: {danger};
}}
QPushButton#boutonSuppression:hover {{
    background-color: {dangerFond};
    border-color: {danger};
}}
QPushButton#boutonSuppression:disabled {{
    color: {desactive};
}}
QPushButton#boutonFiltres:checked {{
    background-color: {selection};
    color: {selectionTexte};
    border-color: {NEON};
    font-weight: 700;
}}
QPushButton#boutonDanger {{
    background-color: {dangerFond};
    color: {danger};
    border: 1px solid {danger};
    font-weight: 700;
}}
QPushButton#boutonSuppression:focus, QPushButton#boutonDanger:focus {{
    border: 2px solid {focus};
    padding: 6px 15px;
}}
QPushButton#boutonDanger:hover {{
    background-color: {danger};
    color: #FFFFFF;
}}

/* ---------- Champs de saisie ---------- */
QLineEdit, QComboBox, QDateEdit, QSpinBox, QDoubleSpinBox, QTextEdit, QPlainTextEdit {{
    background-color: {surface};
    color: {texte};
    border: 1px solid {bordureForte};
    border-radius: 8px;
    padding: 5px 8px;
    selection-background-color: {NEON};
    selection-color: {PINE};
}}
QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus,
QTextEdit:focus, QPlainTextEdit:focus {{
    border: 2px solid {focus};
    padding: 4px 7px;
}}
QLineEdit:disabled, QComboBox:disabled, QDateEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled {{
    color: {desactive};
    background-color: {surfaceAlt};
}}
QSpinBox::up-button, QSpinBox::down-button,
QDoubleSpinBox::up-button, QDoubleSpinBox::down-button {{
    width: 0;
    border: none;
}}
QComboBox::drop-down, QDateEdit::drop-down {{
    border: none;
    width: 24px;
}}
QComboBox::down-arrow, QDateEdit::down-arrow {{
    image: url(:/icones/chevron_bas_{nom}.png);
    width: 12px;
    height: 8px;
}}
QComboBox::down-arrow:disabled, QDateEdit::down-arrow:disabled {{
    image: none;
}}
QDateEdit::up-button, QDateEdit::down-button {{
    subcontrol-origin: border;
    width: 22px;
    border: none;
    background: transparent;
}}
QDateEdit::up-button {{
    subcontrol-position: top right;
}}
QDateEdit::down-button {{
    subcontrol-position: bottom right;
}}
QDateEdit::up-arrow {{
    image: url(:/icones/chevron_haut_{nom}.png);
    width: 10px;
    height: 7px;
}}
QDateEdit::up-button:hover, QDateEdit::down-button:hover {{
    background-color: {survol};
}}
QComboBox QAbstractItemView {{
    background-color: {surface};
    color: {texte};
    border: 1px solid {bordureForte};
    selection-background-color: {selection};
    selection-color: {selectionTexte};
    outline: 0;
}}
QCheckBox, QRadioButton {{
    spacing: 8px;
}}
QCheckBox::indicator, QRadioButton::indicator {{
    width: 16px;
    height: 16px;
}}
QCheckBox::indicator {{
    border: 1px solid {bordureForte};
    border-radius: 4px;
    background-color: {surface};
}}
QCheckBox::indicator:checked {{
    background-color: {NEON};
    border-color: {NEON};
}}
QListView::indicator, QTableView::indicator {{
    width: 14px;
    height: 14px;
    border: 1px solid {bordureForte};
    border-radius: 4px;
    background-color: {surface};
}}
QListView::indicator:checked, QTableView::indicator:checked {{
    background-color: {NEON};
    border-color: {NEON};
}}

/* ---------- Tableaux et listes ---------- */
QTableView, QTableWidget, QListView, QListWidget, QTreeView {{
    background-color: {surface};
    alternate-background-color: {surfaceAlt};
    color: {texte};
    border: 1px solid {bordure};
    border-radius: 12px;
    gridline-color: {bordure};
    selection-background-color: {selection};
    selection-color: {selectionTexte};
    outline: 0;
}}
QTableView::item, QTableWidget::item {{
    padding: 4px;
}}
QTableView::item:hover, QTableWidget::item:hover, QListWidget::item:hover {{
    background-color: {survol};
}}
QHeaderView::section {{
    background-color: {entete};
    color: {enteteTexte};
    font-weight: 700;
    border: none;
    border-bottom: 2px solid {NEON};
    padding: 6px 6px;
}}
QHeaderView {{
    background-color: {entete};
    border: none;
}}
QHeaderView::section:vertical {{
    border-bottom: 1px solid {bordure};
    border-right: 2px solid {NEON};
    padding: 4px 8px;
}}
QTableCornerButton::section {{
    background-color: {entete};
    border: none;
}}

/* ---------- Onglets et zones de défilement ---------- */
QTabWidget::pane {{
    background-color: {surface};
    border: 1px solid {bordure};
    border-radius: 12px;
    top: -1px;
}}
QTabBar::tab {{
    background-color: {surfaceAlt};
    color: {texteDoux};
    border: 1px solid {bordure};
    border-bottom: none;
    border-top-left-radius: 8px;
    border-top-right-radius: 8px;
    padding: 7px 18px;
    margin-right: 4px;
}}
QTabBar::tab:selected {{
    background-color: {surface};
    color: {titre};
    border-bottom: 2px solid {NEON};
}}
QTabBar::tab:hover:!selected {{
    background-color: {survol};
    color: {texte};
}}
QScrollArea {{
    background: transparent;
    border: 1px solid {bordure};
    border-radius: 12px;
}}
QScrollArea > QWidget > QWidget {{
    background: transparent;
}}
QScrollArea#defilementParametres {{
    border: none;
}}

/* ---------- Groupes, cadres, barres de progression ---------- */
QGroupBox {{
    background-color: {surface};
    border: 1px solid {bordure};
    border-radius: 12px;
    margin-top: 16px;
    padding: 14px 10px 10px 10px;
    font-weight: 700;
}}
QGroupBox::title {{
    subcontrol-origin: margin;
    left: 12px;
    padding: 0 6px;
    color: {titre};
}}
QFrame#carteBudget, QWidget#carteBudget {{
    background-color: {surface};
    border: 1px solid {bordure};
    border-radius: 12px;
}}
QProgressBar {{
    background-color: {barreFond};
    color: {texte};
    border: none;
    border-radius: 7px;
    text-align: center;
    min-height: 14px;
}}
QProgressBar::chunk {{
    background-color: {NEON};
    border-radius: 7px;
}}

/* ---------- Messages ---------- */
QLabel#messageErreur {{
    color: {danger};
    font-weight: 700;
}}
QToolTip {{
    background-color: {PINE};
    color: #FFFFFF;
    border: 1px solid {NEON};
    padding: 4px 6px;
}}

/* ---------- Barres de défilement ---------- */
QScrollBar:vertical {{
    background: transparent;
    width: 10px;
    margin: 2px;
}}
QScrollBar:horizontal {{
    background: transparent;
    height: 10px;
    margin: 2px;
}}
QScrollBar::handle:vertical, QScrollBar::handle:horizontal {{
    background-color: {scrollPoignee};
    border-radius: 4px;
    min-height: 24px;
    min-width: 24px;
}}
QScrollBar::handle:hover {{
    background-color: {NEON};
}}
QScrollBar::add-line, QScrollBar::sub-line, QScrollBar::add-page, QScrollBar::sub-page {{
    background: none;
    border: none;
    width: 0;
    height: 0;
}}
"""

racine = Path(__file__).resolve().parent.parent
for nom, valeurs in THEMES.items():
    contenu = GABARIT.format(nom=nom, NEON=NEON, PINE=PINE, **valeurs)
    (racine / "resources" / "styles" / f"{nom}.qss").write_text(contenu, encoding="utf-8")
    print("écrit", nom)
