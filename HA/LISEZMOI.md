# Configuration Home Assistant

Copie de référence du dossier `/config` de Home Assistant (https://ha.jbil.org), pour suivre ses versions avec le code des équipements.

Dernier export : 27/10/2026.

## Contenu

| Fichier | Rôle |
|---|---|
| `configuration.yaml` | Base seulement (découpé le 20/11/2026) : intégrations, `homeassistant: packages`, `http`, notification e-mail, et les `!include` des entités MQTT (HA refuse de fusionner des blocs `mqtt:` venant des paquets) |
| `mqtt/interrupteurs.yaml` | Les 14 interrupteurs MQTT (actionneurs du CYD : Projecteur, Guirlande, Chaudière, Chauffage, Lumière cave… et leurs Enable), inclus par `mqtt: switch: !include` |
| `mqtt/capteurs/` | Capteurs MQTT, **un fichier par nœud** (`thsdb.yaml` : ThSdb + CoulSdb + BatSdb, `thcave.yaml`, `thchrdc.yaml`, `thch1er.yaml`, `thremise.yaml`, `thcyd.yaml`, `cyd.yaml` : journal du CYD), inclus par `mqtt: sensor: !include_dir_merge_list` ; chaque fichier est une liste YAML |
| `packages/chaudiere.yaml` | Thermostat « Chaudière RDC » (`climate`, generic_thermostat ; `min_temp` 6 °C = consigne posée à l'arrêt, `target_temp` 6 °C = consigne de départ si aucune n'est restaurée) et interrupteur modèle « Chaudiere Programme » |
| `packages/chauffage_rdc.yaml` | Thermostat « Chauffage RDC » (23/11/2026) : `climate.chauffage_rdc` (generic_thermostat sur `switch.chauffage_rdc_programmation` — ON_FORCE / OFF_FORCE, Home-Assist 4.8 —, mesure de ThChRDC, `min_temp` 6 °C), indépendant de « Chaudière RDC » ; automatisation « Chauffage RDC - Veille à l'arrêt » (comme `thermostat_arret.yaml` : consigne au minimum, puis `DISABLE` sur `home/chauffagerdc/command` après extinction confirmée par PrChauffageRDC + 2 min) ; automatisation « ThChRDC - Sommeil selon l'écart à la consigne » (comme ThCh1er, seuils `input_number.thchrdc_seuil_court` / `_moyen`, 1 et 2 °C) ; `sensor.thchrdc_prochain_reveil` (carte ThChRDC de la vue) |
| `packages/poele_rdc.yaml` | État du poêle à granulés RDC (02/12/2026) d'après la puissance de la prise Eve (`sensor.eve_poele_puissance`) : `sensor.poele_rdc_etat` (< 10 W Éteint, 10 à 150 W En marche, > 150 W Allumage, Extinction si `binary_sensor.poele_rdc_ventilation_prolongee` : > 28 W sans interruption depuis 15 min — en marche la puissance oscille et ne reste jamais plus de 9 min > 28 W, l'extinction dure 38 à 61 min > 30 W) et `binary_sensor.poele_rdc_allume` (> 10 W) ; seuils déduits de `Data/history_poele_rdc.csv` (éteint 2,4 à 4,7 W, marche 13,7 à 68 W, allumage 225 à 300 W) |
| `packages/adresses_ip.yaml` | Champs `input_text.ip_*` (adresses IP des équipements, remplies par les automatisations « … - Recevoir IP ») |
| `automations.yaml` | Automatisations (IP des équipements, CYD, cuve…) |
| `scripts.yaml` | Scripts |
| `packages/` | Paquets inclus par `homeassistant: packages: !include_dir_named packages` |
| `packages/noeuds_capteurs.yaml` | Pilotage à distance des nœuds capteurs LoRa (via Relais-Lora) et Wi-Fi (réglages, GET, STATUS, REBOOT, ANNULER, nettoyage du retenu, commande libre, éveil/sommeil) — **généré** |
| `packages/thermostat_sommeil.yaml` | Sommeil de ThCh1er selon l'écart à la consigne du thermostat « Chaudière RDC » (Capteur 4.2 requis) : automatisation « ThCh1er - Sommeil selon l'écart à la consigne » : thermostat à l'arrêt → `SLEEPI` (intervalle standard) ; en chauffe, écart ≤ `input_number.thch1er_seuil_court` (1 °C) → `SLEEPS`, ≤ `input_number.thch1er_seuil_moyen` (2 °C) → `SLEEPM`, au-delà → `SLEEPL` ; envoyé seulement si la durée diffère de `sleepC` (dernière CONFIG) ; remplace une commande de sommeil en attente, ne touche pas aux autres. Durées = réglages `sleepI` / `sleepS` / `sleepM` / `sleepL` de ThCh1er (900 / 120 / 300 / 600 s) |
| `packages/thermostat_arret.yaml` | Veille à l'arrêt du thermostat « Chaudière RDC » (19/11/2026) : automatisation « Thermostat RDC - Veille à l'arrêt » : au passage à l'arrêt, consigne mémorisée abaissée au minimum (`min_temp`) pour qu'un passage en chauffe par le planificateur (mode réglé avant la consigne) ne compare pas avec l'ancienne consigne et n'allume pas pour rien ; puis `DISABLE` au CYD sur `home/chaudiere/command`, seulement après extinction confirmée (`switch.chaudiere` off et DEL éteinte) + 2 min (un CYD désactivé n'émet plus de trame) ; extinction non confirmée en 15 min → notification, rien envoyé |
| `packages/thsdb_sommeil.yaml` | Sommeil de ThSdb (capteur de la DEL de la chaudière) : `input_number.thsdb_delai_sommeil` (délai avant endormissement, **30 min à régler une fois après installation**) et automatisation « ThSdb - Endormissement automatique » : `SET sleepA:1` quand la DEL est éteinte ET le thermostat « Chaudière RDC » à l'arrêt depuis le délai (et pas de CONFIG reçue depuis, pour ne pas rendormir juste après un réveil) ; automatisation « ThSdb - Réveil à l'allumage de la chaudière » : `SET sleepA:0` à chaque demande d'allumage vue sur `home/chaudiere/command` (ON, ON_FORCE, ONR : HA, thermostat, programmation et écran du CYD) si le deep sleep est actif, en annulant un « Endormir » encore en attente (autre commande en attente : notification, rien envoyé) ; boutons Réveiller / Endormir dans la vue Chaudière |
| `packages/cyd.yaml` | Réglages des CYD (`input_number` / `input_select` / `input_text` `cyd_*` : veille, watchdog, série, orientation, alive) ; CYD principal (`cyd_*`, topics `home/configuration/`) et CYD Aux (`cyd_aux_*`, topics `home/configaux/`, nom « Home Assistant Aux ») et CYD Aux2 (`cyd_aux2_*`, topics `home/configaux2/`, nom « Home Assistant Aux2 ») ; pour chacun : `sensor.cyd_etat` (réponse complète au STATUS, attribut `texte`), `binary_sensor.cyd_ecran` (écran allumé / éteint, Home-Assist 3.4), `binary_sensor.cyd_connexion` (dernier ALIVEWDOG plus récent que le délai d'alerte), `binary_sensor.cyd_redemarrage` (REBOOT en cours), `script.cyd_ecran_bascule`, `sensor.cyd_version` (version du firmware, attribut `compilation` ; trame « <nom> VERSION 3.5 31/10/2026 13:48 », Home-Assist 3.5) |
| `vue-cyd.yaml` | Vue « CYD » du tableau Système (connexion, IP, liens Page Web / Journal, redémarrage avec confirmation, bascule de l'écran, réglages, état en tableaux — chaudière et lumière cave : état mesuré par CoulSdb / JnCave), à coller dans l'interface |
| `vue-cyd-aux.yaml` | Vue « CYD Aux » : même contenu que `vue-cyd.yaml` (substitution `cyd_` → `cyd_aux_`), à coller dans l'interface |
| `vue-cyd-aux2.yaml` | Vue « CYD Aux 2 » : idem avec `cyd_aux2_`, à coller dans l'interface |
| `vue-diagnostic.yaml` | Vue « Diagnostic » du tableau Système (export `.storage` + section « Versions des firmwares » en tête : version, date de compilation et dernière réception des CYD, du relais et des nœuds, ⚠️ si plus ancienne que la plus récente du même firmware), à coller dans l'interface — **générée** |
| `vue-relais-lora.yaml` | Vue « Relais LoRa » du tableau Système (nouvelle vue, adresse `/dashboard-systeme/relais-lora`) : connexion (trames du relais, testament « - Reconnect le »), IP, version, liens Page Web / Capteurs LoRa / Journal, boutons État (STATUS) et Redémarrer (confirmation), réponse au STATUS en tableaux (version, IP, uptime, files d'attente des nœuds LoRa) — **générée** |
| `vue-noeuds-capteurs.yaml` | Vue « Nœuds capteurs » du tableau Système, à coller dans l'interface (pas un fichier de HA) — **générée** |
| `tableau-accueil-complet.yaml` | Tableau Accueil **entier** (8 vues, dont Chauffage RDC et Poêle, même contenu que `vue-accueil.yaml` pour la vue Accueil), pour l'**éditeur de configuration brute** (qui remplace tout le tableau) |
| `vue-chaudiere.yaml` | Vue « Chaudière » du tableau Accueil (extraite de `tableau-accueil-complet.yaml`) : + carte ThSdb (éveillé / endormi, réveil estimé « réveil vers … » / endormissement estimé « s'endort vers … » ou raison de rester éveillé, commande en attente, boutons Réveiller / Endormir ThSdb, délai avant endormissement) entre la chaudière et le thermostat, à coller dans l'interface |
| `vue-chauffage-rdc.yaml` | Vue « Chauffage RDC » du tableau Accueil (23/11/2026), même présentation que `vue-chaudiere.yaml` : Chauffage RdC (état mesuré par PrChauffageRDC, cadenas, bouton), carte ThChRDC (éveillé / endormi, réveil estimé, durée de sommeil en cours, commande en attente), thermostat `climate.chauffage_rdc`, programmation (scheduler-card) ; à coller dans une nouvelle vue après « Chaudière » (aussi dans `tableau-accueil-complet.yaml`) |
| `vue-accueil.yaml` | Vue « Accueil » du tableau Accueil (export `.storage` du 30/10/2026 + carte « Lumière cave » : état MESURÉ par ThCave, sensor.jncave_etat Jour = Allumée / Nuit = Éteinte, à côté de Chaudière et Cuve ; section Alertes : Chaudière / Cuve / Lumière cave, NewNas / BigNas, puis pastilles éveillé / endormi des 5 nœuds capteurs (ThNomade exclu) — vert / rouge / gris, même règle que les CYD, et ORANGE (26/12/2026) si le nœud est muet au-delà de son délai d'alerte (`binary_sensor.<id>_en_retard`) — et pastille NoeudChauffageSdb : couleur = présence du C3 (ALIVE), texte = chauffage SdB Marche / Arrêt / ? ; en bas, carte « Poêle RDC » : état (Éteint gris / Allumage rouge / En marche orange / Extinction bleu) et puissance), à coller dans l'interface |
| `vue-poele.yaml` | Vue « Poêle » du tableau Accueil (02/12/2026, adresse `/dashboard-accueil/poele`, après Chauffage RDC) : état du poêle RDC comme en page d'accueil (`sensor.poele_rdc_etat`, couleur selon l'état, puissance) et bouton de la prise Eve `switch.eve_energy_20ebo8301` (vert sous tension / rouge coupée, confirmation à chaque appui, avertissement si le poêle n'est pas éteint : couper la prise arrête aussi le ventilateur) ; à coller dans une nouvelle vue (aussi dans `tableau-accueil-complet.yaml`) |
| `vue-actionneurs.yaml` | Vue « Actionneurs » du tableau Accueil (export `.storage` + carte du nœud chauffage SdB + en tête un bloc **Chaudière** : titre, carte ThSdb reprise de `vue-chaudiere.yaml` (délai compris), boutons de la chaudière, puis titre « Autres actionneurs » ; en bas : Chauffage RdC (cadenas + bouton), puis jour / nuit de la cave et Lumière cave), à coller dans l'interface — **générée** |
| `genere_noeuds.py` | Générateur de `noeuds_capteurs.yaml`, `vue-noeuds-capteurs.yaml`, `vue-actionneurs.yaml`, `vue-diagnostic.yaml` et `vue-relais-lora.yaml` à partir de la liste des nœuds (pas un fichier de HA) |
| `.storage/lovelace_dashboards` | Liste des tableaux de bord |
| `.storage/lovelace.dashboard_systeme` | Tableau « Système » (vues NAS, Diagnostic, CYD, Paramétrage) |
| `.storage/lovelace.dashboard_accueil` | Tableau « Accueil » (vues Accueil, Actionneurs, Chaudière, Graphs, Capteurs, Caméras) |

## Règles (le dépôt GitHub est public)

- Ne jamais copier `secrets.yaml` : les mots de passe y sont rangés et appelés par `!secret <nom>`
  (ex. `gmail_app_password` pour la notification e-mail).
- De `.storage`, ne copier que les fichiers `lovelace*` : les autres contiennent des identifiants.
- Avant un commit, vérifier qu'aucun mot de passe ou jeton n'est en clair.

## Refaire un export

1. Module File editor (ou Samba `\\<IP de HA>\config`) : télécharger `configuration.yaml`, `automations.yaml`,
   `scripts.yaml` et le dossier `packages`.
2. `.storage` est caché : dans File editor, retirer `.storage` de « Ignore Pattern » (onglet Configuration du module),
   enregistrer et redémarrer le module ; sinon, copier le tableau depuis ⋮ → Modifier → ⋮ → Éditeur de configuration brute.

## Appliquer une modification dans HA

- YAML : remplacer le fichier, puis Outils de développement → YAML → « Vérifier la configuration » avant de recharger ou redémarrer.
- Tableaux de bord : passer par l'interface (éditeur de carte ou éditeur de configuration brute), jamais en écrasant
  un fichier `.storage` pendant que HA tourne.

## Installer le pilotage des nœuds capteurs (paquet noeuds_capteurs)

Un **nœud** = une carte (un suffixe : Remise, Cave, ChRDC…) portant plusieurs capteurs unitaires (Th<Suffixe>,
Bat<Suffixe>, Flotteur<Suffixe>…). Identifiant du nœud dans HA : `th<suffixe>` (ex. `thchrdc`).
File d'attente des commandes : LoRa = Relais-Lora (publie `home/<conf>/attente`, traite `ANNULER`) ;
Wi-Fi = commande publiée en **retenu**, effacée par l'automatisation « Nœuds Wi-Fi - Effacer la commande retenue »
dès l'accusé du nœud ou sa connexion (« online »).

**Ajouter un nœud** : compléter la liste `NOEUDS` de `genere_noeuds.py` (mode, capteurs unitaires, entités de mesure),
lancer `python -I HA/genere_noeuds.py`, puis réinstaller les deux fichiers (étapes 1, 3 et 4). Un nœud LoRa doit
aussi figurer dans `FILE_CMD_CAPTEURS` (Relais-Lora/src/global.h).
Le générateur a besoin de **PyYAML** (pour `vue-actionneurs.yaml`) : `py -m pip install pyyaml` une fois ; sinon il
s'arrête après avoir écrit les deux premiers fichiers (`ModuleNotFoundError: No module named 'yaml'`).
Sans PyYAML (pip bloqué par l'erreur de certificat SSL), le Python de PlatformIO l'a déjà :
`C:\Users\Al\.platformio\penv\Scripts\python.exe HA/genere_noeuds.py`.

**Détecteur jour / nuit** (classe `CJourNuit` du Capteur, trames `Jn<Suffixe> Jour …` et `Jn<Suffixe> Eclairement …`) :
dans `NOEUDS`, ajouter `jn=True`, l'unité `"Jn"` et les deux mesures `sensor.jn<suffixe>_etat` / `sensor.jn<suffixe>_eclairement`
(à créer dans `configuration.yaml`, sur le modèle de `JnCave Etat` / `JnCave Eclairement`). Effet : attributs `jn_*` de
`sensor.<id>_config` affichés **en lecture seule** dans la carte « Jour / nuit » du nœud (avec un rappel de la syntaxe),
modifiables par la commande libre (`SET jn_sbas 15 jn_shaut 25` …, détail dans l'aide de la vue). Seul ThCave l'a
aujourd'hui ; l'indicateur « Cave · Jour / Nuit » de la vue Actionneurs (`CARTE_JOUR_NUIT_CAVE`) lui est propre.

**Flotteur avec réveil et confirmation** (Capteur 3.1, classe `CTor`, préfixe `mfv_`) : dans `NOEUDS`, ajouter `fl=True`.
Effet : attributs `mfv_rev`, `mfv_revmin`, `mfv_ack`, `mfv_ackn` de `sensor.<id>_config` affichés **en lecture seule** dans
la carte « Flotteur » du nœud, modifiables par la commande libre (`SET mfv_revmin 300 mfv_ack 1` …). Seul ThRemise l'a.
La confirmation (« FlotteurRemise ACK ») est envoyée par le contrôleur principal (Home-Assist 3.3), plus par HA.

**Nœud de présence sur le réseau électrique** (Capteur 3.5, `CPresenceReseauElectrique`, ex. `PrGuirlande`) : C3 derrière la prise RF d'un appareil du CYD principal (alimenté = appareil allumé). Dans `NOEUDS` : `unites=[]`, `ip_auto=True` (génère `sensor.<id>_ip` d'après ses trames), `sans_retenu=True`. Le CYD principal (Home-Assist 3.6) vérifie chaque commande et publie sur `home/<appareil>/state` : `<nom> ECHEC ON|OFF <essais>` → `sensor.<appareil>_echec` et notification persistante (automatisation « Appareils RF - Échec de commande ») ; `<nom> NONVERIFIE|VERIFIE` → `binary_sensor.<appareil>_non_verifiee`. ; `<nom> VERIFICATION EN_COURS|FIN` → `binary_sensor.<appareil>_verification_en_cours` (retombe seul après 2 min) : dans la vue Actionneurs, le bouton de l'appareil est remplacé par un sablier inactif pendant la vérification (cartes conditionnelles posées par le générateur). Appareils concernés : liste `APPAREILS_VERIFIES` du générateur.

**Actionneur** (`type="actionneur"`, ex. nœud chauffage SdB) : pas de réglages de sommeil, hors de la vue « Nœuds
capteurs » ; sa carte est insérée dans `vue-actionneurs.yaml` (vue Actionneurs du tableau Accueil, reprise de
`.storage/lovelace.dashboard_accueil` : réexporter ce fichier avant de régénérer si la vue a été modifiée dans HA),
à coller : Accueil → ✏️ → vue Actionneurs → ⋮ → « Modifier en YAML »). Ses commandes ne sont pas retenues (toujours éveillé quand il est sous tension).

1. Dans `/config/packages/` : **supprimer `capteurs_lora.yaml`** (ancienne version, entités en double sinon) et copier
   `packages/noeuds_capteurs.yaml`.
2. `/config/automations.yaml` : l'automatisation « Cuve - SLEEP et ACK flotteur » a été **supprimée** le 30/10/2026
   (remplacée par le réveil par le flotteur et la confirmation par le contrôleur principal, Capteur 3.1 / Home-Assist 3.3).
3. Outils de développement → YAML → « Vérifier la configuration », puis redémarrer HA.
4. Tableau Système → ✏️ → vue « Capteurs LoRa » (ou « + » nouvelle vue) → ⋮ → « Modifier en YAML » → remplacer par
   `vue-noeuds-capteurs.yaml` → Enregistrer (nouvelle adresse : `/dashboard-systeme/noeuds-capteurs`).
5. Vérifier : `sensor.thremise_commande_en_attente` = « aucune » (message retenu du relais) ; bouton « Relire » →
   la commande apparaît en attente puis, au réveil suivant, « Config reçue » se met à jour et les réglages se remplissent.
   Nœud Wi-Fi : « Relire » → commande en attente = GET, puis « aucune » dès l'accusé, et « Config reçue » se met à jour.
