# Règles de contribution

Ces règles s'appliquent à toute l'équipe. Une revue de code qui en trouve une non respectée bloque la fusion.

## Branches

- `main` : toujours stable, compile et peut être démontrée. **Personne ne pousse directement dessus.**
- `develop` : intégration quotidienne. On y fusionne les branches terminées.
- `feature/<role>-<sujet>` : une branche par tâche, créée depuis `develop`. Exemples : `feature/a-database-manager`, `feature/c-budget-service`.
- `fix/<sujet>` : correction d'un bug.

```bash
git checkout develop
git pull
git checkout -b feature/b-compte
# ... travail ...
git push -u origin feature/b-compte
```

Puis ouvrir une **pull request vers `develop`** sur GitHub, relue et approuvée par un autre membre avant la fusion.

## Commits

Petits et fréquents, en français, au format `type(module): action` :

- `feat(budget): calcul du taux de consommation`
- `fix(transaction): refuse un montant nul`
- `refactor(data): extraction de SqlRepository<T>`
- `docs(uml): mise à jour du diagramme de classes`

Types : `feat`, `fix`, `refactor`, `docs`, `style`, `test`, `chore`.

## Fichiers partagés

- `Cashflood.pro` et `MainWindow` ne sont modifiés que par D.
- Chacun ajoute ses fichiers dans le `.pri` de son paquetage (`src/<paquetage>/<paquetage>.pri`).
- Ne jamais committer `build-*`, `*.pro.user`, `*.exe`, `*.o` ni `*.db` (déjà exclus par `.gitignore`).

## Règles de code orienté objet

**Classes et encapsulation**

- Une classe par paire de fichiers `.h`/`.cpp` ; nom de classe en `PascalCase`, nom de fichier en minuscules (`compte.h`).
- Attributs toujours `private` et préfixés `m_` ; getters `const` ; setters qui valident.
- Const-correctness : objets passés par `const &`, méthodes qui ne modifient rien marquées `const`.
- `enum class` pour tous les types énumérés ; constructeurs à un argument marqués `explicit`.

**Héritage et polymorphisme**

- Destructeur `virtual` dans toute classe de base polymorphe.
- `override` sur chaque redéfinition, `final` sur les feuilles de la hiérarchie.
- Pas de `dynamic_cast` ni de `switch` sur le type d'un objet pour choisir un comportement : on appelle une méthode virtuelle (seule exception : les factories).
- Singletons non copiables : constructeur de copie et `operator=` en `= delete`.

**Mémoire**

- Widgets : toujours un parent Qt.
- Entités : `std::shared_ptr` ou `std::unique_ptr`, jamais de `delete` écrit à la main.

**Séparation des couches**

- Le SQL n'existe que dans `src/data/` ; `QMessageBox` uniquement dans `src/ui/`.
- Un slot d'interface lit les champs, appelle un service et attrape les exceptions : pas de règle métier dedans.
- Requêtes SQL toujours préparées (`prepare` + `bindValue`), jamais de concaténation.
- Montants en `qint64` (unité mineure de la devise), jamais en `double`.

**Style**

- Identifiants en français, sans accents ; textes de l'interface dans `tr()`.
- Commentaire Doxygen `/** @brief ... */` sur chaque classe et méthode publique.
- Compilation sans aucun avertissement ; fichiers en UTF-8.

## Avant d'ouvrir une pull request

- [ ] Le projet compile sans avertissement
- [ ] Les règles ci-dessus sont respectées
- [ ] Les cas limites sont gérés (champs vides, montants négatifs, suppressions)
- [ ] J'ai testé ma fonctionnalité de bout en bout
- [ ] Je peux expliquer chaque ligne de mon code
