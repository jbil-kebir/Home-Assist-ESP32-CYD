# Sauvegarde de la configuration d'une carte

Notice du 26/12/2026. Elle explique comment enregistrer les réglages d'une carte dans un fichier (export) et les remettre sur la même carte ou sur une carte de remplacement (import).

## 1. Cartes concernées

| Carte | Version minimale | Accès |
|---|---|---|
| CYD principal | Home-Assist 4.9 | bouton « Sauvegarde » de la page d'accueil |
| CYD auxiliaire | Home-Assist 4.9 | bouton « Sauvegarde » de la page d'accueil |
| Contrôleur sans CYD | Home-Assist 4.9 | bouton « Sauvegarde » de la page d'accueil |
| Relais LoRa | Relais-Lora 3.2 | lien « Sauvegarde » de la page d'accueil |

Les nœuds capteurs (programme Capteur) n'ont pas encore cette page.

Adresse directe : `http://<adresse IP de la carte>/config`. Le navigateur demande l'utilisateur `ota` et le mot de passe de la page `/update` (OTA_MOT_DE_PASSE du fichier `secret.h`).

## 2. Exporter

1. Ouvrir la page d'accueil de la carte, puis « Sauvegarde ».
2. Cocher « Inclure les mots de passe » seulement si le fichier doit servir à une carte neuve.
3. Cliquer sur « Télécharger le fichier ».

Le fichier s'appelle `config_<nom>_<date>.json`, avec `_avec-mdp` à la fin s'il contient les mots de passe. L'export ne modifie rien et la carte continue de fonctionner.

**Attention :** les mots de passe du Wi-Fi et du MQTT sont écrits en clair dans un fichier « avec-mdp ». Ne pas l'envoyer par mail et ne pas le mettre sur GitHub.

**Quand exporter :** après chaque changement de réglage important, et avant tout import.

## 3. Importer

1. Exporter d'abord la configuration actuelle de la carte, pour pouvoir revenir en arrière.
2. Page « Sauvegarde » : choisir le fichier, puis « Vérifier le fichier ». Rien n'est encore écrit.
3. Lire le tableau : réglage, valeur actuelle, nouvelle valeur. Les mots de passe restent masqués.
4. Si le fichier vient d'une autre carte, **éteindre cette autre carte**.
5. Cliquer sur « Appliquer et redémarrer » dans les 10 minutes, ou sur « Annuler ».
6. Après le redémarrage, rouvrir la page et vérifier le même fichier : le résultat doit être « 0 réglage(s) à changer ».

Règles de l'import :

- un réglage absent du fichier garde sa valeur sur la carte ;
- sans mots de passe dans le fichier, ceux de la carte sont gardés ;
- un fichier abîmé, incomplet ou d'un autre type de carte est refusé, sans rien modifier.

## 4. Ce qui n'est pas repris

- Les broches, liées au câblage de chaque carte.
- Les états en cours : chaudière, lampes, maintenance, sommeil.
- Les anciennes clés que le programme n'utilise plus.
- Les réglages d'écran, sur une carte sans écran.
- Sur le relais, les commandes en attente pour les capteurs LoRa.

La liste exacte est en bas de la page, sous « Clés jamais exportées ni importées ».

## 5. Quel fichier pour quelle carte

| Fichier exporté depuis | Peut être importé sur |
|---|---|
| CYD principal | CYD principal, contrôleur sans CYD |
| Contrôleur sans CYD | contrôleur sans CYD, CYD principal |
| CYD auxiliaire | CYD auxiliaire |
| Relais LoRa | relais LoRa |

## 6. Remplacer une carte en panne

Il faut un fichier exporté **avec les mots de passe** avant la panne.

1. Débrancher l'ancienne carte. Deux cartes de même rôle enverraient les mêmes ordres.
2. Installer sur la carte neuve le programme du même rôle, puis la connecter au Wi-Fi (voir ci-dessous).
3. Ouvrir sa page `/config`, importer le fichier, appliquer.
4. Retrouver sa nouvelle adresse IP dans la box : elle est souvent différente de celle de l'ancienne carte.
5. Contrôler dans Home Assistant que les mesures arrivent, puis essayer une commande.

Première connexion au Wi-Fi d'une carte neuve :

- **Home-Assist :** décommenter `FORCE_CONNEXION_WIFI` dans `global.h`. Le Wi-Fi et le MQTT viennent alors de `secret.h`.
- **Relais-Lora :** décommenter `__PREMIER_DEMARRAGE__` dans `global.h` et y mettre le nom et le mot de passe du Wi-Fi.

Après l'import, recommenter la ligne, effacer les identifiants saisis dans `global.h` et réinstaller le programme.

## 7. Messages et solutions

| Message | Cause et solution |
|---|---|
| Fichier d'un autre type de carte | Voir le tableau du § 5. |
| Fichier abîmé ou incomplet | Refaire l'export. Ne pas modifier le fichier à la main. |
| Le réseau Wi-Fi change mais son mot de passe n'est pas dans le fichier | La carte risque de ne plus se connecter. Annuler et refaire l'export avec les mots de passe. |
| Vérification trop ancienne ou déjà utilisée | Plus de 10 minutes écoulées : revérifier le fichier. |
| Import incomplet | Certains réglages n'ont pas été écrits. Refaire l'import après le redémarrage. |
| Place insuffisante dans la mémoire des réglages | Rien n'a été écrit. Sur un CYD ou le contrôleur sans CYD, supprimer les clés obsolètes depuis la page `/nvs`. |
