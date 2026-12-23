# NoeudChauffageSdb — Boîtier

Version du 2026-12-24, pour la carte V 1.0 de décembre 2026 (`../../pcb/NoeudChauffageSdb/NoeudChauffageSdb.md`). **État : contrôlé
sur le modèle (aucune collision) ; pas encore imprimé.**

Changements : alimentation par la prise USB-C (fente du câble et serre-câble supprimés), inserts filetés M3, prise USB-C à sa
hauteur mesurée, longueur des pattes de D6 / D7 corrigée.

Source OpenSCAD commentée : `boitier_noeud.scad` (réglages dans Fenêtre > Customizer). Pièces à imprimer :
`noeud_boite.stl` et `noeud_couvercle.stl` (PETG opaque). Aperçus : `apercu_eclate.png`, `apercu_coupe.png`,
`apercu_dessus.png`.

## 1. Besoins (décidés le 2026-10-24)

| Besoin | Réponse |
|---|---|
| Pose | dans la salle de bain, à l'abri ; à plat contre le mur, **couvercle face au chauffage** (≈ 1,80 m) |
| Fixation | 4 vis : 4 oreilles, vis à bois Ø 4 à tête fraisée |
| Prise USB-C (alimentation) | à gauche, fente ; **seul câble sortant** |
| Micro et LED IR | **à l'intérieur**, sous le couvercle : grille devant le micro, LED IR passées dans le couvercle |
| LED témoins D6 / D7 | visibles par 2 trous du couvercle |
| Couvercle | vissé (inserts filetés M3) |
| Antenne Wi-Fi souple | 40 × 20 mm, câble u.FL de 52 mm (la même que le capteur C3 et le Linky), collée contre une paroi |
| Matière | PETG opaque, parois de 2 mm |

Pièces : micro MAX4466 (`Composants\Son\Max4466\Mesures.md`), LED IR **Everlight IR333C-A** 5 mm 940 nm
(`Composants\LED\IR333C-A\Mesures.md` ; les HIR204C de l'IR Box sont des 3 mm).

## 2. Dimensions

| Cote | Valeur |
|---|---|
| Intérieur | 66 × 62 × 30 mm (hauteur : du fond intérieur au dessous du couvercle) |
| Extérieur, fermé | 78 × 74 × 34 mm (colonnes des coins comprises) ; 92 mm de haut avec les oreilles |
| Parois, fond, couvercle | 2 mm |

Vue de face (posé contre le mur, couvercle vers soi) :

```
            (oreille)                         (oreille)
  ◯─────────────────────────────────────────────────◯
  │                                                  │
  │ ┌──────────────────────────────────────────────┐ │
  │ │          J5 micro   J6 LED IR                │ │
  │ │                   ┌──────┐                   │ │
 ═╡ │ ┌──────┐          │micro │     (IR)   (IR)   │ │
USB │ │ XIAO │          │ grille                   │ │
  │ │ └──────┘          └──────┘                   │ │
  │ │                                              │ │
  │ │                  o D7              o D6      │ │
  │ └──────────────────────────────────────────────┘ │
  │      ░░░░░░░░░░ antenne 40 × 20 ░░░░░░░░░         │  paroi basse
  ◯─────────────────────────────────────────────────◯
            (oreille)                         (oreille)
```

Coordonnées ci-dessous : X depuis la paroi gauche intérieure, Y depuis la paroi basse intérieure, Z depuis le fond
intérieur.

## 3. Détail

### 3.1 Carte

- Vissée sur **4 plots** Ø 7 × 5 mm, aux trous de la carte (3,5 mm des bords), par **4 vis M3 × 8 + rondelle de 0,6 mm** dans des
  **inserts filetés M3** (trou Ø 4,0 qui traverse le plot et le fond : 7 mm) ; pas de vis plus longue.
- Carte vue composants vers soi, **tournée de 180°** par rapport au dessin EasyEDA : XIAO et prise USB-C à gauche,
  prises J5 / J6 en haut, LED témoins en bas. Le placement de la carte n'a pas été modifié.
- Bord de la carte à 1 mm des parois gauche et droite, à 4 mm de la paroi basse (antenne) et à 10 mm de la paroi
  haute (fiches JST).

### 3.2 Prise USB-C (paroi gauche)

- Fente 13 × 8 mm à coins arrondis, centrée sur la prise : Y = 23 mm, **Z = 20,5 mm** (plots 5 + carte 1,6 + 13,9 mm : dessus de
  la prise mesuré à 15,5 mm au-dessus de la carte C3 le 2026-11-28, moins la demi-épaisseur 1,6). La fiche mesurée (11 × 6) y passe.

### 3.3 Antenne Wi-Fi

- Collée contre la **paroi basse**, de X = 13 à 53 mm, bord sur un appui de 1 mm à 7 mm du fond intérieur.
- La prise u.FL est au bout du XIAO opposé à l'USB (vers le centre) : le câble de 52 mm suffit.

### 3.4 Couvercle (face au chauffage)

- 4 vis **M3 × 8** dans des colonnes Ø 7 aux 4 coins, à l'extérieur de l'intérieur, **inserts filetés M3** en haut des colonnes
  (trou Ø 4,0 × 8) ; passages Ø 3,4. Rebord de centrage de 1,5 mm sous le couvercle (jeu 0,3 mm).
- **Micro MAX4466** :
  - plaquette vissée sous le couvercle par **2 vis M2 × 6** dans 2 plots Ø 3,4 × 5,8 mm, à **10 mm d'entraxe**
    (avant-trous Ø 1,6) ;
  - capsule vers le couvercle, broches vers le haut (vers J5) ;
  - centre de la capsule à X = 37, Y = 28,7 ;
  - la capsule (5,3 mm) arrive à 0,5 mm du couvercle : **rondelle de mousse conseillée** autour de la capsule, pour que
    le son passe par la grille et non par l'intérieur du boîtier ;
  - **grille** de 7 trous Ø 1,5 (un au centre, 6 sur un cercle de 2,8 mm) face à la capsule ;
  - le dos du micro (potentiomètre de gain) est à environ 20,5 mm du fond, soit environ 2 mm au-dessus du condensateur C10 et du
    cavalier JP2 ;
  - le gain se règle couvercle ouvert.
- **LED IR** (2 × IR333C-A) :
  - trous Ø 5,3 à X = 49 et 59, Y = 36 ;
  - collier Ø 8,5 × 3 mm sous chaque trou : on pousse la LED de l'intérieur, la collerette (Ø 5,9) bute sous le collier,
    le dôme dépasse d'environ 2,6 mm ; une goutte de colle ;
  - fils soudés sur les pattes, vers J6 ;
  - faisceau étroit (20°) : le couvercle doit regarder le chauffage.
- **LED témoins D6 (bleue) et D7 (rouge)**, soudées sur la carte :
  - trous Ø 5,3 à X = 54 (D6) et 33 (D7), Y = 10 ;
  - **tube-guide** Ø 8,5 × 8 mm sous chaque trou : la collerette de la LED bute au bas du tube, le dôme arrive à
    1,4 mm sous la face du couvercle ;
  - **à la soudure : laisser 14,4 mm de patte entre la carte et la collerette** (cale de 14,4 mm) ; la patte
    courte (cathode) fait 26,5 mm, il en reste assez pour traverser la carte.
- À imprimer face extérieure sur le plateau (le STL est déjà retourné). Les colliers, tubes et plots sont alors
  dessus : pas de support.

### 3.5 Fixation au mur

- 4 oreilles (2 en haut, 2 en bas, à X = 12 et 54 mm), 14 mm de large, 4 mm d'épaisseur, au niveau du fond ;
  trou Ø 4,5 à 6 mm de la paroi, **fraisé à 90°** (Ø 8,5) pour une vis à bois Ø 4 à tête fraisée. On visse le boîtier
  sans l'ouvrir.

## 4. Montage

1. Imprimer la boîte et le couvercle (PETG, remplissage ≥ 30 %).
2. **Poser les 8 inserts filetés M3** (Ruthex RX-M3x5,7), boîtier vide : amorcer chaque insert au tournevis dans son trou Ø 4,0, puis
   l'enfoncer au fer à souder jusqu'au ras, bien droit : 4 dans les plots de la carte, 4 en haut des colonnes. Pré-tarauder les
   2 plots M2 du micro (vis M2 × 6). **Vis à tête cruciforme partout**.
3. Souder D6 et D7 sur la carte avec 14,4 mm de patte (cale).
4. Visser le boîtier au mur (4 vis à bois Ø 4).
5. Visser la carte sur les plots (4 vis M3 × 8 + rondelle de 0,6 mm).
6. Coller l'antenne contre la paroi basse (appui dessous), brancher son câble sur le XIAO.
7. Couvercle : visser le micro (2 vis M2 × 6, rondelle de mousse autour de la capsule), passer et coller les 2 LED IR.
8. Brancher les fiches du micro (J5) et des LED IR (J6).
9. Fermer le couvercle (4 vis M3 × 8) en guidant D6 / D7 dans leurs tubes, puis brancher le câble USB-C.

## 5. À vérifier avant impression

- Hauteur de la prise USB-C : reprise de la mesure du 2026-11-28 sur une carte C3 ; à confirmer sur cette carte montée (dessus de la
  prise à 15,5 mm au-dessus de la carte).
- Hauteur réelle des composants sous le micro (C10, JP2 avec cavalier : ≈ 12 mm prévus au-dessus de la carte, marge ≈ 2 mm).
- Diamètre de la capsule du micro (Ø 10 mesuré ; les plots Ø 3,4 la frôlent à 0,1 mm près).
- Fiche du câble USB-C utilisé, si elle est plus grosse que 11 × 6 mm (fente 13 × 8).
