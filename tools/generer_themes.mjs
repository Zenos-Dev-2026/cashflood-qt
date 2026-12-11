// Équivalent Node de generer_themes.py, pour les machines sans Python.
// Lit la palette et le gabarit dans generer_themes.py (source unique) et écrit
// resources/styles/clair.qss et sombre.qss à l'identique.
// Usage : node tools/generer_themes.mjs
import { readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const ici = dirname(fileURLToPath(import.meta.url));
const racine = join(ici, "..");
const source = readFileSync(join(ici, "generer_themes.py"), "utf8");

const constantes = {};
for (const m of source.matchAll(/^(\w+)\s*,\s*(\w+)\s*=\s*"([^"]+)"\s*,\s*"([^"]+)"/gm)) {
  constantes[m[1]] = m[3];
  constantes[m[2]] = m[4];
}
for (const m of source.matchAll(/^([A-Z_]+)\s*=\s*"([^"]+)"\s*$/gm)) {
  constantes[m[1]] = m[2];
}

const themes = {};
const blocThemes = source.slice(source.indexOf("THEMES = {"), source.indexOf("GABARIT ="));
for (const m of blocThemes.matchAll(/"(\w+)":\s*dict\(([\s\S]*?)\n\s*\),/g)) {
  const valeurs = {};
  for (const v of m[2].matchAll(/(\w+)=("([^"]*)"|(\w+))/g)) {
    valeurs[v[1]] = v[3] !== undefined ? v[3] : constantes[v[4]];
  }
  themes[m[1]] = valeurs;
}

const debut = source.indexOf('GABARIT = """') + 'GABARIT = """'.length;
const gabarit = source.slice(debut, source.indexOf('"""', debut));

for (const [nom, valeurs] of Object.entries(themes)) {
  const champs = { nom, ...constantes, ...valeurs };
  const contenu = gabarit.replace(/\{\{|\}\}|\{(\w+)\}/g, (tout, cle) => {
    if (tout === "{{") return "{";
    if (tout === "}}") return "}";
    if (!(cle in champs)) throw new Error(`Clé inconnue dans le gabarit : ${cle}`);
    return champs[cle];
  });
  writeFileSync(join(racine, "resources", "styles", `${nom}.qss`), contenu, "utf8");
  console.log("écrit", nom);
}
