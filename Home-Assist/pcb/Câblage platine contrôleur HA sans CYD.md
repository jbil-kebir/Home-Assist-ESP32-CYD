# Câblage platine contrôleur HA sans CYD

Fiche du 25/12/2026. But : essayer le programme **principal-sans-cyd** de Home-Assist avec le même câblage que la future carte « Controleur HA », avant de la commander. **Essais A (sans DHT20) et D (DHT20) réussis dans la nuit du 25 au 26/12/2026.**

![Schéma de montage](<Câblage platine contrôleur HA sans CYD.svg>)

## 1. Fils à poser

| ☐ | DevKit | Vers |
|---|---|---|
| ☐ | **3V3** | CC1101 – 2, VCC |
| ☐ | GND | CC1101 – 1, GND |
| ☐ | G22 (GPIO 22) | CC1101 – 3, GDO0 |
| ☐ | **G21 (GPIO 21)** | CC1101 – 4, CSN (GPIO 27 sur l’ancienne platine) |
| ☐ | G18 (GPIO 18) | CC1101 – 5, SCK |
| ☐ | G23 (GPIO 23) | CC1101 – 6, MOSI |
| ☐ | G19 (GPIO 19) | CC1101 – 7, MISO |
| ☐ | non relié | CC1101 – 8, GDO2 |
| ☐ | – | 100 µF 25 V et 100 nF entre VCC et GND du CC1101 |
| ☐ | **3V3** | DHT20 – 1, VCC (+) |
| ☐ | GND (entre G12 et G13) | DHT20 – 2, GND (−) |
| ☐ | G26 (GPIO 26) | DHT20 – 3, SCL |
| ☐ | G5 (GPIO 5) | DHT20 – 4, SDA |

- **DHT20** : module à 4 broches, avec ses résistances de tirage. Vérifier les repères écrits sur le module avant de brancher. La carte démarre aussi sans lui.
- Ne pas utiliser SD0, SD1, SD2, SD3, CLK et CMD : ils servent à la mémoire de l’ESP32.
- Pas de MP1584EN, de bloc 12 V ni de XIAO LoRa sur cette platine.
- **Essai du relais (XIAO S3 + LoRa)** : l’alimenter par sa propre prise USB, sans fil vers la platine. Sur la future carte : par sa broche 5V, à travers une diode 1N5819, jamais par le 3V3.

## 2. Contrôles avant le programme

1. Sans rien alimenter et **sans le CC1101**, vérifier au multimètre qu’il n’y a pas de court-circuit entre 3V3 et GND.
2. Brancher l’USB : mesurer **3,3 V** entre les fils VCC et GND du CC1101, aux bons endroits. Débrancher.
3. Visser l’antenne, brancher le CC1101, puis rebrancher l’USB. Rien ne doit chauffer.

## 3. Précautions pour les essais

La platine a **le même rôle que le CYD principal en service**. Risques à éviter :

- **Double émission radio :** les deux répondraient aux mêmes ordres. Le profil d’essai coupe les émissions (DISABLE_EFFECTEUR_CHAUDIERE et DISABLE_EFFECTEUR_RC_SWITCH).
- **Faux états dans Home Assistant :** dès sa connexion MQTT, la platine publie ses propres états (chaudière, lampes, chauffages). Pas de MQTT tant que le CYD principal est allumé.
- **Anciens réglages :** la mémoire de ce DevKit contient ceux d’un ancien programme ; son thermomètre s’y appelle « ThChRDC ». À effacer avant l’essai B, sinon il se ferait passer pour le vrai ThChRDC.
- **Fausse panne de ThCYD :** sans DHT20, décocher « Actif » pour le thermomètre local avant de régler le MQTT.

**Si le démarrage reste bloqué sur « Initialisation CC1101... »**, le CC1101 ne répond pas : vérifier son alimentation, puis les fils MISO (7) et CSN (4).

## 4. Ordre des essais

| ☐ | Essai | CYD principal |
|---|---|---|
| ☑ | A. Démarrage, CC1101 présent, Wi-Fi, page web. Profil **principal-sans-cyd-essai** (MQTT et émissions coupés) | allumé |
| ☐ | B. MQTT et Home Assistant, toujours sans émission | **éteint** |
| ☐ | C. Émissions : une lampe, puis la chaudière | **éteint** |
| ☑ | D. DHT20 (emprunté à ThCave) : température et humidité. Profil **principal-sans-cyd-essai** | allumé |
