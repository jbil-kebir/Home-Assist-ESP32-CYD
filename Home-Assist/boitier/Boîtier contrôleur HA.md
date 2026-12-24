# Contrôleur HA — Boîtier

Version du 2026-12-24, pour la carte V 1.0 de novembre 2026. **État : révisé et contrôlé sur le modèle ; pas encore imprimé.
Faire les contrôles du § 5 avant d'imprimer.**

Révision du 2026-12-24 : encoche de la prise SMA ouverte vers le haut, inserts filetés M3, fente USB-C du XIAO à sa hauteur
mesurée, trou du jack recentré, intérieur agrandi de 1 mm en largeur et de 3 mm en hauteur, ordre de montage corrigé.

Source OpenSCAD commentée : `boitier_controleur.scad` (réglages dans Fenêtre > Customizer). Pièces à imprimer :
`controleur_boite.stl` et `controleur_couvercle.stl` (PETG opaque). Aperçus : `apercu_eclate.png`, `apercu_coupe.png`,
`apercu_avant.png`, `apercu_arriere.png`, `apercu_gauche.png`, `apercu_droite.png`.

## 1. Besoins (décidés les 2026-10-23 et 2026-10-24)

| Besoin | Réponse |
|---|---|
| Pose | sur une étagère ; vis prévues quand même |
| Couvercle | vissé, sur le dessus |
| Avant | interrupteur MTS-102 et LED « allumé », côte à côte au milieu |
| Arrière | jack 12 V (J1), prise SMA du CC1101 (antenne 433 MHz vissée dehors) |
| Côté droit | prises USB-C du DevKit et du XIAO (programmation sans ouvrir), aération |
| Côté gauche | antenne gravée du DevKit (rien en face), DHT20 à l'extérieur (vis M3, comme prévu pour les capteurs), aération |
| Antennes du XIAO S3 + Wio | souples, à l'intérieur : Wi-Fi 40 × 20 (paroi gauche), LoRa 40 × 10 (paroi droite, en haut) ; câbles u.FL de 52 mm |
| Matière | PETG opaque, parois de 2 mm |

## 2. Dimensions

| Cote | Valeur |
|---|---|
| Intérieur | 61 × 86 × 39 mm (hauteur : du fond intérieur au dessous du couvercle) |
| Extérieur, fermé | 73 × 98 × 43 mm (colonnes des coins comprises) ; 91 mm de large avec les oreilles |
| Parois, fond, couvercle | 2 mm |

Vue de dessus, couvercle retiré :

```
                        ARRIÈRE : jack 12 V, SMA 433 du CC1101
     ┌────────────────────────────────────────────────────────┐
     ░ antenne                                                │
     ░ Wi-Fi   ┌CC1101┐  J1   [MP1584EN]                      │
     ░ (paroi  │      │                           (J2)        │
     ░ gauche) └──────┘                  ┌────────────┐  USB ═╡ aération
 ════ oreille  aération                  │ XIAO S3+Wio│       ╞════ oreille
 DHT20 (dehors)                          └────────────┘       ▓ antenne LoRa
     │   ┌──────────────────────────────────────────────┐ USB═╡ (en haut)
     │   │ DevKit ESP32                                 │     ▓
     │   └──────────────────────────────────────────────┘     │
     │   J3 DHT20      J4 LED                                 │
     └──────────[ interrupteur ]──[ LED ]─────────────────────┘
                         AVANT
```

## 3. Détail

### 3.1 Carte

- Vissée sur **4 plots** Ø 7 × 5 mm, aux trous de la carte, par 4 vis M3 × 8 + rondelle de 0,6 mm dans des **inserts filetés M3** (trou Ø 4,0
  qui traverse le plot et le fond). Pas de vis plus longue.
- Posée telle que dessinée dans EasyEDA (avant en bas), à **2 mm** de la paroi gauche (antenne Wi-Fi), **2 mm** de la
  paroi droite (les prises USB-C dépassent d'environ 1,6 mm : la carte descend sans les accrocher) et 1 mm de l'avant
  et de l'arrière.

### 3.2 Façade avant

- **Interrupteur** MTS-102 (trou Ø 6,2) à X = 24 mm et **LED** 5 mm (trou Ø 5,1 + collier Ø 8,5 × 3 derrière la façade,
  contre lequel bute la collerette) à X = 36 mm.
- Tous deux à **30 mm** au-dessus du fond intérieur : le corps de l'interrupteur (≈ 18 mm derrière la façade avec ses
  cosses) passe au-dessus du DevKit (≈ 21 mm) et des fiches JST de J3 et J4.

### 3.3 Paroi arrière

- **Jack 12 V** : trou Ø 11 (la fiche entre jusqu'au jack), axe à 6,5 mm au-dessus de la carte, face à J1.
- **SMA du CC1101** : **encoche** de 8,4 mm de large, ouverte vers le haut : la carte se pose par le dessus, CC1101 en place.
  L'embase carrée de la prise (≈ 7 mm) s'y loge. Une languette du couvercle ferme le haut de l'encoche. Axe calculé à 13 mm
  au-dessus de la carte (± 1,5 mm acceptés) ; l'antenne 433 MHz se visse dehors.

### 3.4 Côté droit

- **Fentes USB-C** 13 × 9 mm du DevKit (axe calculé à 14,6 mm au-dessus de la carte) et du XIAO (13,9 mm, mesuré sur un XIAO C3
  monté de la même façon).
- **Aération** : 4 fentes 3 × 8 mm vers l'arrière (MP1584EN).
- **Antenne LoRa** souple collée en haut, à l'intérieur, au-dessus de la fente USB du DevKit (appui de 1 mm à 27 mm
  du fond intérieur), loin de l'antenne 433 MHz (arrière gauche).

### 3.5 Côté gauche

- **DHT20** vissé à l'extérieur, capteur vers l'avant : trou Ø 3,4 pour une **vis M3 × 8 + écrou** (à l'intérieur), à
  28 mm au-dessus du fond intérieur ; **trou du câble** Ø 6 juste derrière les broches, prolongé par une **rainure de 2 mm** jusqu'au haut de la paroi (ouverte côté couvercle) : le câble, soudé au DHT20 et terminé par sa fiche JST, s'y glisse par le haut, sans démonter la fiche (capteur démontable, 2026-11-29). Loin du MP1584EN (arrière).
- **Aération** : 5 fentes 3 × 8 mm en bas, vers l'arrière.
- **Antenne Wi-Fi** souple collée à l'intérieur, au-dessus des fentes (appui de 1 mm à 14 mm du fond intérieur), dans
  la moitié arrière ; l'antenne gravée du DevKit (avant gauche) n'a rien en face.

### 3.6 Couvercle et fixation

- Couvercle vissé par 4 vis **M3 × 8** dans des **inserts filetés M3** (trou Ø 4,0 × 8), en haut de colonnes Ø 7 aux 4 coins, à l'extérieur (comme le module Linky), avec un
  rebord de centrage de 1,5 mm. À imprimer face extérieure sur le plateau (le STL est déjà retourné).
- 2 **oreilles** à gauche et à droite, au milieu, au niveau du fond, trou Ø 4,5 fraisé pour vis à bois Ø 4 (si on fixe
  le boîtier à l'étagère) ; patins caoutchouc sous le fond sinon.

## 4. Montage

1. Imprimer la boîte et le couvercle (PETG, remplissage ≥ 30 %, sans support).
2. Poser les **8 inserts M3** (Ruthex RX-M3x5,7) au fer à souder, boîtier vide : 4 dans les plots, 4 en haut des colonnes.
3. Régler le MP1584EN à 5,0 V **avant** d'enficher le DevKit et le XIAO.
4. Coller les antennes Wi-Fi (paroi gauche) et LoRa (paroi droite, en haut), sur leurs appuis.
5. Descendre la carte équipée, prise SMA dans son encoche, et la visser (4 vis M3 × 8 + rondelle de 0,6 mm).
6. **Ensuite seulement**, monter l'interrupteur et la LED en façade : ils passent au-dessus du DevKit et gêneraient la pose de la
   carte. Visser le DHT20 sur la paroi gauche (vis M3 × 8 + écrou) et glisser son câble dans la rainure.
7. Brancher les câbles (J2 interrupteur, J3 DHT20, J4 LED, antennes u.FL) et visser l'antenne 433 MHz dehors.
8. Fermer le couvercle, languette dans l'encoche de la SMA (4 vis M3 × 8).

## 5. À contrôler avant d'imprimer, sur la carte montée

| Réglage | Valeur actuelle | À contrôler |
|---|---|---|
| `devkit_usb`, `devkit_dessus` | 14,6 / 15,7 mm (calculé) | DevKit sur barrettes : milieu de la prise USB-C, dessus du module WROOM |
| `xiao_usb` | 13,9 mm (mesuré sur un XIAO C3) | XIAO S3 + Wio : milieu de la prise USB-C |
| `xiao_dessus` | 25 mm (estimé) | dessus de l'empilement XIAO + Wio (30 mm au plus) |
| `sma_hauteur` | 13 mm (calculé) | axe de la prise SMA (11,5 à 14,5 mm acceptés) |
| `jack_hauteur` | 6,5 mm | axe de la fiche 12 V |

Toutes ces hauteurs se mesurent depuis le dessus de la carte.
