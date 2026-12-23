# NoeudChauffageSdb — Liste des composants

Liste d'achat pour **une carte** V 1.0 de décembre 2026 (alimentation par la prise USB-C du XIAO). La liste exacte des composants dessinés sur le circuit imprimé est l'export EasyEDA
`BOM_NoeudChauffageSdb.xlsx` (même dossier) ; cette page y ajoute ce qui n'est pas dessiné et ce qui est hors carte.

## 1. Sur le circuit imprimé

| Repère | Composant | Référence | Qté |
|---|---|---|---|
| A1 | Seeed XIAO ESP32-C3 (antenne externe U.FL) | – | 1 |
| C10, C11 | Électrolytique 100 µF 16 V (Ø 6,3, pas 2,5) | KM101M016E110A | 2 |
| C7, C9 | Céramique 100 nF | C320C104K5R5TA | 2 |
| C8 | Électrolytique 10 µF 16 V (Ø 5, pas 2,0) | UVR1C100MDD | 1 |
| JP2 | Barrette mâle 2 broches (mesure du courant IR) | PZ254V-11-02P | 1 |
| J5 | Embase JST-XH 3 broches (micro) | B3B-XH-A(LF)(SN) | 1 |
| J6 | Embase JST-XH 2 broches (LED IR) | B2B-XH-A(LF)(SN) | 1 |
| Q1 | Transistor NPN TO-92 (E-B-C) | 2N2222A | 1 |
| R1 | Résistance 220 Ω 1/4 W | PCF14JT220R | 1 |
| R2 | Résistance 10 kΩ 1/4 W | PCF14JT10K0 | 1 |
| R3 | Résistance 22 Ω 1/4 W (LED IR333C-A ; valeur à confirmer par essais) | PCF14JT22R0 | 1 |
| R4, R6 | Résistance 100 Ω 1/4 W | PCF14JT100R | 2 |
| R5 | Résistance 330 Ω 1/4 W | PCF14JT330R | 1 |
| D6 | LED bleue 5 mm (son) | XL-502UBC | 1 |
| D7 | LED rouge 5 mm (IR) | XL-502SURC | 1 |
| TP2–TP6 | Points de test +5V, 3V3, MICRO, IR_K, GND | barrette mâle 1 broche PZ254V-11-01P | 5 |

## 2. À ajouter sur la carte (non dessiné)

| Pièce | Qté | Remarque |
|---|---|---|
| Barrette femelle 1 × 7 au pas de 2,54 mm | 2 | support de A1 (le XIAO reste démontable) |
| Barrette mâle 1 × 7 au pas de 2,54 mm | 2 | à souder sous le XIAO (souvent fournie avec lui) |
| Cavalier au pas de 2,54 mm | 1 | sur JP2, **à laisser en place** (LED IR) ; à remplacer par l'ampèremètre pour la mesure |
| Broches femelles au pas de 2,54 mm | 6 | carte de test seulement : supports de R3, R6 et C11 |
| Vis M3 × 8 + rondelle 0,6 mm | 4 | fixation de la carte dans les inserts du boîtier |

## 3. Hors carte

| Pièce | Qté | Remarque |
|---|---|---|
| Bloc USB 5 V ≥ 1 A + câble USB-C ordinaire | 1 | sur la prise du XIAO ; alimente toute la carte |
| Module micro MAX4466 | 1 | sur fil, face au haut-parleur du chauffage |
| Câble JST-XH 3 broches serti | 1 | vers J5 (3V3, GND, MICRO) |
| LED infrarouge Everlight IR333C-A (5 mm, 940 nm) | 2 | en série, sur fil, dans le couvercle face au chauffage |
| Câble JST-XH 2 broches serti | 1 | vers J6 |
| Antenne Wi-Fi U.FL | 1 | fournie avec le XIAO ESP32-C3 |
| Gaine thermorétractable | – | soudures du micro et des LED IR |
| Boîtier imprimé en 3D | 1 | `Capteur/boitier/NoeudChauffageSdb/` (boîte + couvercle, PETG) |
| Inserts filetés M3 × 5,7 (Ruthex RX-M3x5,7) | 8 | 4 pour la carte, 4 pour le couvercle |
| Vis du boîtier | – | 4 vis à bois Ø 4 fraisées (mur), 4 M3 × 8 (couvercle), 2 M2 × 6 (micro) |
| Rondelle de mousse | 1 | autour de la capsule du micro |
