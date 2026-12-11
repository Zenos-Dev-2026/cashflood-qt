# Ca$hfl00d

Application de bureau de gestion de finances personnelles, en C++ avec Qt et une base SQLite intégrée.
Projet réalisé dans le cadre de l'épreuve pratique Qt 2026-2027 (Génie Logiciel, L2).

> Dépôt privé : ne pas partager le code avec les autres groupes.

## Fonctionnalités

**Obligatoires**

- Transactions : créer, modifier, supprimer et catégoriser des revenus et des dépenses
- Comptes : créer, modifier, réorganiser et supprimer (Mobile money, Épargne, Portefeuille…)
- Budgets et catégories : fixer des plafonds de dépenses et suivre leur consommation
- Recherche et filtrage des transactions
- Réinitialisation de toutes les données

**Bonus prévus** : tableau de bord avec graphiques, import et export CSV/JSON/XML, catégories en couleur, thème clair/sombre, transactions récurrentes, gestion de toutes les devises (ISO 4217) avec conversion.

## Équipe

| Rôle | Membre | Responsabilité |
| --- | --- | --- |
| A — Données | à compléter | Persistance, repositories, exceptions, export |
| B — Comptes et transactions | à compléter | Comptes, transactions, soldes, récurrences |
| C — Budgets, catégories et recherche | à compléter | Budgets, catégories, filtrage, tableau de bord |
| D — Interface et intégration | à compléter | Fenêtre principale, navigation, thème, intégration, rapport |

## Compiler et lancer

Prérequis : **Qt 5.12.12** avec Qt Creator, le module **Qt SQL** (driver SQLite inclus) et un compilateur C++17 (MinGW 7.3 ou supérieur sous Windows, GCC sous Linux).

1. Cloner le dépôt : `git clone <url-du-dépôt>`
2. Ouvrir `Cashflood.pro` dans Qt Creator et choisir le kit Qt 5.12.12.
3. Compiler et lancer (Ctrl+R).

En ligne de commande :

```bash
mkdir build && cd build
qmake ../Cashflood.pro
make            # mingw32-make sous Windows
```

La base `cashflood.db` est créée automatiquement au premier lancement dans le dossier de données de l'application (`QStandardPaths::AppDataLocation`). Elle n'est jamais versionnée.

Le module **Qt Charts** (tableau de bord) est activé automatiquement par `src/bonus_c.pri` s'il est installé ; sinon la page Tableau de bord est simplement absente et le reste de l'application compile normalement.

## Architecture

L'application suit une architecture orientée objet en 4 couches. Une couche n'appelle que la couche située en dessous, et les informations remontent par signaux Qt.

```
Cashflood/
├── Cashflood.pro         projet qmake (inclut un .pri par paquetage)
├── main.cpp
├── src/
│   ├── core/             Entite (abstraite), hiérarchie d'exceptions
│   ├── models/           Compte, Transaction, Revenu, Depense, Categorie, Budget, Devise, Montant…
│   ├── data/             DatabaseManager, IRepository<T>, SqlRepository<T>, repositories
│   ├── services/         logique métier : comptes, transactions, budgets, devises, réinitialisation
│   ├── export/           IExporter et ses implémentations (bonus)
│   └── ui/               MainWindow, pages, dialogues, widgets, modèles Qt, thème
├── resources/            resources.qrc, icônes, feuilles de style QSS
└── docs/uml/             diagrammes UML (classes, cas d'utilisation, séquences)
```

Les diagrammes UML se trouvent dans [`docs/uml`](docs/uml) :

- [Diagramme de classes complet](docs/uml/Cashflood_diagramme_classes.svg)
- Un diagramme de classes par paquetage (`classes_*.svg`)
- [Cas d'utilisation](docs/uml/cas_utilisation.svg)
- Séquences : [ajouter une transaction](docs/uml/sequence_ajouter_transaction.svg) et [vérifier un budget](docs/uml/sequence_verifier_budget.svg)

## Contribuer

Les règles de travail (branches, commits, revue de code, règles POO) sont décrites dans [CONTRIBUTING.md](CONTRIBUTING.md).

## Rendu

Remise le **11 décembre 2026 à 23h59** : archive `Groupe_XX.zip` contenant le rapport et ce dossier, **sans** dossiers de compilation ni exécutables.
