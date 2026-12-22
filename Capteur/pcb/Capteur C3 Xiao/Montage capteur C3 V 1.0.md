# Montage d'un capteur sur la carte Capteur C3 Xiao V 1.0

Montage pas à pas d'un nœud Wi-Fi sur le circuit imprimé **Capteur C3 Xiao V 1.0** (« Capteur C3 Xiao - V 1.0 -
Novembre 2026 », 46 × 65 mm, Gerber `CapteurC3Xiao_Gerber_2026-11-14.zip`, XIAO ESP32-C3). Trois variantes :

| Variante | Nœud | Mesures | Alimentation | Profil PlatformIO |
|---|---|---|---|---|
| **Chaudière USB** | ThSdb | température / humidité + voyant de la chaudière (TCS34725) + LED témoin | USB-C du XIAO | `ThSdb_Xiao_C3` |
| **Chaudière piles** | ThSdb | les mêmes + tension des piles | 4 piles AA | `ThSdb_Xiao_C3` |
| **Piles** | ThChRDC, ThCh1er | température / humidité + piles | 4 piles AA | `ThChRDC_Xiao_C3`, `ThCh1er_Xiao_C3` |

Les variantes **cuve** (flotteur) et **jour / nuit** de cette carte ne sont pas utilisées (la cuve et la cave sont sur
la carte S3 LoRa) ; leurs schémas sont dans `CapteurC3Xiao.md` § 1.3 b et d. Pièces en plus de la variante Piles :
cuve : J5 bornier XY301V-A-5.0-2P, R4 10 kΩ (PCF14JT10K0), R5 1 kΩ (PCF14JT1K00), C7 100 nF (C320C104K5R5TA), flotteur
normalement ouvert ; jour / nuit : J6 bornier XY301V-A-5.0-2P, R6 10 kΩ, R5, C7, photorésistance GL5528 (**R4 ou R6,
jamais les deux**).

Les composants sont soudés **par blocs**, avec **un test après chaque bloc** : on ne passe au bloc suivant que si le
test est bon. Cette fiche remplace l'ancienne liste `Composants.md` (références d'achat au § 3).

Références : description de la carte et schémas de câblage `CapteurC3Xiao.md` (§ 1.3 c pour la chaudière, § 1.3 a
pour les piles), liste exacte des pièces dessinées `BOM_Capteur C3 Xiao.xlsx`, boîtiers
`../../boitier/Capteur C3 Xiao Chaudiere-USB/` et `../../boitier/Capteur C3 Xiao DHT20-Piles/`, réglages des nœuds
`doc/Réglages des nœuds.md`, chaudière `Doc/Chaudiere-AD200.md`.

## 1. À savoir avant de commencer

### 1.1 Chaudière (ThSdb)

- **Deux versions de ThSdb**, même carte, même profil `ThSdb_Xiao_C3` (mesure des piles comprise) :
  - **USB** : rien de la bande alimentation n'est monté (ni J3, D2, J4, C3, U1, C4, C5, ni R2, R3, C6) ; le XIAO est
    alimenté par sa prise USB-C. La trame **Bat** n'a alors **aucune signification** (D2 reliée à rien) ;
  - **piles** : la bande alimentation et le pont de mesure sont montés comme sur la variante Piles (§ 1.2 s'applique
    aussi : interrupteur sur arrêt avant l'USB, C4, calibre). Deep sleep indispensable (600 s, `doc/Réglages des nœuds.md`).
  - Le boîtier imprimé `Capteur C3 Xiao Chaudiere-USB` est celui de la version **USB** (fente USB-C, pas de place pour
    le support de piles ni d'interrupteur en paroi) : la version piles demande un autre boîtier.
- Jamais montés : flotteur (J5, R4, R5, C7), jour / nuit (J6, R6).
- **Reprendre le XIAO du ThSdb actuel** : il est déjà configuré (nom, topic, seuils du TCS34725, IP 192.168.1.128) et
  ses broches sont **les mêmes** sur cette carte (SDA GPIO 6 = D4, SCL GPIO 7 = D5, LED GPIO 20 = D7) : rien à
  ressaisir. Le nœud est absent de Home Assistant pendant l'échange : le CYD continue à commander la chaudière, seul
  l'état réel (trames `Del`) manque.
- **LED D1 : pattes à garder longues**. Dans le boîtier, la LED sort par un trou de la paroi : pattes d'environ
  **6,5 mm à la verticale** au-dessus de la carte, puis pliées à 90° vers le bord (environ 4,8 mm). Ne pas la plaquer
  contre la carte. Pliage définitif au montage dans le boîtier.
- **Câbles des modules** soudés avant la mise en boîtier, terminés par leur fiche JST (capteurs démontables) :
  - DHT20 → J1, 4 broches : **1 = +, 2 = −, 3 = SCL, 4 = SDA** ;
  - TCS34725 → J2, 5 broches : **1 = VIN, 2 = GND, 3 = SCL, 4 = SDA, 5 = LED** du module (reliée à GND : sa LED blanche
    reste éteinte) ; les broches 3V3 et INT du module restent libres. Souder du côté **sans composants** du module.

### 1.2 Piles (ThChRDC, ThCh1er, ThSdb version piles)

- **Interrupteur sur arrêt avant de brancher l'USB** (écrit sur la carte : « USB : INTER sur ARRET »). Sinon le
  régulateur du XIAO et le MCP1700 alimentent le 3V3 en même temps.
- **C4 = céramique 1 µF** (marquage **105**), pas un 100 nF (104) : il évite l'oscillation du MCP1700. Faute de 1 µF,
  un 100 nF convient à condition que **C5 (470 µF) soit soudé** (cartes 2 et 3, 28/11 : stables).
- **4 piles neuves ≈ 6,4 V** : après D2 (≈ 0,3 V), le MCP1700 reçoit ≈ 6,0–6,1 V, à la limite de ses 6,0 V de
  fonctionnement (6,5 V maximum absolu). Si le point 9 dépasse 6,2 V, prendre des piles un peu entamées.
- **Programme** : capteurs fixés par le profil ; identité, broches, calibre et seuil des piles en NVS, saisis sur la
  **page Web du nœud** (firmware Wi-Fi : la page existe aussi en production).
  - Repartir de préférence du **XIAO du nœud**, déjà configuré.
  - **XIAO neuf ou repris d'un autre nœud** : effacer la flash (`pio run -e xiao_c3 -t erase`), téléverser le profil
    du nœud par l'USB, puis sur sa page Web : nom, topic de configuration, **SDA 6 / SCL 7**, **mesure des piles
    GPIO 4 (D2)**, DHT20 + batterie actifs, calibre 3,2, tension minimale 3,6 V. **Un XIAO qui garde l'identité ou les
    broches d'un autre nœud publie sous son nom ou mesure de travers** : ne jamais l'allumer tel quel.

## 2. Repères de sens (toutes variantes)

- **XIAO** : **USB-C vers le bord droit** (sérigraphie « XIAO ESP32-C3 ») ; barrettes femelles enfichées sur le XIAO
  pendant la soudure, pour qu'elles restent droites.
- **Électrolytiques** : patte longue = +, bande = − ; `+` côté 3V3 pour C2 et C5, côté VSW pour C3.
- **D1 LED bleue** (chaudière) : patte longue (anode) côté **R1**, méplat / patte courte côté GND, comme sur la
  sérigraphie.
- **D2 1N5819** (piles) : bague (cathode) **côté interrupteur** (J4).
- **U1 MCP1700** (piles) : face plate comme sur la sérigraphie ; vue face plate, pattes en bas : **1 GND, 2 IN, 3 OUT**.

## 3. Composants à préparer

Pour **une carte**, rangés par étape de montage (§ 4) : préparer chaque lot avant de commencer, cocher la colonne
« Prêt ». Colonnes : ✔ = à monter, – = ne pas monter. **Jamais montés** sur ces trois variantes : **J5, R4, R5, C7,
J6, R6** (flotteur, jour / nuit).

| Étape | Repère | Composant | Référence | Qté | Chaud. USB | Chaud. piles | Piles | Prêt |
|---|---|---|---|---|---|---|---|---|
| 1 | C1 | Céramique 100 nF | C320C104K5R5TA | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | C2 | Électrolytique 10 µF 16 V (Ø 5, pas 2,0) | UVR1C100MDD | 1 | ✔ | ✔ | ✔ | ☐ |
| 1 | TP1–TP4 | Points de test 3V3, GND, SDA, SCL (barrette mâle 1 broche) | PZ254V-11-01P | 4 | ✔ | ✔ | ✔ | ☐ |
| 2 | R1 | Résistance 100 Ω 1/4 W | PCF14JT100R | 1 | ✔ | ✔ | – | ☐ |
| 2 | D1 | LED bleue 5 mm (pattes longues, § 1.1) | XL-502UBC | 1 | ✔ | ✔ | – | ☐ |
| 2P | D2 | Diode Schottky 1N5819 | 1N5819 | 1 | – | ✔ | ✔ | ☐ |
| 2P | J3 | Bornier à vis 2 points pas 5,0 (piles) | XY301V-A-5.0-2P | 1 | – | ✔ | ✔ | ☐ |
| 2P | J4 | Embase JST-XH 2 broches (interrupteur) | B2B-XH-A(LF)(SN) | 1 | – | ✔ | ✔ | ☐ |
| 2P | C3 | Électrolytique 10 µF 16 V (Ø 5, pas 2,0) | UVR1C100MDD | 1 | – | ✔ | ✔ | ☐ |
| 2P | U1 | Régulateur 3,3 V TO-92 (ou MCP1702-3302E, même brochage) | MCP1700-3302E/TO | 1 | – | ✔ | ✔ | ☐ |
| 2P | C4 | Céramique **1 µF** (105) | RDER71H105K2K1H03B | 1 | – | ✔ | ✔ | ☐ |
| 2P | C5 | Électrolytique 470 µF 10 V (Ø 6,3, pas 2,5) | UVR1A471MED1TA | 1 | – | ✔ | ✔ | ☐ |
| 2P | – | Support 4 piles AA + 4 piles alcalines neuves | – | 1 | – | ✔ | ✔ | ☐ |
| 2P | – | Interrupteur MTS-102 + câble JST-XH 2 broches serti + gaine | – | 1 | – | ✔ | ✔ | ☐ |
| 3P | R2 | Résistance **220 kΩ** 1/4 W | PCF14JT220K | 1 | – | ✔ | ✔ | ☐ |
| 3P | R3 | Résistance 100 kΩ 1/4 W | PCF14JT100K | 1 | – | ✔ | ✔ | ☐ |
| 3P | C6 | Céramique 100 nF | C320C104K5R5TA | 1 | – | ✔ | ✔ | ☐ |
| 4 | A1 | Barrette femelle 1 × 7 au pas de 2,54 mm | – | 2 | ✔ | ✔ | ✔ | ☐ |
| 4 | J1 | Embase JST-XH 4 broches (DHT20) | B4B-XH-A(LF)(SN) | 1 | ✔ | ✔ | ✔ | ☐ |
| 4 | J2 | Embase JST-XH 5 broches (TCS34725) | B5B-XH-A(LF)(SN) | 1 | ✔ | ✔ | – | ☐ |
| 5 | A1 | XIAO ESP32-C3 + 2 barrettes mâles 1 × 7 (soudées dessous) + antenne Wi-Fi U.FL | – | 1 | ✔ | ✔ | ✔ | ☐ |
| 5 | – | Module DHT20 + câble JST-XH 4 broches serti 20 cm + gaine | – | 1 | ✔ | ✔ | ✔ | ☐ |
| 5 | – | Module TCS34725 + câble JST-XH 5 broches serti 20 cm + gaine | – | 1 | ✔ | ✔ | – | ☐ |
| 5 | – | Bloc USB 5 V + câble USB-C (fiche 11 × 6 mm au plus) | – | 1 | ✔ | – | – | ☐ |
| 6 | – | Boîtier imprimé (inserts posés) + vis M3 × 8 + rondelles 0,6 mm | – | 1 | ✔ | ✔ | ✔ | ☐ |
| 6 | – | Boîtier chaudière USB : 2 vis M2 × 8 + 2 écrous M2 (TCS34725), vis M3 + écrou (DHT20), 4 vis à bois Ø 4 tête fraisée | – | 1 | ✔ | – | – | ☐ |

Récapitulatif par valeur, pour sortir les pièces des tiroirs en une fois :

| Composant | Chaud. USB | Chaud. piles | Piles | Repères |
|---|---|---|---|---|
| Résistance 100 Ω | 1 | 1 | – | R1 |
| Résistance 220 kΩ | – | 1 | 1 | R2 |
| Résistance 100 kΩ | – | 1 | 1 | R3 |
| Céramique 100 nF | 1 | 2 | 2 | C1 ; C6 (piles) |
| Céramique 1 µF | – | 1 | 1 | C4 |
| Électrolytique 10 µF 16 V | 1 | 2 | 2 | C2 ; C3 (piles) |
| Électrolytique 470 µF 10 V | – | 1 | 1 | C5 |
| LED bleue 5 mm | 1 | 1 | – | D1 |
| Diode Schottky 1N5819 | – | 1 | 1 | D2 |
| MCP1700-3302E (TO-92) | – | 1 | 1 | U1 |
| Bornier XY301V 2P pas 5,0 | – | 1 | 1 | J3 |
| Embase JST-XH 2 / 4 / 5 broches | – / 1 / 1 | 1 / 1 / 1 | 1 / 1 / – | J4 / J1 / J2 |
| Point de test (barrette mâle 1 broche) | 4 | 4 | 4 | TP1–TP4 |
| Barrette femelle 1 × 7 | 2 | 2 | 2 | A1 |
| XIAO ESP32-C3 + antenne | 1 | 1 | 1 | A1 |
| Module DHT20 + câble JST-XH 4 broches | 1 | 1 | 1 | J1 |
| Module TCS34725 + câble JST-XH 5 broches | 1 | 1 | – | J2 |
| Bloc USB 5 V + câble USB-C | 1 | – | – | prise du XIAO |
| Interrupteur MTS-102 + câble JST-XH 2 broches | – | 1 | 1 | J4 |
| Support 4 AA + 4 piles alcalines | – | 1 | 1 | J3 |
| Gaine thermorétractable | – | – | – | soudures des modules et de l'interrupteur |

## 4. Montage pas à pas

Dans chaque bloc, souder dans l'ordre des hauteurs : diodes, résistances, régulateur, condensateurs céramiques,
électrolytiques, embases et borniers, barrettes. Noter les mesures dans la colonne « Résultat ».

Ordre des étapes : **Chaudière USB** : 0, 1, 2, 4, 5C, 6C. **Chaudière piles** : 0, 1, 2, 2P, 3P, 4, 5C (USB débranché,
interrupteur sur marche au point 18), puis points 29 à 33 (3V3 éveillé, calibre, éveil continu, deep sleep, courant de
veille), puis 6C. **Piles** : 0, 1, 2P, 3P, 4, 5P, 6P.

### Étape 0 — Carte nue (toutes variantes)

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 1 | Inspection à la loupe | Pas de pont de cuivre, pas de piste coupée | ☐ |
| 2 | Continuité 3V3 ↔ GND (TP1 ↔ TP2) ; piles : aussi J3-1 (VPIL+) ↔ GND et J4-2 (VSW) ↔ GND | **Pas de court-circuit** | ☐ |

### Étape 1 — Découplage du XIAO et points de test (toutes variantes)

Composants : **C1**, **C2**, **TP1–TP4**.

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 3 | Continuité TP1 ↔ TP2 | **Pas de court-circuit** (C2 se charge : l'ohmmètre monte) | ☐ |

### Étape 2 — LED témoin (chaudière, les deux versions)

Composants : **R1** (100 Ω), **D1** (LED bleue, pattes longues : § 1.1, anode côté R1).

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 4 | Multimètre sur le test diode : pointe rouge sur la patte D7 de A1 (barrette pas encore posée : pastille), noire sur TP2 | La LED **s'allume faiblement**, ou le multimètre affiche ≈ 2,5–3 V (seuil d'une LED bleue) ; **OL** pointes inversées | ☐ |
| 5 | Hauteur de la LED : bas de la collerette à environ **6,5 mm** au-dessus de la carte, pattes droites | Pliage au montage du boîtier | ☐ |

### Étape 2P — Alimentation par piles (sans XIAO)

Composants : **D2**, **J3**, **J4**, **C3**, **U1**, **C4**, **C5**. Brancher l'interrupteur sur J4 (fils soudés sur
la cosse **centrale** et sur **une cosse latérale**, gaine ; la position du levier qui ferme le contact est
**marche**) et les fils du support de piles sur J3, **rouge sur « + »** (vérifié au multimètre), piles retirées.

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 6 | Piles absentes, interrupteur sur marche : continuité VSW ↔ GND (+ de C3) et TP1 ↔ TP2 | **Pas de court-circuit** | ☐ |
| 7 | Piles en place, interrupteur sur **arrêt** : tension sur le + de C3 (VSW) | **0 V** | ☐ |
| 8 | Tension aux bornes du support (J3) | **6,0 à 6,4 V** (piles neuves) | ☐ |
| 9 | Interrupteur sur **marche** : tension sur le + de C3 (VSW) | J3 moins ≈ 0,3 V, **au plus 6,2 V** | ☐ |
| 10 | TP1 (3V3) ↔ TP2 (GND), pendant 1 min | **3,25 à 3,35 V, stable** (une tension qui décroît = C4 absent ou U1 défectueux) | ☐ |
| 11 | Toucher U1 | Froid | ☐ |

### Étape 3P — Mesure des piles

Composants : **R2** (220 kΩ), **R3** (100 kΩ), **C6** (100 nF).

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 12 | Marche : tension aux bornes de R3 (VMES ↔ GND) | **VSW ÷ 3,2** (≈ 1,9 V pour 6,0 V) | ☐ |

### Étape 4 — Barrettes et embases (toutes variantes)

Composants : barrettes femelles 1 × 7 de **A1**, **J1** ; chaudière : **J2**.

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 13 | Piles : interrupteur sur arrêt. XIAO absent : continuité 3V3 ↔ GND et 5V ↔ GND sur les barrettes de A1 | **Pas de court-circuit** ; 5V relié à **rien** | ☐ |
| 14 | Continuité **D4 ↔ J1-4 ↔ TP3** (SDA) et **D5 ↔ J1-3 ↔ TP4** (SCL) ; chaudière : aussi **J2-4** (SDA) et **J2-3** (SCL) | Continuité | ☐ |
| 15 | Continuité J1-1 ↔ TP1 (3V3), J1-2 ↔ TP2 (GND) ; chaudière : J2-1 ↔ TP1, J2-2 et J2-5 ↔ TP2 | Continuité | ☐ |

### Étape 5C — XIAO et modules (chaudière, ThSdb, les deux versions)

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 16 | XIAO du ThSdb actuel, hors carte, branché à l'USB du PC : téléverser `ThSdb_Xiao_C3` (ou `ThSdb_Xiao_C3_ota`) s'il n'a pas la dernière version | Téléversement réussi | ☐ |
| 17 | XIAO débranché (piles : interrupteur sur **arrêt**) : l'enficher (**USB-C vers le bord droit**), brancher l'antenne, le DHT20 sur J1 et le TCS34725 sur J2 | – | ☐ |
| 18 | USB : bloc USB 5 V branché ; piles : USB débranché, interrupteur sur **marche**. TP1 ↔ TP2 | **3,25 à 3,35 V** | ☐ |
| 19 | Home Assistant (vue Nœuds capteurs) | ThSdb en ligne, trames **Temp**, **Hum** ; RSSI noté | ☐ |
| 20 | Voyant du TCS34725 : module retourné face à une lampe, puis caché | La trame `Del` (CoulSdb) passe à **1** puis à **0** ; la LED D1 **s'allume** puis **s'éteint** | ☐ |

### Étape 6C — Mise en boîtier et contrôle final (chaudière)

Version piles : pas encore de boîtier (§ 1.1) ; faire les points 22 à 25 hors boîtier.

Montage du boîtier : `../../boitier/Capteur C3 Xiao Chaudiere-USB/Boîtier Capteur C3 Xiao Chaudiere-USB.md` § 4
(points 3 à 10 ; inserts déjà posés).

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 21 | Boîtier vissé sur le coffrage, TCS34725 face au voyant, couvercle fermé, USB branché | ThSdb en ligne, Temp / Hum normales (DHT20 dehors, sur le couvercle) | ☐ |
| 22 | Depuis le CYD ou Home Assistant : chaudière **ON**, attendre 15 s | Trame `Del` = **1** (état réel ON), LED D1 allumée | ☐ |
| 23 | Chaudière **OFF**, attendre 15 s | Trame `Del` = **0**, LED D1 éteinte | ☐ |
| 24 | Si 22 ou 23 échoue : cocher « Mesures brutes » sur la page Web de ThSdb, relever rouge et intensité brûleur allumé / éteint, régler les seuils au milieu (`Doc/Chaudiere-AD200.md` § 3.4 et § 5), décocher « Mesures brutes » | Écart net entre allumé et éteint | ☐ |
| 25 | Réglages du nœud (`doc/Réglages des nœuds.md`, ligne ThSdb ; deep sleep selon la saison, `Doc/Chaudiere-AD200.md` § 5) | Réglages relus sur la page Web | ☐ |

### Étape 5P — XIAO et DHT20 (piles, ThChRDC, ThCh1er)

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 26 | XIAO configuré (§ 1.2), hors carte : téléverser par l'USB le profil `ThChRDC_Xiao_C3` ou `ThCh1er_Xiao_C3` (rien à faire si le XIAO vient du nœud, déjà à jour) | Téléversement réussi | ☐ |
| 27 | Interrupteur sur **arrêt**, enficher le XIAO (**USB-C vers le bord droit**), brancher l'antenne et le DHT20 sur J1 | – | ☐ |
| 28 | USB débranché, **marche** | Nœud en ligne : trames **Temp**, **Hum** et **Bat** dans Home Assistant | ☐ |
| 29 | Éveillé (Wi-Fi actif) : TP1 ↔ TP2 | **3,25 à 3,35 V** | ☐ |
| 30 | Comparer la tension VSW au multimètre (+ de C3, nœud éveillé) à la valeur **Bat** publiée | Écart **≤ 0,1 V** ; sinon corriger le calibre (calcul ci-dessous) | ☐ |

**Calibre** (3,2 par défaut ; relevés : ThChRDC 3,22, ThCh1er 3,24) : nouveau calibre = calibre actuel × VSW mesurée
÷ Bat publiée, saisi sur la **page Web du nœud** (champ « Calibre »), nœud éveillé. Le calibre dépend aussi de l'ADC
de la puce : à revérifier à chaque changement de XIAO. La mesure au démarrage, pendant la connexion Wi-Fi, est un peu
plus basse : comparer sur plusieurs trames.

### Étape 6P — Contrôle final (piles)

| N° | Action ou test | Attendu | Résultat |
|---|---|---|---|
| 31 | 15 min d'éveil continu (deep sleep décoché) | **Aucun redémarrage** (C5 tient les pointes Wi-Fi à 19,5 dBm) | ☐ |
| 32 | Réglages du nœud (`doc/Réglages des nœuds.md`) : forçages, délais d'alerte, sommeil 900 s, puis **deep sleep coché en dernier** | Réveils réguliers dans Home Assistant (cause TIMER) | ☐ |
| 33 | Courant en veille : multimètre sur mA (puis µA) en série avec les piles, **branché une fois le nœud endormi**, **retiré avant le réveil** | Valeur à noter au § 6 | ☐ |
| 34 | Mise en boîtier (`../../boitier/Capteur C3 Xiao DHT20-Piles/`) : interrupteur en paroi, DHT20 à l'extérieur ; nouveau réveil | Trames normales, RSSI noté | ☐ |

## 5. Si un défaut apparaît

| Symptôme | Vérifier |
|---|---|
| Point 4 : LED éteinte | Sens de D1 (patte longue côté R1), soudures de R1 |
| Point 18 à 0 V (chaudière) | Bloc USB, câble USB-C, XIAO bien enfiché (barrettes) |
| Pas de trame Temp / Hum | DHT20 : ordre des fils (+ − SCL SDA = J1 1 à 4), continuités du point 14 ; broches SDA 6 / SCL 7 sur la page Web |
| Pas de trame `Del` / LED figée | TCS34725 : ordre des fils sur J2 (1 VIN, 2 GND, 3 SCL, 4 SDA, 5 LED) ; broche LED 20 sur la page Web ; seuils (point 24) |
| LED D1 allumée quand la chaudière est éteinte | Réglage « DEL OFF » de la page Web (0 par défaut, LED vers GND) |
| Trame Bat de ThSdb absurde | Normal en version USB (D2 non câblée, § 1.1) ; en version piles : voir « Bat publiée absurde » |
| Point 9 à 0 V (piles) | Sens du fil rouge sur J3, sens de D2 (bague côté J4), position de l'interrupteur, câble de J4 |
| Point 10 qui décroît (2,8–2,9 V) | **C4** absent ou 100 nF sans C5 ; sinon U1 défectueux (carte 1 : U1 suspect, l'essayer sur un support) |
| Point 10 à 0 V, U1 chaud | U1 à l'envers (face plate), court-circuit sur le 3V3 |
| VSW > 6,2 V | Piles trop neuves pour le MCP1700 : piles un peu entamées, ou MCP1702 (entrée 13,2 V, mais chute 0,65 V) |
| Bat publiée absurde (piles) | R2 / R3 inversées ou mal soudées ; broche de mesure ≠ GPIO 4 sur la page Web ; calibre resté à une ancienne valeur (4,3 : ancien pont 330 k) |
| Redémarrages en Wi-Fi (piles) | Soudures de C5 ; C5 à faible résistance interne (même taille) ; piles faibles |

Pièges de diagnostic :

- **Nœud invisible sur l'USB** : il dort (USB coupé en deep sleep). Le sortir du deep sleep par Home Assistant, puis
  le redémarrer (interrupteur, ou bouton RESET du XIAO).
- **Piles, USB branché : toujours interrupteur sur arrêt.** Le nœud est alors alimenté par l'USB seul, la mesure Bat
  ne signifie rien.
- **Un moniteur série muet ne prouve rien** : les profils de production n'écrivent presque rien. Le repère le plus sûr
  est Home Assistant (ou la page Web du nœud).
- Avant un test à l'ohmmètre, vérifier que le cordon rouge n'est pas resté sur la borne 10 A (faux « infini »).

## 6. Résultats

| Date | Carte | Nœud (profil) | Étapes validées | Remarques |
|---|---|---|---|---|
| 27-28/11/2026 | 1 | – (essai piles) | 0, 1, 2P | Point 10 : 2,8–2,9 V qui décroît, **U1 suspect** ; carte gardée en réserve, U1 à essayer sur le support de la carte 2 |
| 28/11/2026 | 2 | ThCh1er (`ThCh1er_Xiao_C3`) | toutes (montage avant cette fiche) | U1 MCP1700 sur support (barrette femelle) ; C4 = 100 nF faute de 1 µF, C5 470 µF : stable ; calibre 3,24 |
| 28/11/2026 | 3 | ThChRDC (`ThChRDC_Xiao_C3`) | toutes (montage avant cette fiche) | TP1 3,31 V éveillé ; 11 min d'éveil sans redémarrage ; calibre 3,22 |
| | 4 | ThSdb (`ThSdb_Xiao_C3`) | | |
