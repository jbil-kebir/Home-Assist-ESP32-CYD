# Montage d'un capteur sur la carte Capteur S3 V 1.0 (piles)

Montage pas à pas d'un nœud LoRa sur le circuit imprimé **Capteur S3 V 1.0** (« Capteur S3 - V 1.0 - Novembre 2026 »,
46 × 65 mm, Gerber `Capteur_S3_Gerber_2026-11-28.zip`), alimenté par **4 piles AA alcalines**, en **LoRa**. Trois
variantes :

| Variante | Nœud | Mesures | Profil PlatformIO |
|---|---|---|---|
| **Cuve** | ThRemise | température / humidité + niveau haut (flotteur) + piles | `ThRemise_Xiao_S3` |
| **Cave** | ThCave | température / humidité + jour / nuit (photorésistance) + piles | `ThCave_Xiao_S3` |
| **Cour** | ThCour | température / humidité extérieures + piles | `ThCour_Xiao_S3` (à créer, § 1) |

La variante **chaudière** (USB, TCS34725, LED) n'est pas traitée : ThSdb est passé sur la carte C3 Xiao.
**ThCour** remplace **ThNomade** (platine d'essai en test dans la cour depuis le 29/11) : même fonction, DHT20 seul plus
la mesure des piles, sur la carte au lieu de la platine. Le DHT20 se place à l'ombre, ventilé, à l'abri de la pluie.

Les composants sont soudés **par blocs**, avec **un test après chaque bloc** : on ne passe au bloc suivant que si le
test est bon. Cette fiche remplace l'ancienne liste `Composants.md` (références d'achat au § 3).

Références : description de la carte et schémas de câblage `CapteurS3.md` (§ 1.1), liste exacte des pièces dessinées
`BOM_Capteur S3.xlsx`, réglages des nœuds `Doc/Réglages des nœuds.md`.

## 1. À savoir avant de commencer

- **Interrupteur sur arrêt avant de brancher l'USB** (écrit sur la carte : « USB : INTER sur ARRET »). Sinon le
  régulateur du XIAO et le MCP1700 alimentent le 3V3 en même temps.
- **Jamais d'émission LoRa sans antenne** : brancher l'antenne LoRa sur le Wio-SX1262 **avant** la première mise sous
  tension du XIAO (USB compris), et l'antenne Wi-Fi sur le XIAO.
- **Bouton BOOT inaccessible** une fois le Wio-SX1262 monté au-dessus du XIAO : un nœud en deep sleep ne se voit pas
  sur l'USB. Pour le téléverser, le sortir d'abord du deep sleep (Home Assistant, « Deep sleep actif » décoché), puis
  le redémarrer (interrupteur) et téléverser pendant qu'il est éveillé.
- **C4 = céramique 1 µF** (marquage **105**), pas un 100 nF (104) : il évite l'oscillation du MCP1700. Faute de 1 µF,
  un 100 nF convient à condition que **C5 (470 µF) soit soudé** (essai réussi sur les cartes C3 Xiao, 28/11).
- **4 piles neuves ≈ 6,4 V** : après D2 (≈ 0,3 V), le MCP1700 reçoit ≈ 6,0–6,1 V, à la limite de ses 6,0 V de
  fonctionnement (6,5 V maximum absolu). Si le point 6 dépasse 6,2 V, prendre des piles un peu entamées.
- **Programme** : les capteurs sont fixés par le profil (`PROFIL_NOEUD`, LoRa seul). L'**identité** (nom, topic), les
  broches, le **calibre** et le seuil des piles sont en NVS et ne se saisissent que sur la **page Web du firmware Wi-Fi
  `xiao_s3`** : le firmware LoRa n'a pas de page de configuration.
  - **ThRemise, ThCave** : repartir de préférence du **XIAO du nœud actuel**, déjà configuré.
  - **XIAO neuf ou repris d'un autre nœud** (cas de **ThCour**) : avant le montage, effacer la flash
    (`pio run -e xiao_s3 -t erase`), téléverser `xiao_s3` par l'USB, puis sur sa page Web (puce non configurée) :
    nom, topic de configuration, SDA 5 / SCL 6, mesure des piles GPIO 2 (D1), DHT20 + batterie actifs, calibre 3,2,
    tension minimale 3,6 V. Ensuite seulement, téléverser le profil LoRa. **Un XIAO qui garde l'identité d'un autre
    nœud publie sous son nom** : ne jamais l'allumer tel quel.
  - **ThCour** : le profil `ThCour_Xiao_S3` (copie de `ThNomade_Xiao_S3` : `CAPTEUR_DHT20` + `CAPTEUR_BATTERIE`) et
    l'identité (ThCour / `confthcour` / BatCour) seront créés à l'intégration aux CYD et à Home Assistant. D'ici là,
    les étapes 0 à 2 se font sans XIAO.

## 2. Piles et interrupteur

- **J3 « + PILES - »** : bornier à vis ; fil **rouge du support sur « + »** (patte 1). Avant de serrer, vérifier au
  multimètre que le rouge est bien le +. D2 protège contre l'inversion, mais rien ne fonctionnera.
- **Interrupteur MTS-102** en paroi : souder les 2 fils du câble JST-XH 2 broches sur la cosse **centrale** et sur
  **une cosse latérale** (gaine sur chaque cosse) ; au multimètre, repérer la position du levier qui ferme le contact :
  c'est **marche**. Le câble se branche sur **J4 « INTER »**.

## 3. Composants à préparer

Pour **une carte**, rangés par étape de montage (§ 4) : préparer chaque lot avant de commencer, cocher la colonne
« Prêt ». Colonnes Cuve / Cave / Cour : ✔ = à monter, – = ne pas monter.
**Jamais montés** sur ces trois variantes : **J2, R1, D1** (chaudière). ThCour : ni J5, R4, R5, C7, ni J6, R6.

| Étape | Repère | Composant | Référence | Qté | Cuve | Cave | Cour | Prêt |
|---|---|---|---|---|---|---|---|---|
| 1 | D2 | Diode Schottky 1N5819 | 1N5819 | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | J3 | Bornier à vis 2 points pas 5,0 (piles) | XY301V-A-5.0-2P | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | J4 | Embase JST-XH 2 broches (interrupteur) | B2B-XH-A(LF)(SN) | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | C3 | Électrolytique 10 µF 16 V (Ø 5, pas 2,0) | UVR1C100MDD | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | U1 | Régulateur 3,3 V TO-92 (ou MCP1702-3302E, même brochage) | MCP1700-3302E/TO | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | C4 | Céramique **1 µF** (105) | RDER71H105K2K1H03B | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | C5 | Électrolytique 470 µF 10 V (Ø 6,3, pas 2,5) | UVR1A471MED1TA | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | C1 | Céramique 100 nF | C320C104K5R5TA | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | C2 | Électrolytique 10 µF 16 V (Ø 5, pas 2,0) | UVR1C100MDD | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | TP1–TP4 | Points de test 3V3, GND, SDA, SCL (barrette mâle 1 broche) | PZ254V-11-01P | 4 | ✔ | ✔ | ✔ | ☐ |
| 1 | – | Support 4 piles AA + 4 piles alcalines neuves | – | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | – | Interrupteur MTS-102 + câble JST-XH 2 broches serti + gaine | – | 1 | ✔ | ✔ | ✔ | ☐ |
| 2 | R2 | Résistance **220 kΩ** 1/4 W | PCF14JT220K | 1 | ✔ | ✔ | ✔ | ☐ |
| 2 | R3 | Résistance 100 kΩ 1/4 W | PCF14JT100K | 1 | ✔ | ✔ | ✔ | ☐ |
| 2 | C6 | Céramique 100 nF | C320C104K5R5TA | 1 | ✔ | ✔ | ✔ | ☐ |
| 3 | A1 | Barrette femelle 1 × 7 au pas de 2,54 mm | – | 2 | ✔ | ✔ | ✔ | ☐ |
| 3 | A1 | XIAO ESP32-S3 + Wio-SX1262 (kit LoRa) + 2 barrettes mâles 1 × 7 (soudées dessous) | – | 1 | ✔ | ✔ | ✔ | ☐ |
| 3 | A1 | Antennes Wi-Fi et LoRa (fournies avec le kit) | – | 2 | ✔ | ✔ | ✔ | ☐ |
| 3 | J1 | Embase JST-XH 4 broches (DHT20) | B4B-XH-A(LF)(SN) | 1 | ✔ | ✔ | ✔ | ☐ |
| 3 | – | Module DHT20 + câble JST-XH 4 broches serti 20 cm + gaine | – | 1 | ✔ | ✔ | ✔ | ☐ |
| 4a | R4 | Résistance 10 kΩ 1/4 W, **debout** | PCF14JT10K0 | 1 | ✔ | – | – | ☐ |
| 4a | R5 | Résistance 1 kΩ 1/4 W, **debout** | PCF14JT1K00 | 1 | ✔ | – | – | ☐ |
| 4a | C7 | Céramique 100 nF | C320C104K5R5TA | 1 | ✔ | – | – | ☐ |
| 4a | J5 | Bornier à vis 2 points pas 5,0 (flotteur) | XY301V-A-5.0-2P | 1 | ✔ | – | – | ☐ |
| 4a | – | Flotteur normalement ouvert (fermé = cuve pleine), fils de 50 cm | – | 1 | ✔ | – | – | ☐ |
| 4b | R6 | Résistance 10 kΩ 1/4 W | PCF14JT10K0 | 1 | – | ✔ | – | ☐ |
| 4b | J6 | Bornier à vis 2 points pas 5,0 (photorésistance) | XY301V-A-5.0-2P | 1 | – | ✔ | – | ☐ |
| 4b | – | Photorésistance GL5528 | GL5528 | 1 | – | ✔ | – | ☐ |
| 5 | – | Boîtier imprimé + 4 vis M3 (+ entretoises si besoin) | – | 1 | ✔ | ✔ | ✔ | ☐ |

Récapitulatif par valeur, pour sortir les pièces des tiroirs en une fois :

| Composant | Cuve | Cave | Cour | Repères |
|---|---|---|---|---|
| Résistance 220 kΩ | 1 | 1 | 1 | R2 |
| Résistance 100 kΩ | 1 | 1 | 1 | R3 |
| Résistance 10 kΩ | 1 | 1 | – | R4 (cuve) ; R6 (cave) |
| Résistance 1 kΩ | 1 | – | – | R5 |
| Céramique 100 nF | 3 | 2 | 2 | C1, C6 ; C7 (cuve) |
| Céramique 1 µF | 1 | 1 | 1 | C4 |
| Électrolytique 10 µF 16 V | 2 | 2 | 2 | C2, C3 |
| Électrolytique 470 µF 10 V | 1 | 1 | 1 | C5 |
| Diode Schottky 1N5819 | 1 | 1 | 1 | D2 |
| MCP1700-3302E (TO-92) | 1 | 1 | 1 | U1 |
| Bornier XY301V 2P pas 5,0 | 2 | 2 | 1 | J3 ; J5 (cuve) ou J6 (cave) |
| Embase JST-XH 2 / 4 broches | 1 / 1 | 1 / 1 | 1 / 1 | J4 / J1 |
| Point de test (barrette mâle 1 broche) | 4 | 4 | 4 | TP1–TP4 |
| Barrette femelle 1 × 7 | 2 | 2 | 2 | A1 |
| XIAO ESP32-S3 + Wio-SX1262 + antennes | 1 | 1 | 1 | A1 |
| Module DHT20 + câble JST-XH 4 broches | 1 | 1 | 1 | J1 |
| Interrupteur MTS-102 + câble JST-XH 2 broches | 1 | 1 | 1 | J4 |
| Support 4 AA + 4 piles alcalines | 1 | 1 | 1 | J3 |
| Flotteur NO, fils 50 cm | 1 | – | – | J5 |
| Photorésistance GL5528 | – | 1 | – | J6 |
| Vis M3 | 4 | 4 | 4 | trous de fixation |
| Gaine thermorétractable | – | – | – | interrupteur, DHT20 |

## 4. Montage pas à pas

Dans chaque bloc, souder dans l'ordre des hauteurs : diodes, résistances, régulateur, condensateurs céramiques,
électrolytiques, embases et borniers, barrettes. Avant de souder ou de brancher quoi que ce soit, mettre
l'interrupteur sur **arrêt**. Noter les mesures dans la colonne « Résultat ».

Repères de sens :

- **D2 1N5819** : bague (cathode) **côté interrupteur** (J4), comme sur la sérigraphie.
- **U1 MCP1700** : face plate comme sur la sérigraphie ; vue face plate, pattes en bas : **1 GND, 2 IN, 3 OUT**.
- **Électrolytiques** : `+` côté VSW pour C3, côté 3V3 pour C2 et C5 (patte longue = +, bande = −).
- **R4, R5** debout ; R2, R3, R6 couchées.

### Étape 0 — Carte nue

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 1 | Inspection à la loupe | Pas de pont de cuivre, pas de piste coupée | ☐ |
| 2 | Continuité J3-1 (VPIL+) ↔ GND, J4-2 (VSW) ↔ GND, 3V3 ↔ GND (TP1 ↔ TP2) | **Pas de court-circuit** | ☐ |

### Étape 1 — Alimentation (sans XIAO)

Composants : **D2**, **J3**, **J4**, **C3**, **U1**, **C4**, **C5**, puis **C1**, **C2** (3V3 du XIAO) et les points de
test **TP1–TP4**. Brancher l'interrupteur sur J4 et les fils du support de piles sur J3 (piles retirées).

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 3 | Piles absentes, interrupteur sur marche : continuité VSW ↔ GND (+ de C3) et TP1 ↔ TP2 | **Pas de court-circuit** (les condensateurs se chargent : l'ohmmètre monte) | ☐ |
| 4 | Piles en place, interrupteur sur **arrêt** : tension sur le + de C3 (VSW) | **0 V** | ☐ |
| 5 | Tension aux bornes du support (J3) | **6,0 à 6,4 V** (piles neuves) | ☐ |
| 6 | Interrupteur sur **marche** : tension sur le + de C3 (VSW) | J3 moins ≈ 0,3 V, **au plus 6,2 V** | ☐ |
| 7 | TP1 (3V3) ↔ TP2 (GND), pendant 1 min | **3,25 à 3,35 V, stable** (une tension qui décroît = C4 absent ou U1 défectueux) | ☐ |
| 8 | Toucher U1 | Froid | ☐ |

### Étape 2 — Mesure des piles

Composants : **R2** (220 kΩ), **R3** (100 kΩ), **C6** (100 nF).

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 9 | Marche : tension aux bornes de R3 (VMES ↔ GND) | **VSW ÷ 3,2** (≈ 1,9 V pour 6,0 V) | ☐ |

### Étape 3 — XIAO et DHT20

Composants : barrettes femelles 1 × 7 de **A1** (les enficher sur le XIAO pendant la soudure pour qu'elles restent
droites), **J1**.

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 10 | Arrêt, XIAO absent : continuité 3V3 ↔ GND et 5V ↔ GND sur les barrettes de A1 | **Pas de court-circuit** ; 5V relié à **rien** | ☐ |
| 11 | XIAO configuré (§ 1, firmware Wi-Fi `xiao_s3` pour un XIAO neuf ou repris) ; monter le Wio-SX1262, brancher **les deux antennes** ; XIAO hors carte, téléverser par l'USB le profil `ThRemise_Xiao_S3`, `ThCave_Xiao_S3` ou `ThCour_Xiao_S3` (rien à faire si le XIAO vient du nœud actuel, déjà à jour) | Téléversement réussi | ☐ |
| 12 | Interrupteur sur arrêt, enficher le XIAO (**USB-C vers le bord droit**, « XIAO ESP32-S3 + Wio » sur la sérigraphie) | – | ☐ |
| 13 | Brancher le DHT20 sur J1 ; contrôler en continuité **D4 ↔ SDA** (TP3) et **D5 ↔ SCL** (TP4), pointes sur le XIAO et sur le module | Continuité | ☐ |
| 14 | USB débranché, **marche** | Nœud éveillé : trames **Temp**, **Hum** et **Bat** reçues dans Home Assistant (vue Nœuds capteurs, via le relais LoRa) | ☐ |
| 15 | Éveillé (Wi-Fi / LoRa actifs) : TP1 ↔ TP2 | **3,25 à 3,35 V** | ☐ |
| 16 | Comparer la tension VSW au multimètre (+ de C3) à la valeur **Bat** publiée | Écart **≤ 0,1 V** ; sinon corriger le calibre (calcul ci-dessous) | ☐ |

**Calibre** (3,2 par défaut ; ThRemise 3,3, ThNomade 3,35 ; cartes C3 : 3,22 à 3,30) :
nouveau calibre = calibre actuel × VSW mesurée ÷ Bat publiée. Il ne se règle que sur la **page Web du firmware Wi-Fi
`xiao_s3`** (champ « Calibre », pas de commande `SET`, pas de page en LoRa) : interrupteur sur arrêt, téléverser
`xiao_s3` par l'USB, saisir le calibre (et la tension minimale 3,6 V), enregistrer, puis remettre le profil LoRa.
La mesure au démarrage, pendant l'émission radio, est un peu plus basse : comparer sur plusieurs trames.

**ThCour : pas d'étape 4**, passer directement à l'étape 5.

### Étape 4a — Flotteur (cuve, ThRemise)

Composants : **R4** (10 kΩ) et **R5** (1 kΩ) debout, **C7** (100 nF), bornier **J5 « FLOTTEUR »** ; serrer les deux
fils du flotteur dans J5 (sans sens).

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 17 | Arrêt : continuité D0 ↔ R5, J5-2 ↔ GND | Continuité | ☐ |
| 18 | Marche, flotteur **ouvert** (bas) : tension D0 ↔ GND (sur C7) | **≈ 3,3 V** | ☐ |
| 19 | Flotteur **fermé** (relevé) : même mesure | **≈ 0 V** | ☐ |
| 20 | Home Assistant : basculer le flotteur | Ouvert = **cuve vide** (valeur 1), fermé = **cuve pleine** (0) ; trame confirmée (« FlotteurRemise ACK ») | ☐ |

### Étape 4b — Jour / nuit (cave, ThCave)

Composants : **R6** (10 kΩ, couchée sous le texte « Capteur S3 »), bornier **J6** (bord gauche, sous J1) ; serrer les
deux pattes ou fils de la **GL5528** dans J6 (sans sens).

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 21 | Arrêt : continuité **D3 ↔ J6-1** et **D2 ↔ J6-2** | Continuité | ☐ |
| 22 | Marche, pièce éclairée | Trame jour / nuit (**JnCave**) : éclairement élevé (en %), état **JOUR** | ☐ |
| 23 | Cacher la photorésistance (doigt, cache opaque) jusqu'à la mesure suivante | Éclairement < 20 %, état **NUIT** | ☐ |

### Étape 5 — Contrôle final

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 24 | 15 min d'éveil continu (deep sleep décoché) | **Aucun redémarrage** (C5 tient les pointes Wi-Fi / LoRa) | ☐ |
| 25 | Réglages du nœud (`Doc/Réglages des nœuds.md`) : forçages, délais d'alerte, sommeil 900 s, puis **deep sleep coché en dernier** | Réveils réguliers dans Home Assistant (cause TIMER) | ☐ |
| 26 | Cuve : flotteur basculé pendant le sommeil | **Réveil immédiat** (cause EXT1) et trame du flotteur | ☐ |
| 27 | Courant en veille : multimètre sur mA (puis µA) en série avec les piles, **branché une fois le nœud endormi**, **retiré avant le réveil** | Valeur à noter au § 6 (référence à établir) | ☐ |
| 28 | Mise en boîtier : passage des fils, interrupteur en paroi, DHT20 à l'extérieur ; nouveau réveil | Trames normales, RSSI LoRa noté | ☐ |
| 29 | ThCour : posé à la place de ThNomade dans la cour, ThNomade arrêté ; une nuit de mesures | Réveils réguliers, réception LoRa sans trou ; températures cohérentes avec celles de ThNomade | ☐ |

## 5. Si un défaut apparaît

| Symptôme | Vérifier |
|---|---|
| Point 6 à 0 V | Sens du fil rouge sur J3, sens de D2 (bague côté J4), position de l'interrupteur, câble de J4 |
| Point 7 qui décroît (2,8–2,9 V) | **C4** absent ou 100 nF sans C5 ; sinon U1 défectueux (constaté sur une carte C3 Xiao : l'essayer sur un support) |
| Point 7 à 0 V, U1 chaud | U1 à l'envers (face plate), court-circuit sur le 3V3 |
| VSW > 6,2 V | Piles trop neuves pour le MCP1700 : piles un peu entamées, ou MCP1702 (entrée 13,2 V, mais chute 0,65 V) |
| Bat publiée absurde (≈ 0 ou très haute) | R2 / R3 inversées ou mal soudées, calibre resté à une ancienne valeur (4,3 : ancien pont 330 k) |
| Pas de trame Temp / Hum | DHT20 : sens du câble (+ − SCL SDA = J1 1 à 4), D4 ↔ SDA, D5 ↔ SCL |
| Aucune trame du tout | Relais LoRa en marche ? Antenne LoRa ; nœud resté en mode téléchargement : couper et remettre l'interrupteur |
| Redémarrages en Wi-Fi / LoRa | Soudures de C5 ; C5 à faible résistance interne (Rubycon ZLH, même taille) ; piles faibles |
| Flotteur toujours à 1 ou à 0 | Fils serrés dans J5, R4 / R5, continuité D0 ↔ R5 ; contact du flotteur à l'ohmmètre |
| Jour / nuit figé | Photorésistance bien serrée dans J6, R6, continuités D2 ↔ J6-2 et D3 ↔ J6-1 ; profil `ThCave_Xiao_S3` |

Pièges de diagnostic :

- **Nœud invisible sur l'USB** : il dort (USB coupé en deep sleep). Le sortir du deep sleep par Home Assistant, puis
  le redémarrer par l'interrupteur.
- **USB branché : toujours interrupteur sur arrêt.** Le nœud est alors alimenté par l'USB seul, la mesure Bat
  ne signifie rien.
- **Un moniteur série muet ne prouve rien** : les profils de production n'écrivent presque rien. Le repère le plus sûr
  est Home Assistant (ou la page du relais LoRa).
- Avant un test à l'ohmmètre, vérifier que le cordon rouge n'est pas resté sur la borne 10 A (faux « infini »).

## 6. Résultats

| Date | Nœud (profil) | Étapes validées | Remarques |
|---|---|---|---|
| | | | |
