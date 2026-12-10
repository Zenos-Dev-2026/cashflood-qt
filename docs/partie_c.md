# Partie C — budgets, catégories et recherche

Documentation de la partie C du projet Ca$hfl00d, telle qu'elle est intégrée dans
la branche `feature/c-budgets`.

## Périmètre livré

| Élément | Fichiers |
| --- | --- |
| Modèles | `src/models/categorie.*`, `budget.*`, `filtretransaction.*` |
| Services | `src/services/categorieservice.*`, `budgetservice.*` |
| Dialogues | `src/ui/dialogs/dialoguecategorie.*`, `dialoguebudget.*` |
| Widgets | `src/ui/widgets/panneaurecherche.*`, `cartebudget.*` |
| Pages | `src/ui/pages/pagecategories.*`, `pagebudgets.*` |
| Bonus | `src/ui/pages/pagetableaudebord.*`, activé par `src/bonus_c.pri` |

Fonctionnalités couvertes : plafonds, suivi par période, alerte à 80 %, dépassement
à 100 %, filtrage combiné des transactions, refus de suppression d'une catégorie
utilisée avec proposition de réaffectation vers une catégorie de même nature.

## Intégration dans le projet

Les fichiers sont déjà déclarés dans les `.pri` de leur paquetage :

- `src/models/models.pri` : catégorie, budget, filtre ;
- `src/services/services.pri` : services catégories et budgets ;
- `src/ui/ui.pri` : dialogues, widgets et pages.

`Cashflood.pro` et `MainWindow` ne sont pas modifiés : D les intègre dans son
propre travail.

Les dialogues C utilisent le `DialogueBase` de la branche B : ils ajoutent leurs
champs à `m_contenu`, qui est protégé. Les pages utilisent le `PageBase` de B/D.
Ces deux fichiers ne sont donc pas dupliqués dans la branche C.

### Branchement dans MainWindow

```cpp
auto *categories = new CategorieService(depotCategories, depotTransactions, this);
auto *budgets = new BudgetService(depotBudgets, depotTransactions, this);

ajouterPage(new PageCategories(categories, this));
ajouterPage(new PageBudgets(budgets, categories, this));
```

### Bonus tableau de bord

`src/bonus_c.pri` n'est volontairement inclus nulle part : le `.pro` indique que
Qt Charts doit d'abord être vérifié sur toutes les machines. Pour l'activer, D
ajoute dans `Cashflood.pro` (ou dans `src/ui/ui.pri`) :

```qmake
include(src/bonus_c.pri)
```

Le fichier teste `qtHaveModule(charts)`, ajoute `QT += charts` et définit
`CASHFLOOD_QT_CHARTS` uniquement si le module est disponible. Sans Qt Charts, il
affiche un message et n'ajoute aucun fichier : la compilation continue.

## Contrats attendus des autres parties

### A — cœur et données

Les signatures utilisées sont celles déjà présentes sur `feature/a-donnees` :
`Entite`, `exceptions.h`, `IRepository<T>`, `BaseDeDonneesException`.

Deux comportements des repositories sont nécessaires :

- `BudgetRepository::sauvegarder()` écrit le budget **et** synchronise
  `budget_categories` depuis `Budget::categorieIds()` ; `trouverTous()` et
  `trouverParId()` rechargent les liens ; `supprimer()` les retire.
- `TransactionRepository::sauvegarder()` accepte une transaction déjà persistée et
  met à jour sa colonne `categorie_id` (réaffectation d'une catégorie).

### B — comptes et transactions

C utilise `Transaction::type()`, `date()`, `montant()`, `compteId()`,
`categorieId()`, `setCategorieId()` et `libelle()`, conformément à
`feature/b-comptes-transactions`.

`PageBase` : `QWidget` fournit déjà un destructeur virtuel, mais ajouter
`virtual ~PageBase() = default;` reste recommandé pour respecter explicitement le
plan.

### D — interface

`MainWindow` crée les services et les pages, conserve des `PageBase*` et appelle
`rafraichir()` de façon polymorphe à la navigation.

## Raccordement de la recherche

`PanneauRecherche` construit le filtre et émet :

```cpp
void filtreChanged(const FiltreTransaction &filtre);
```

`PageTransactions` doit connecter ce signal à un slot
`appliquerFiltre(const FiltreTransaction&)` et appeler
`CategorieService::transactions(filtre)` (ou le repository filtré de A).

Le panneau peut émettre un filtre incohérent (date de début après la date de fin,
minimum supérieur au maximum) : le slot doit appeler
`FiltreTransaction::estCoherent()` ou attraper `ValidationException`.

## Points de coordination

1. **Filtrage en mémoire.** Tant que A n'expose pas
   `trouverSelon(const FiltreTransaction&)`, `CategorieService::transactions()`
   filtre en mémoire après `estCoherent()`. Le comportement est identique ; seule
   la boucle sera remplacée quand la requête SQL existera.
2. **Montants.** C reste en `qint64` (unité mineure), conformément au schéma et aux
   signatures `taux(qint64)` / `etat(qint64)`. Si B livre un jour
   `Transaction::montant()` en `Montant`, il faudra convertir aux frontières ou
   exposer un accesseur en unités mineures.
3. **Qt Charts.** Le bonus ne doit être activé qu'après vérification du module sur
   les machines de l'équipe. Sur une machine sans Qt Charts, ne pas inclure
   `bonus_c.pri`.

## Validation effectuée

- Compilation autonome des fichiers C avec Qt 6.12 et des stubs des contrats
  A/B/D, avec `-Wall -Wextra` : **0 erreur, 0 avertissement**.
- Compilation d'intégration avec les fichiers réels des branches A et B
  (`feature/a-donnees`, `feature/b-comptes-transactions`) et la partie C :
  **0 erreur, 0 avertissement** (hors bonus Qt Charts, désactivé).
- Aucune API postérieure à Qt 5.12 n'est utilisée dans le code C ; Qt 5.12.12
  n'étant pas installé sur la machine de développement, le build final reste à
  confirmer avec le kit de l'équipe.
- Aucun exécutable, objet, `Makefile`, `.pro.user` ou base `.db` n'est versionné.
