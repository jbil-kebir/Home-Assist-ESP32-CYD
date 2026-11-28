# Capteur C3 Xiao — Liste des composants

Liste d'achat pour **une carte**, selon la configuration (voir aussi `CapteurC3Xiao.md` § 3) :

| Configuration | Mesures | Alimentation |
|---|---|---|
| **Capteur DHT20** | température / humidité | 4 piles AA |
| **Chaudière** | température / humidité + voyant de la chaudière (TCS34725) + LED témoin | USB-C du XIAO |
| **Cuve** | température / humidité + niveau haut (flotteur) | 4 piles AA |

Les configurations sur piles mesurent aussi la tension des piles. La liste exacte des composants dessinés sur le
circuit imprimé est l'export EasyEDA `BOM_Capteur C3 Xiao.xlsx` (même dossier) ; cette page y ajoute ce qui n'est pas
dessiné et ce qui est hors carte.

## 1. Sur le circuit imprimé

| Repère | Composant | Référence | Qté | DHT20 | Chaudière | Cuve |
|---|---|---|---|---|---|---|
| A1 | Seeed XIAO ESP32-C3 (antenne externe U.FL) | – | 1 | ✔ | ✔ | ✔ |
| C1 | Céramique 100 nF | C320C104K5R5TA | 1 | ✔ | ✔ | ✔ |
| C2 | Électrolytique 10 µF 16 V (Ø 5, pas 2,0) | UVR1C100MDD | 1 | ✔ | ✔ | ✔ |
| TP1–TP4 | Points de test 3V3, GND, SDA, SCL | barrette mâle 1 broche PZ254V-11-01P | 4 | ✔ | ✔ | ✔ |
| J1 | Embase JST-XH 4 broches (DHT20) | B4B-XH-A(LF)(SN) | 1 | ✔ | ✔ | ✔ |
| J2 | Embase JST-XH 5 broches (TCS34725) | B5B-XH-A(LF)(SN) | 1 | – | ✔ | – |
| R1 | Résistance 100 Ω 1/4 W | PCF14JT100R | 1 | – | ✔ | – |
| D1 | LED bleue 5 mm | XL-502UBC | 1 | – | ✔ | – |
| J3 | Bornier à vis 2 points pas 5,0 (piles) | XY301V-A-5.0-2P | 1 | ✔ | – | ✔ |
| D2 | Diode Schottky | 1N5819 | 1 | ✔ | – | ✔ |
| J4 | Embase JST-XH 2 broches (interrupteur) | B2B-XH-A(LF)(SN) | 1 | ✔ | – | ✔ |
| C3 | Électrolytique 10 µF 16 V (Ø 5, pas 2,0) | UVR1C100MDD | 1 | ✔ | – | ✔ |
| U1 | Régulateur 3,3 V TO-92 (2) | MCP1700-3302E/TO ou MCP1702-3302E/TO | 1 | ✔ | – | ✔ |
| C4 | Céramique 1 µF | RDER71H105K2K1H03B | 1 | ✔ | – | ✔ |
| C5 | Électrolytique 470 µF 10 V (Ø 6,3, pas 2,5) | UVR1A471MED1TA | 1 | ✔ | – | ✔ |
| R2 | Résistance 220 kΩ 1/4 W | PCF14JT220K | 1 | ✔ | – | ✔ |
| R3 | Résistance 100 kΩ 1/4 W | PCF14JT100K | 1 | ✔ | – | ✔ |
| C6 | Céramique 100 nF | C320C104K5R5TA | 1 | ✔ | – | ✔ |
| J5 | Bornier à vis 2 points pas 5,0 (flotteur) | XY301V-A-5.0-2P | 1 | – | – | ✔ |
| R4 | Résistance 10 kΩ 1/4 W | PCF14JT10K0 | 1 | – | – | ✔ |
| R5 | Résistance 1 kΩ 1/4 W | PCF14JT1K00 | 1 | – | – | ✔ |
| C7 | Céramique 100 nF | C320C104K5R5TA | 1 | – | – | ✔ |
| J6 | Bornier à vis 2 points pas 5,0 (photorésistance) | XY301V-A-5.0-2P | 1 | (1) | – | – |
| R6 | Résistance 10 kΩ 1/4 W | PCF14JT10K0 | 1 | (1) | – | – |

(1) Option détecteur jour / nuit (`CapteurC3Xiao.md` § 1.3 d) : monter J6, R6, R5 et C7 sur une carte sur piles, à la
place du flotteur ; **jamais J5 ni R4 avec J6 / R6** ; code : `CAPTEUR_JOUR_NUIT` (incompatible avec
`FLOTTEUR_VERTICAL`).

(2) **MCP1700 ou MCP1702, au choix** (même boîtier TO-92, même brochage, montés sans rien changer) :

| | MCP1700-3302E/TO | MCP1702-3302E/TO |
|---|---|---|
| Tension d'entrée | 6,0 V en fonctionnement, 6,5 V maximum absolu | 13,2 V |
| Chute de tension à 250 mA | ≈ 0,18 V | ≈ 0,65 V |
| Piles mini (pointes Wi-Fi, avec D2) | ≈ 3,7 V | ≈ 4,2 V |
| Courant au repos | 1,6 µA | 2 µA |

4 piles AA neuves donnent ≈ 6,1 V après D2 : un peu au-dessus des 6,0 V de fonctionnement du MCP1700 en tout début de
vie des piles, sans atteindre son maximum absolu. Le MCP1702 supprime ce dépassement mais s'arrête plus tôt (piles
moins vidées ; C5 fournit une partie des pointes, la limite réelle est un peu plus basse). En avoir un de chaque permet
de comparer aux essais.

## 2. À ajouter sur la carte (non dessiné)

| Pièce | Qté | Remarque |
|---|---|---|
| Barrette femelle 1 × 7 au pas de 2,54 mm | 2 | support de A1 (le XIAO reste démontable) |
| Barrette mâle 1 × 7 au pas de 2,54 mm | 2 | à souder sous le XIAO (souvent fournie avec lui) |
| Vis M3 (+ entretoises si besoin) | 4 | fixation de la carte, trous à 3,5 mm des coins |

## 3. Hors carte

| Pièce | Qté | DHT20 | Chaudière | Cuve | Remarque |
|---|---|---|---|---|---|
| Module DHT20 | 1 | ✔ | ✔ | ✔ | fixé à l'extérieur de la paroi (vis M3) |
| Câble JST-XH 4 broches serti, 20 cm | 1 | ✔ | ✔ | ✔ | vers J1, fils soudés sur le module (`CapteurChaudiereSdb.md` § 7.7) |
| Module TCS34725 | 1 | – | ✔ | – | collé contre le voyant de la chaudière, cache opaque conseillé |
| Câble JST-XH 5 broches serti, 20 cm | 1 | – | ✔ | – | vers J2 (broche 1 = VIN du module) |
| Bloc USB 5 V + câble USB-C | 1 | – | ✔ | – | alimentation par la prise du XIAO |
| Support 4 piles AA + 4 piles AA alcalines | 1 | ✔ | – | ✔ | deux fils vers J3 |
| Interrupteur à levier MTS-102 (comme la borne Squash) | 1 | ✔ | – | ✔ | en paroi (trou de 6 mm, écrou), 2 cosses sur 3 utilisées, sur fil vers J4 ; **sur arrêt avant de brancher l'USB** |
| Câble JST-XH 2 broches serti | 1 | ✔ | – | ✔ | vers l'interrupteur |
| Flotteur normalement ouvert (fermé = cuve pleine), fils de 50 cm | 1 | – | – | ✔ | vers J5 |
| Photorésistance (option jour / nuit) | 1 | (1) | – | – | vers J6, fils courts |
| Antenne Wi-Fi U.FL | 1 | ✔ | ✔ | ✔ | fournie avec le XIAO ESP32-C3 |
| Gaine thermorétractable | – | ✔ | ✔ | ✔ | soudures des modules |
| Boîtier imprimé en 3D | 1 | ✔ | ✔ | ✔ | moins haut que pour la carte S3 (pas de Wio) ; compter C5 (11 mm) et le support de piles |

## 4. Récapitulatif par configuration

### 4.1 Capteur DHT20 (piles)

- **À monter** : A1 (sur barrettes), C1, C2, TP1–TP4, J1, J3, D2, J4, C3, U1, C4, C5, R2 (220 kΩ), R3, C6.
- **Ne pas monter** : J2, R1, D1, J5, R4, R5, C7, J6, R6.
- **Hors carte** : DHT20 + câble 4 broches, support 4 AA + piles, interrupteur MTS-102 + câble 2 broches, antenne.
- **Code** : `FLOTTEUR_VERTICAL` désactivé ; calibre 3,2 (pont 220 k / 100 k), à vérifier en NVS (page Web
  « Calibre ») puis au multimètre ; deep sleep indispensable.

### 4.2 Chaudière (USB)

- **À monter** : A1 (sur barrettes), C1, C2, TP1–TP4, J1, J2, R1, D1.
- **Ne pas monter** : J3, D2, J4, C3, U1, C4, C5, R2, R3, C6, J5, R4, R5, C7, J6, R6.
- **Hors carte** : DHT20 + câble 4 broches, TCS34725 + câble 5 broches, bloc USB 5 V + câble USB-C, antenne.
- **Code** : `FLOTTEUR_VERTICAL` désactivé ; pas de mesure de piles.

### 4.3 Cuve (piles)

- **À monter** : A1 (sur barrettes), C1, C2, TP1–TP4, J1, J3, D2, J4, C3, U1, C4, C5, R2 (220 kΩ), R3, C6, J5, R4, R5,
  C7.
- **Ne pas monter** : J2, R1, D1, J6, R6.
- **Hors carte** : DHT20 + câble 4 broches, flotteur, support 4 AA + piles, interrupteur MTS-102 + câble 2 broches,
  antenne.
- **Code** : `FLOTTEUR_VERTICAL` activé ; calibre 3,2 comme ci-dessus ; deep sleep indispensable.

> **Sur piles : INTERRUPTEUR SUR ARRÊT AVANT DE BRANCHER L'USB** (sinon le régulateur du XIAO et le MCP1700
> alimentent le 3V3 en même temps).
