// Dessine les chevrons des listes déroulantes et des champs numériques (PNG lissés),
// une paire par thème, dans resources/icones/. Usage : node tools/generer_chevrons.mjs
import { writeFileSync, mkdirSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { deflateSync } from "node:zlib";

const racine = join(dirname(fileURLToPath(import.meta.url)), "..");
const dossier = join(racine, "resources", "icones");
mkdirSync(dossier, { recursive: true });

// 2x pour les écrans haute densité : Qt réduit l'image à la taille demandée par la feuille.
const L = 24, H = 16, EPAISSEUR = 2.6, SUR = 4;
const COULEURS = { clair: [0x5b, 0x6e, 0x72], sombre: [0x93, 0xaf, 0xb3] };

function distanceSegment(px, py, ax, ay, bx, by) {
  const dx = bx - ax, dy = by - ay;
  const t = Math.max(0, Math.min(1, ((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy)));
  return Math.hypot(px - (ax + t * dx), py - (ay + t * dy));
}

function crc32(octets) {
  let c, crc = 0xffffffff;
  for (const o of octets) {
    c = (crc ^ o) & 0xff;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    crc = (crc >>> 8) ^ c;
  }
  return (crc ^ 0xffffffff) >>> 0;
}

function bloc(type, donnees) {
  const longueur = Buffer.alloc(4); longueur.writeUInt32BE(donnees.length);
  const corps = Buffer.concat([Buffer.from(type, "latin1"), donnees]);
  const crc = Buffer.alloc(4); crc.writeUInt32BE(crc32(corps));
  return Buffer.concat([longueur, corps, crc]);
}

function png(rgb, versLeHaut) {
  const [ay, by] = versLeHaut ? [H * 0.72, H * 0.28] : [H * 0.28, H * 0.72];
  const pts = [[L * 0.22, ay], [L * 0.5, by], [L * 0.78, ay]];
  const brut = Buffer.alloc(H * (1 + L * 4));
  for (let y = 0; y < H; y++) {
    brut[y * (1 + L * 4)] = 0;
    for (let x = 0; x < L; x++) {
      let couvert = 0;
      for (let sy = 0; sy < SUR; sy++) for (let sx = 0; sx < SUR; sx++) {
        const px = x + (sx + 0.5) / SUR, py = y + (sy + 0.5) / SUR;
        const d = Math.min(distanceSegment(px, py, ...pts[0], ...pts[1]),
                           distanceSegment(px, py, ...pts[1], ...pts[2]));
        if (d <= EPAISSEUR / 2) couvert++;
      }
      const i = y * (1 + L * 4) + 1 + x * 4;
      brut[i] = rgb[0]; brut[i + 1] = rgb[1]; brut[i + 2] = rgb[2];
      brut[i + 3] = Math.round(255 * couvert / (SUR * SUR));
    }
  }
  const entete = Buffer.alloc(13);
  entete.writeUInt32BE(L, 0); entete.writeUInt32BE(H, 4);
  entete[8] = 8; entete[9] = 6;
  return Buffer.concat([Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    bloc("IHDR", entete), bloc("IDAT", deflateSync(brut)), bloc("IEND", Buffer.alloc(0))]);
}

for (const [theme, rgb] of Object.entries(COULEURS)) {
  writeFileSync(join(dossier, `chevron_bas_${theme}.png`), png(rgb, false));
  writeFileSync(join(dossier, `chevron_haut_${theme}.png`), png(rgb, true));
  console.log("écrit", theme);
}
