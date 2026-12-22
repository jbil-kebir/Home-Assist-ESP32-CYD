# Capteur C3 Xiao, configuration Chaudière (ThSdb, USB) — Boîtier

Version du 2026-11-29 (oreilles du bas déplacées sur les côtés). **Révisée le 2026-12-20 : inserts filetés à chaud M3**
(plots de la carte, colonnes du couvercle), plots de 5 mm, LED bleue 1 mm plus haut, fente USB-C 1 mm plus haut ; fenêtre des fils du TCS34725 à haut en pente à 45° (plus de surplomb à l'impression).
Positions des composants revérifiées le 2026-12-20 par rapport à la carte C3 (projet EasyEDA du 14/11). **État : prêt à imprimer.** Boîtier du capteur chaudière ThSdb monté sur la carte
**Capteur C3 Xiao** (46 × 65, `../../pcb/Capteur C3 Xiao/CapteurC3Xiao.md`, configuration Chaudière : XIAO ESP32-C3,
DHT20, TCS34725, LED bleue, alimentation par l'USB-C du XIAO).

C'est l'**agrandissement** du boîtier `../Capteur chaudiere Sdb/`, dessiné le 2026-10-24 pour l'ancienne carte
« Capteur chaudière Sdb » (46 × 41, XIAO S3 + Wio), qui n'est plus utilisée : **mêmes principes** (décision du
2026-11-28), boîtier plus haut (carte de 65 mm) et moins épais (XIAO C3 seul, sans Wio ni antenne LoRa).

Source OpenSCAD commentée : `boitier_c3_chaudiere.scad` (réglages dans Fenêtre > Customizer). Pièces à imprimer :
`c3_chaudiere_boite.stl` et `c3_chaudiere_couvercle.stl` (PETG opaque). Aperçus : `apercu_eclate.png`,
`apercu_coupe.png`, `apercu_dessus.png`, `apercu_dessous.png`.

## 1. Besoins (repris du boîtier du 2026-10-24, confirmés le 2026-11-28)

| Besoin | Réponse |
|---|---|
| Pose | au bout du coffrage en bois fixé au mur, au-dessus du voyant de la chaudière ; boîtier à plat sur le coffrage, **couvercle vers la pièce**, **en hauteur** (91 mm à la verticale, 2026-11-28) |
| Fixation | 4 oreilles, vis à bois Ø 4 à tête fraisée : 2 sur la paroi haute, **2 sur les parois latérales en bas** (rien ne dépasse sous la paroi basse : le boîtier descend jusqu'à ce que le TCS34725 touche presque la LED du voyant, 2026-11-29) ; cales éventuelles entre boîtier et coffrage décidées au montage |
| TCS34725 | **dehors, sous la paroi basse, centré**, capteur vers le bas (vers le voyant) ; vissé par ses 2 trous (vis M2 + écrou à l'intérieur) ; fenêtre dans la paroi pour les fils ; centre du capteur à 11 mm de la face arrière |
| DHT20 | **dehors, sur le couvercle**, côté droit en face de J1, vis M3 + écrou ; capteur vers le haut, broches vers le bas ; trou du câble rebouché ; **rainures** pour glisser les câbles du DHT20 et du TCS34725 avec leur fiche JST (capteurs démontables, 2026-11-29) |
| Prise USB-C | à gauche, fente |
| LED bleue D1 | trou dans la paroi gauche, pattes pliées à 90° |
| Antenne | Wi-Fi souple 40 × 20 contre la paroi haute (pas de LoRa sur le XIAO C3) |
| Couvercle | vissé (4 vis M3 dans des inserts filetés) |
| Matière | PETG opaque, parois de 2 mm |

## 2. Dimensions

| Cote | Ancien boîtier (carte 46 × 41) | **Ce boîtier (carte C3 46 × 65)** |
|---|---|---|
| Intérieur | 57 × 55 × 33 mm | **57 × 79 × 28 mm** (hauteur : du fond intérieur au dessous du couvercle) |
| Extérieur, fermé | 69 × 67 × 37 mm | **69 × 91 × 32 mm** (colonnes des coins comprises) ; avec les oreilles : **87 mm de large × 100 mm de haut** |
| Parois, fond, couvercle | 2 mm | 2 mm |

Vue de face (posé sur le coffrage, couvercle vers soi) :

```
          (oreille)                          (oreille)
              ◯                                  ◯
     ┌────────┴──────────────────────────────────┴───┐
     │  ░░░░░ antenne Wi-Fi (paroi haute) ░░░░        │
     │ ┌──────────────────────────────[J2]──────┐     │
     │ │                                         │     │
    ═╡ │ ┌────────┐                   ┌───────┐  │     │
   USB │ │ XIAO C3│                   │ DHT20 │  │     │
     │ │ └────────┘                   │(sur le│  │     │
    o╡ │                              │couv.) │  │     │
   LED │              TP TP TP TP     └─┬┬┬┬──┘[J1]    │
     │ │                                o (câble)│     │
     │ │  bande alimentation (J3, J4, U1… non    │     │
  ◯──┤ │  montés en configuration Chaudière)     │     ├──◯
(oreille)└─────────────────────────────────────────┘   (oreille)
     └──────────────┬─────────────────┬──────────────┘
                    │    TCS34725     │  ← dessous, capteur vers le voyant
                    └─────────────────┘    (rien d'autre sous la paroi basse)
```

Coordonnées ci-dessous : X depuis la paroi gauche intérieure, Y depuis la paroi basse intérieure, Z depuis le fond
intérieur.

## 3. Détail

### 3.1 Carte

- Vissée sur **4 plots** Ø 7 × 5 mm, aux trous de la carte (3,5 mm des coins), par **4 vis M3 × 8 + rondelle de 0,6 mm**
  (entretoises_M3x8.stl) dans des **inserts filetés M3** (trou Ø 4,0 qui traverse le plot et le fond : 7 mm). La vis
  entre de 5,8 mm et ne sort pas sous le fond, plaqué contre le coffrage : pas de vis plus longue.
- Carte vue composants vers soi, **tournée de 180°** par rapport au dessin EasyEDA : XIAO, prise USB-C et LED bleue à
  gauche, J1 (DHT20) à droite, J2 (TCS34725) en haut ; la bande alimentation (vide en configuration Chaudière) en bas.
- Bord de la carte à 1 mm de la paroi gauche, 10 mm de la paroi droite (fiche J1), 4 mm de la paroi basse et 10 mm de
  la paroi haute (fiche J2).
- XIAO C3 sur barrettes femelles : point le plus haut = dessus de la prise USB-C, **mesuré à 15,5 mm** au-dessus de la
  carte (2026-11-28) ; le couvercle est à 21,4 mm au-dessus de la carte (≈ 6 mm de marge).

### 3.2 Prise USB-C (paroi gauche)

- Fente 13 × 8 mm à coins arrondis, centrée sur la prise : Y = 51 mm, **Z = 20,5 mm** (plots 5 + carte 1,6 + 13,9 mm :
  dessus de la prise mesuré à 15,5 au-dessus de la carte, moins la demi-épaisseur 1,6) ; Z = 16,5 à 24,5.

### 3.3 LED bleue D1 (paroi gauche)

- Trou Ø 5,3 à Y = 37,5 mm, **Z = 13 mm** (12 avant les plots de 5 mm).
- Pattes : environ 6,5 mm à la verticale depuis la carte, puis pliées à 90° vers la paroi (environ 4,8 mm) ; la
  collerette (Ø 5,9) bute contre l'intérieur de la paroi, le dôme dépasse d'environ 6 mm dehors. Une goutte de colle.

### 3.4 TCS34725 (sous la paroi basse)

> **Boîtier en service depuis le 2026-12-22 : boîte d'origine** (`c3_chaudiere_boite.stl` : trous ronds Ø 2,4 à Z = 17,
> fenêtre plus petite, oreille droite rabotée à la main), **entretoises de 7 mm** sous les 4 oreilles
> (`Impression 3D/Entretoises/entretoises_murales_ThSdb_7mm.stl`). La boîte à trous oblongs décrite ci-dessous
> (`c3_chaudiere_boite_oblong.stl`) est prévue pour une réimpression ; elle n'a pas encore été imprimée.

- Identique à l'ancien boîtier : module 20 × 20, **face sans composants contre la paroi**, capteur vers le bas, centré
  en X (28,5 mm) ; centre du capteur à **11 mm de la face arrière** (réglage `tcs_centre`, cales sous les oreilles pour
  amener le capteur à 15 mm du coffrage, face à la LED du voyant).
- **Trous oblongs** (2026-12-22, `c3_chaudiere_boite_oblong.stl`) à X = 21 et 36 mm, largeur 2,4, de Z = 13 à 27 mm
  (4 mm vers le mur et 10 mm vers le couvercle depuis l'ancien trou, Z = 17) : la distance au mur se règle en desserrant
  les 2 vis, de − 2,8 à + 8,5 mm, sans cales. **Écrous M2** dans 2 logements allongés (ils coulissent sans tourner),
  **vis M2 × 8** vissées de l'extérieur. Vers le mur, la plaquette dépasse l'arrière du boîtier au-delà de 1 mm.
- **Fenêtre des fils** 19 mm de large, agrandie pour que les broches suivent le module : elle traverse le bord du fond et
  monte à Z ≈ 9,4 sur les bords, puis en **pente à 45°** vers la rainure. Module en haut, le bas de la fenêtre est visible.
- **Rainure de 2 mm** au milieu (X = 28,5), de la fenêtre jusqu'au haut de la paroi, entre les 2 bossages des écrous :
  le câble, soudé au module et terminé par sa fiche JST, s'y glisse fil par fil par le haut, couvercle ouvert ; le
  module se démonte sans dessouder (2026-11-29). Au-dessus du module (Z = 19 à 28), la rainure reste visible.
- Les fils entrent au ras du fond, remontent dans les 4 mm entre la paroi basse et la carte, puis passent au-dessus de
  la carte (bande alimentation vide, puis côté droit : points de test et J1) jusqu'à J2 en haut : ≈ 70 mm (câble
  JST-XH 5 broches de 20 cm prévu).

### 3.5 Antenne Wi-Fi

- 40 × 20 contre la paroi haute, de X = 1 à 41 mm, bord bas sur un appui de 1 mm à Z = 5.

### 3.6 Couvercle (vers la pièce)

- 4 vis **M3 × 8** dans des colonnes Ø 7 aux 4 coins, à l'extérieur de l'intérieur, **inserts filetés M3** en haut des
  colonnes (trou Ø 4,0 × 8) ; passages Ø 3,4. Rebord de centrage de 1,5 mm sous le couvercle (jeu 0,3 mm).
- **DHT20**, dehors, plaquette verticale au-dessus de J1 (centre X = 47) :
  - trou Ø 3,4 à Y = 56,5 pour la vis M3 + écrou (sous le couvercle) ;
  - plaquette de Y = 50 (bord côté broches) à 78,5, capteur ajouré en haut ;
  - **trou du câble Ø 6** à Y = 43, sous la pointe des broches coudées (7 mm), près de J1 (Y ≈ 47) ; reboucher le
    trou au montage (colle chaude, qui se retire) ;
  - **rainure de 2 mm** du trou jusqu'au bord droit du couvercle (rebord de centrage compris) : le câble, soudé au
    DHT20 et terminé par sa fiche JST, s'y glisse par le côté (2026-11-29).
- À imprimer face extérieure sur le plateau (le STL est déjà retourné) : pas de support.

### 3.7 Fixation sur le coffrage

- 4 oreilles de 14 mm de large et 4 mm d'épaisseur, au niveau du fond, saillie 13 mm ; trou Ø 4,5 à 6 mm de la paroi,
  **fraisé à 90°** (Ø 8,5) pour une vis à bois Ø 4 à tête fraisée :
  - 2 sur la **paroi haute**, à X = 8 et 49 mm ;
  - 2 sur les **parois latérales, en bas**, à Y = 9 mm (réglage `oreille_bas_y`), sous la LED bleue (Y = 37,5) et la
    fente USB-C (Y = 44,5 à 57,5), et au niveau du fond donc bien plus bas qu'elles en Z : rien ne gêne.
  - oreille de **droite** raccourcie de 2 mm au bout (saillie 11 mm, 2026-12-22, réglage `oreille_droite_coupe`).
- Depuis le 2026-11-29, **plus rien ne dépasse sous la paroi basse** à part le TCS34725 : on peut descendre le boîtier
  jusqu'à ce que le capteur touche presque la LED du voyant. Seules les colonnes des vis du couvercle, aux coins,
  descendent 0,4 mm plus bas que la face du capteur (6 mm sous l'intérieur contre 5,6), à 21 mm de part et d'autre
  du capteur.

## 4. Montage

1. Imprimer la boîte et le couvercle (PETG, 240 °C, débit 0,95, Z offset +0,085 à l'écran de l'imprimante, remplissage
   15 %, 2 parois, sans support ; validé le 2026-12-20).
2. **Poser les 8 inserts filetés M3** (Ruthex RX-M3x5,7), boîtier vide, juste après l'impression : amorcer chaque insert
   au tournevis dans son trou Ø 4,0, puis l'enfoncer au fer à souder jusqu'au ras de la surface, bien droit : 4 dans
   les plots de la carte et 4 en haut des colonnes (couvercle), tous par le haut. **Vis à tête cruciforme partout** (le
   tournevis glisse moins).
3. Souder les fils du câble J2 sur le TCS34725 (VIN, GND, SCL, SDA, LED), côté face sans composants.
4. Glisser les fils par la rainure de la paroi basse (par le haut) jusqu'à la fenêtre, poser les 2 écrous M2 dans
   leurs logements, visser le module (2 vis M2 × 8).
5. Visser la carte sur les plots (4 vis M3 × 8 + rondelle de 0,6 mm), brancher J2.
6. Plier les pattes de D1 et passer la LED dans son trou (goutte de colle).
7. Coller l'antenne Wi-Fi contre la paroi haute et brancher son câble.
8. Visser le boîtier sur le coffrage (4 vis à bois Ø 4, avec des entretoises de 7 mm sous les oreilles, inutiles avec la boîte à trous oblongs),
   TCS34725 face au voyant.
9. Couvercle : visser le DHT20 (vis M3 + écrou), glisser son câble par la rainure du bord droit jusqu'au trou,
   brancher J1, reboucher le trou.
10. Brancher le câble USB-C, fermer le couvercle (4 vis M3 × 8).

## 5. À vérifier avant impression

- Place sur le coffrage : 87 mm de large × 100 mm de haut, oreilles comprises (boîtier seul 69 × 91) : **vérifiée OK le 2026-11-29**.
- Hauteurs du XIAO C3 : FAIT le 2026-11-28 (dessus de la prise USB-C à 15,5 mm, fente corrigée).
- Fiche du câble USB-C utilisé : **mesurée le 2026-11-29, 11 × 6 mm** → passe dans la fente 13 × 8 (1 mm de jeu de chaque côté).
- Inserts M3 (2026-12-20) : la paroi entre le trou Ø 4,0 d'une colonne et le coin intérieur de la boîte ne fait que
  0,5 mm (comme sur le boîtier ThCave) : enfoncer les inserts des colonnes doucement, sans trop chauffer, et vérifier
  que le coin intérieur ne gonfle pas (le rebord de centrage du couvercle y passe).
