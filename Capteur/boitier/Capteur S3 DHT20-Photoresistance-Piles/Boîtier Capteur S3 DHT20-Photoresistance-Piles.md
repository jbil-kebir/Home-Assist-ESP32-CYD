# Capteur S3 de la cave (ThCave, photorésistance, sur piles) — Boîtier

Version du 2026-11-01, **révisée le 2026-11-28** : la photorésistance passe de la paroi basse à la **paroi droite**, en
face du bornier **J6** ajouté sur la carte (ses pattes vont directement dans J6, sans fil). **Révisée le 2026-12-19 :
inserts filetés à chaud M3** (plots de la carte, colonnes, bossage droit du support de piles), plots de 5 mm, boîte
de 34 mm à l'intérieur. Dimensions vérifiées le 2026-12-19 par rapport à la carte S3 V 1.0 (projet EasyEDA du 28/11).
**État : prêt à imprimer.** Copie du boîtier « Capteur S3 DHT20-Cuve-Piles » (`../Capteur S3 DHT20-Cuve-Piles/`) : mêmes pièces et
mêmes cotes, la **photorésistance** du détecteur jour / nuit **remplace le fil du flotteur**. Carte :
`../../pcb/Capteur S3/CapteurS3.md` (§ 1.1 d pour le détecteur jour / nuit).

Source OpenSCAD commentée : `boitier_s3_photoresistance.scad` (réglages dans Fenêtre > Customizer). Pièces à imprimer :
`s3_photo_boite.stl`, `s3_photo_couvercle.stl`, `s3_photo_socle.stl` et `s3_photo_trappe.stl` (PETG opaque) ; seule la
boîte diffère de celle de la cuve. Aperçus : `apercu_eclate.png`, `apercu_dessus.png` et `apercu_dessous.png` (boîte),
`apercu_paroi_droite.png`, `apercu_coupe.png` (coupe par le bossage droit du support de piles).

## 1. Besoins (boîtier de la cuve, 2026-10-25 ; photorésistance, 2026-11-01)

| Besoin | Réponse |
|---|---|
| Variante | **cave (ThCave)** : 4 piles AA, interrupteur, **photorésistance** (détecteur jour / nuit : lumière de la cave allumée ou non), DHT20 ; avec le **Wio LoRa** |
| Pose | à l'abri de l'eau, **posé** (4 patins), pas vissé |
| Disposition | **deux pièces empilées** : boîte de la carte en haut, **socle des piles en dessous**, réunis par 4 vis M3 |
| Piles | support 4 × AA (`Composants\Alimentation\Boitier 4 x AA\Mesures.md`) vissé sous le fond de la boîte, piles vers le bas, **trappe à glissière sous le socle**, sans outil, cran, sortie par le **côté gauche** |
| Interrupteur | **MTS-102** dans la paroi basse |
| Photorésistance | **dans le boîtier**, derrière un **trou de 5,3 × 4,6 de la paroi droite** (forme de sa tête), en face du bornier J6 de la carte, pattes directement dans J6 (2026-11-28 ; avant : paroi basse) ; le boîtier étant posé, on l'oriente paroi droite vers la lampe |
| DHT20 | **dehors, sur la paroi haute** (on retourne le boîtier pour changer les piles) |
| Antennes | Wi-Fi et LoRa souples, à l'intérieur |
| Prise USB | **pas de fente** : on ouvre le couvercle pour programmer (interrupteur sur ARRÊT avant de brancher l'USB, aucune protection sur la carte) |
| Matière | PETG opaque, parois de 2 mm |

## 2. Dimensions

| Cote | Valeur |
|---|---|
| Boîte (en haut) | intérieur 64 × 83 × 34 mm |
| Socle (en bas) | même contour, 21,2 mm de haut (support 16,5 + jeu 1 + trappe 2 + jeu 0,2 + rebords 1,5) |
| Extérieur | 76 × 95 mm (colonnes comprises) × 59 mm de haut (couvercle compris) |
| Parois, fond, couvercle | 2 mm |

Vue de côté (posé) :

```
   ┌──────────────────────────────┐ ← couvercle (4 vis M3)
   │  carte + XIAO S3 + Wio       │   boîte : intérieur 64 × 83 × 34
   │  ──plots──   ▫ bossage       │
   ├══════════════════════════════┤ ← fond de la boîte (support vissé dessous)
   │  support 4 × AA, piles vers  │   socle : 21 mm
   │  le bas                      │
   └═══[ trappe → sort à gauche ]═┘ ← dessous ; patins aux 4 coins
```

Vue de dessus (couvercle retiré) :

```
              paroi haute : DHT20 dehors ─ ┌──────────┐o═ broches → câble
   ┌───────────────────────────────────────└──────────┘──┐
   │ ░░░░░░░ antenne Wi-Fi ░░░░░░                         │
 ░ │ ┌─────────────────────────────┐                      │
 L │ │ XIAO S3 + Wio          [J1] │                      │
 o │ │                             │                      │
 R │ │      carte 46 × 65     [J6]═│═══════════▣ tube    ◉│ ← photorésistance
 a │ │      (tournée de 180°)      │   (pattes)           │   (paroi droite)
   │ │ [J5]   [J4]   [J3]          │                      │
   │ └─────────────────────────────┘          ▯ fils piles│
   │                                                      │
   └───────────[MTS]──────────────────────────────────────┘
               ↑ interrupteur (paroi basse)
```

Coordonnées ci-dessous : X depuis la paroi gauche intérieure, Y depuis la paroi basse intérieure, Z depuis le fond
intérieur de la boîte (négatif dans le socle).

## 3. Détail

### 3.1 Carte

- Vissée sur **4 plots** Ø 7 × 5 mm, aux trous de la carte (3,5 mm des coins), par **4 vis M3 × 8 + rondelle de 0,6 mm**
  (entretoises_M3x8.stl) dans des **inserts filetés M3** (trou Ø 4,0 qui traverse le plot et le fond : 7 mm). La vis
  entre de 5,8 mm et ne sort pas sous le fond, où le support de piles est plaqué : pas de vis plus longue.
- **Tournée de 180°** par rapport au dessin EasyEDA : borniers J3 (piles), J4 (interrupteur), J5 (flotteur, non monté) en bas,
  J1 (DHT20) et J6 (photorésistance, sous J1) à droite, XIAO en haut à gauche.
- Bord de la carte à 2 mm de la paroi gauche (antenne LoRa), 16 mm de la paroi droite, **15 mm de la paroi basse** (fils
  des borniers, serre-câble, interrupteur) et 3 mm de la paroi haute.
- XIAO + Wio empilés sur barrettes femelles : dessus du Wio **estimé à 25 mm** au-dessus de la carte (Z ≈ 31,6), soit
  2,4 mm sous le couvercle (cette hauteur a suffi dans le boîtier de la cuve, même carte).

### 3.2 Photorésistance (paroi droite, en face de J6)

- **Trou de 5,3 × 4,6** dans la paroi droite, de la forme de la tête de la photorésistance (mesurée le 2026-12-19 :
  4,9 × 4,2, disque à deux méplats, bouts arrondis), **côté long horizontal** : ses 2 pattes arrivent côte à côte en
  face des 2 places de J6. Centre à **Y = 42,5 mm** (milieu du bornier J6), **Z = 10,5 mm** (en face des trous de fil
  de J6, ≈ 3,8 mm au-dessus de la carte d'après la photo cotée du KF301, `Composants\Connectique\Borniers KF301-2P`).
- **Tube** Ø 8 (intérieur 5,3 × 4,6) de 6 mm de long, collé à la paroi à l'intérieur (X = 58 à 64), posé sur une **nervure**
  de 3 mm jusqu'au fond (impression sans support), à côté du bossage droit du support de piles (X ≤ 57,5). La
  photorésistance s'y enfonce **par l'intérieur**, sa face au ras du trou.
- Ses **pattes vont directement dans J6** : ≈ 10 mm entre le bout du tube et l'entrée du bornier (X ≈ 47,6), soit
  ≈ 21 mm de patte en tout depuis la tête (la nôtre en a 33 : les couper à la longueur au montage).
  Écarter les pattes au pas du bornier (5 mm). Pas de sens.
- Câblage (`CapteurS3.md` § 1.1 d) : **D2** → J6 patte 2 → photorésistance → J6 patte 1 → **D3** → R6 10 kΩ → **GND**,
  tout sur la carte (J6 et R6 ajoutés le 2026-11-28).

### 3.3 Interrupteur MTS-102 (paroi basse)

- Trou Ø 6,2 à X = 30 mm, **Z = 26 mm** : le corps (≈ 18 mm derrière la paroi avec les cosses) passe au-dessus des
  borniers et de la fiche J4 ; fils vers J4.

### 3.4 DHT20 (paroi haute, dehors)

- Plaquette à plat contre la paroi haute, **capteur à gauche, broches coudées à droite**, centrée à Z = 17 mm
  (milieu de la boîte fermée) ; de X = 21,5 à 50 mm.
- Trou Ø 3,4 à X = 43,5 mm pour la vis M3 + écrou (à l'intérieur, à droite de l'antenne Wi-Fi).
- **Trou du câble Ø 6** à X = 57 mm, sous la pointe des broches, prolongé par une **rainure de 2 mm** jusqu'au haut de la paroi (ouverte côté couvercle) : le câble, soudé au DHT20 et terminé par sa fiche JST, s'y glisse par le haut, sans démonter la fiche (capteur démontable, 2026-11-29) ; les fils vont à J1 ; reboucher le trou au montage (colle chaude, qui se retire).

### 3.5 Antennes

- **Wi-Fi** (40 × 20) contre la paroi haute, de X = 1 à 41 mm, bord bas sur un appui de 1 mm à Z = 12.
- **LoRa** (40 × 10) contre la paroi gauche, de Y = 20 à 60 mm, bord bas sur un appui de 1 mm à Z = 20.

### 3.6 Support de piles (sous la boîte)

- Support 62 × 57,2 × 16,5 **vissé sous le fond** de la boîte, piles vers le bas (vers la trappe), de X = 1 à 63 et de
  Y = 14 à 71,2.
- 2 vis **M3 × 5** à tête plate, mises **depuis l'intérieur du support**, à travers le fond, dans 2 **bossages** Ø 7
  côté carte (X = 10 et 54, Y = 42,6) :
  - **droit** (X = 54, hors de la carte) : 4 mm de haut, **insert fileté M3** posé par-dessous (trou Ø 4,0 traversant
    le fond et le bossage : 6 mm) ;
  - **gauche** (X = 10, sous la carte) : 2 mm de haut, **pré-taraudé** (avant-trou Ø 2,5 sur 4 mm) : un insert y
    repousserait le PETG jusque sous la carte. Il reste 3 mm jusqu'au dessous de la carte (sous l'emplacement de C7,
    non monté sur ThCave).
- Ses fils sortent du grand côté bas, à 6 mm du coin droit, et montent par le **trou de 8 × 8 mm du fond**
  (X = 52 à 60, Y = 3 à 11) jusqu'au bornier J3.

### 3.7 Socle et trappe

- **Socle** : cadre du même contour que la boîte, 21 mm de haut, fixé sous la boîte par **4 vis M3 × 25** passées par
  en dessous dans les colonnes des coins (lamage Ø 6,5 × 3,5 pour les têtes, **inserts filetés M3** en bas des colonnes de
  la boîte, trou Ø 4,0 × 8 : la vis y entre de 7,3 mm).
- **Trappe** (2 mm) sous le support, retenue par des **rebords** de 1,5 mm le long des parois basse et haute et par un
  rebord de 6 mm au bout droit ; **appuis** de 1,5 mm au-dessus (chanfreinés pour s'imprimer sans support).
- Jeu de la trappe : 0,3 mm sur les côtés, **0,2 mm dessous et 0,2 mm dessus** (0,1 bloquait en PETG, essai ThCour 13/12/2026).
- On l'ouvre en la poussant **vers la gauche** avec le pouce (5 stries creuses près du bout droit) : elle sort par une
  **fente de la paroi gauche** du socle.
- **Cran** : une bossette de 0,5 mm sous la trappe, près du bout droit, tombe dans une rainure du rebord droit.
- **Patins** autocollants sous les 4 coins du socle (ils cachent les têtes des vis).

### 3.8 Couvercle

- 4 vis **M3 × 8** dans des **inserts filetés M3** en haut des colonnes des coins (trou Ø 4,0 × 8), passages Ø 3,4 ; rebord de centrage de 1,5 mm
  (jeu 0,3 mm). Rien dessus.

## 4. Montage

1. Imprimer la boîte, le couvercle, le socle et la trappe (PETG, remplissage ≥ 30 %). Le socle s'imprime rebords de
   la trappe sur le plateau, le couvercle face extérieure sur le plateau (les STL sont déjà orientés).
2. **Poser les 13 inserts filetés M3** (Ruthex RX-M3x5,7), boîtier vide, juste après l'impression : amorcer chaque insert au tournevis dans son trou Ø 4,0, puis l'enfoncer au fer à souder jusqu'au ras de la surface, bien droit :
   4 dans les plots de la carte (par le haut), 4 en haut des colonnes (couvercle), 4 en bas des colonnes (socle, par-
   dessous) et 1 dans le bossage DROIT du support de piles (par-dessous). **Pré-tarauder** le seul bossage GAUCHE
   (par-dessous, vis M3 × 5 vissée puis dévissée). **Vis à tête cruciforme partout** (le tournevis glisse moins).
3. Monter l'interrupteur dans la paroi basse (écrou dehors), souder ses fils (vers J4).
4. Visser le support de piles sous le fond (2 vis M3 × 5, depuis l'intérieur du support), passer ses fils par le trou du
   fond.
5. Visser la carte sur les plots (4 vis M3 × 8 + rondelle de 0,6 mm) ; brancher les piles sur J3 (+ / −), l'interrupteur sur J4.
6. Coller l'antenne Wi-Fi contre la paroi haute, l'antenne LoRa contre la paroi gauche ; brancher leurs câbles.
7. Visser le DHT20 sur la paroi haute (vis M3 + écrou), glisser son câble par la rainure jusqu'au trou, brancher J1, reboucher le trou.
8. Enfoncer la photorésistance dans le tube par l'intérieur (face au ras du trou, une goutte de colle si elle a du jeu),
   écarter ses pattes à 5 mm et les serrer dans J6.
9. Visser le socle sous la boîte (4 vis M3 × 25), coller les patins.
10. **Interrupteur sur ARRÊT**, fermer le couvercle (4 vis M3 × 8).
11. Piles : retourner le boîtier (sur un côté), pousser la trappe vers la gauche, mettre les 4 piles, refermer jusqu'au
    cran.

## 5. À vérifier avant impression

- Hauteur du dessus du Wio : 25 mm prévus, le couvercle est à 27,4 mm au-dessus de la carte (a suffi dans le boîtier
  de la cuve, même carte).
- Photorésistance : tête 4,9 × 4,2 mesurée (2026-12-19), trou 5,3 × 4,6 ; pattes de 33 mm, à raccourcir (≈ 21 mm utiles).
- Hauteur réelle des trous de fil de J6
  (≈ 3,8 mm au-dessus de la carte d'après la photo, Z = 10,5 prévu pour le trou ; les pattes rattrapent l'écart).
- Lumière de la cave vue par le trou : orienter le boîtier (paroi droite vers la lampe), régler les seuils `jn_sbas` /
  `jn_shaut` après la pose.
- Têtes des vis du support de piles : assez plates pour ne pas gêner les piles.
- Vis : M3 × 25 pour le socle (validées sur la cuve), M3 × 8 pour le couvercle et la carte, M3 × 5 pour le support ;
  13 inserts Ruthex RX-M3x5,7.
