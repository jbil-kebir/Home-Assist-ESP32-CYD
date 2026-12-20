# Boîtier Capteur S3 DHT20-Cour-Piles (ThCour)

12/12/2026 — boîtier du capteur de la cour **ThCour** (carte Capteur S3 V 1.0, XIAO ESP32-S3 + Wio-SX1262, 4 piles AA,
interrupteur MTS-102, DHT20), posé **sous l'auvent, sur un rebord de fenêtre** (à l'abri de la pluie et du soleil direct).

C'est une **copie du boîtier « Capteur S3 DHT20-Cuve-Piles »** dont on a retiré la fente du fil du flotteur et le pont de
serre-câble (paroi basse). Tout le reste est identique : dimensions extérieures, plots de la carte, support de piles,
trappe à glissière, interrupteur sur la paroi basse, DHT20 vissé dehors sur la paroi haute (trou M3 + trou du câble avec
rainure de 2 mm pour la fiche JST), appuis des antennes Wi-Fi et LoRa. Voir la fiche du boîtier Cuve pour le détail.

## Fichiers

| Fichier | Contenu |
|---|---|
| `boitier_s3_cour.scad` | modèle OpenSCAD (Customizer : `piece`) |
| `A_CONVERTIR_INSERTS_s3_cour_boite.stl` | boîte |
| `A_CONVERTIR_INSERTS_s3_cour_couvercle.stl` | couvercle (4 vis M3) |
| `A_CONVERTIR_INSERTS_s3_cour_socle.stl` | socle sous la boîte |
| `A_CONVERTIR_INSERTS_s3_cour_trappe.stl` | trappe des piles |
| `apercu_eclate.png`, `apercu_paroi_haute.png` | aperçus |

## Impression

PETG (abri sous auvent ; l'ASA ne serait utile qu'en plein soleil). Cotes validées le 12/12/2026 sur la
Centauri Carbon 2 avec la plaquette d'essai (en PLA ; confirmation PETG en cours).
Sur la carte : J5, R4, R5, C7 (flotteur) non montés.
