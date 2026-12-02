# -*- coding: utf-8 -*-
# Génère HA/packages/noeuds_capteurs.yaml et HA/vue-noeuds-capteurs.yaml à partir de la liste des nœuds.
# Lancer depuis n'importe où : python -I HA/genere_noeuds.py (écrit dans le dossier du script)
import os

HA = os.path.dirname(os.path.abspath(__file__))  # dossier HA du projet

# id = th<suffixe> (topics home/conf<id>/...) ; nom = nom de l'équipement ; mode = lora / wifi
# unites = préfixes des capteurs unitaires du nœud (trames « <Prefixe><Suffixe> ... » sur home/thermometre/state)
# trames (facultatif) = [(topic, NOM)] explicites, à la place de unites (nœud qui ne suit pas la règle du suffixe)
# mesures = (entité, nom affiché) du bloc Mesures (entités existantes de configuration.yaml ou des paquets)
# ip (facultatif) = entité qui contient l'IP du nœud Wi-Fi (lien vers sa page Web)
# ip_auto (facultatif) = génère sensor.<id>_ip (dernier mot des trames de home/conf<id>/state) : ip="sensor.<id>_ip"
# jn (facultatif) = nœud équipé du détecteur jour / nuit (CJourNuit) : attributs jn_* de sa config, affichés en lecture
#   seule (modifiables par la commande libre : SET jn_sbas ...)
# fl (facultatif) = nœud équipé du flotteur avec réveil et confirmation (Capteur 3.1) : attributs mfv_* de sa config,
#   affichés en lecture seule (modifiables par la commande libre : SET mfv_revmin ...)
# vue (facultatif, True par défaut) = False : nœud absent de la vue Nœuds capteurs (entités et scripts gardés)
# prise (facultatif) = nœud alimenté par une prise RF du CYD principal (PrGuirlande, NoeudChauffageSdb) : mode
#   maintenance porté par le CYD (Home-Assist 4.4 : ordre retenu, prise fermée, état publié par le CYD)
# sans_retenu (facultatif) = nœud Wi-Fi toujours éveillé qui ne publie pas « online » (pas de DHT20) : commandes non
#   retenues, sinon un REBOOT dont l'accusé se perd serait rejoué en boucle (commande perdue s'il est hors tension)
NOEUDS = [
    dict(id="thremise", nom="ThRemise", suffixe="Remise", mode="lora", unites=["Th", "Bat", "Flotteur"], fl=True,
         mesures=[("sensor.thremise_temperature", "Température"), ("sensor.thremise_humidite", "Humidité"),
                  ("sensor.batremise_tension", "Batterie"), ("sensor.batremise_etat", "État batterie"),
                  ("sensor.flotteur_remise", "Flotteur")]),
    # ThNomade : réactivé le 29/11/2026 pour la température / humidité EXTÉRIEURES (LoRa, DHT20, piles, sans flotteur) ;
    # entités de mesure dans mqtt/capteurs/thnomade.yaml ; de nouveau dans la vue Nœuds capteurs
    dict(id="thnomade", nom="ThNomade", suffixe="Nomade", mode="lora", unites=["Th", "Bat"],
         mesures=[("sensor.thnomade_temperature", "Température"), ("sensor.thnomade_humidite", "Humidité"),
                  ("sensor.batnomade_tension", "Batterie"), ("sensor.batnomade_etat", "État batterie")]),
    dict(id="thcave", nom="ThCave", suffixe="Cave", mode="lora", unites=["Th", "Bat", "Jn"], jn=True,
         mesures=[("sensor.thcave_temperature", "Température"), ("sensor.thcave_humidite", "Humidité"),
                  ("sensor.batcave_tension", "Batterie"), ("sensor.batcave_etat", "État batterie"),
                  ("sensor.jncave_etat", "Jour / nuit"), ("sensor.jncave_eclairement", "Éclairement")]),
    dict(id="thchrdc", nom="ThChRDC", suffixe="ChRDC", mode="wifi", unites=["Th", "Bat"], ip="input_text.ip_thchrdc",
         mesures=[("sensor.thchrdc_temperature", "Température"), ("sensor.thchrdc_humidite", "Humidité"),
                  ("sensor.batchrdc_tension", "Batterie"), ("sensor.batchrdc_etat", "État batterie")]),
    dict(id="thch1er", nom="ThCh1er", suffixe="Ch1er", mode="wifi", unites=["Th", "Bat"], ip="input_text.ip_thch1er",
         mesures=[("sensor.thch1er_temperature", "Température"), ("sensor.thch1er_humidite", "Humidité"),
                  ("sensor.batch1er_tension", "Batterie"), ("sensor.batch1er_etat", "État batterie")]),
    # Capteur chaudière Sdb : S3 laissé en Wi-Fi (nœud critique ; basculer Wi-Fi / LoRa à terme)
    dict(id="thsdb", nom="ThSdb", suffixe="Sdb", mode="wifi", unites=["Th", "Bat", "Coul"], ip="input_text.ip_thsdb",
         mesures=[("sensor.thsdb_temperature", "Température"), ("sensor.thsdb_humidite", "Humidité"),
                  ("sensor.coulsdb_del", "Voyant chaudière"), ("sensor.coulsdb_rouge", "Rouge"),
                  ("sensor.coulsdb_vert", "Vert"), ("sensor.coulsdb_bleu", "Bleu"),
                  ("sensor.coulsdb_intensite", "Intensité"),
                  ("sensor.batsdb_tension", "Batterie"), ("sensor.batsdb_etat", "État batterie")]),
    # Présence sur le réseau électrique (Capteur 3.5, CPresenceReseauElectrique) : C3 derrière la prise RF de la
    # guirlande, alimenté = guirlande allumée ; trames PRESENT / ALIVE / VERSION sur home/confprguirlande/state (pas de
    # capteur unitaire, pas de « online ») ; le CYD principal en déduit l'état réel (Home-Assist 3.6). Hors tension quand
    # la guirlande est éteinte : commandes non retenues (comme le nœud chauffage).
    dict(id="prguirlande", nom="PrGuirlande", suffixe="Guirlande", mode="wifi", unites=[], ip="sensor.prguirlande_ip",
         ip_auto=True, sans_retenu=True, prise=True,
         mesures=[("switch.guirlande", "Guirlande (état mesuré)"),
                  ("binary_sensor.guirlande_non_verifiee", "Non vérifiée (nœud en deep sleep)"),
                  ("sensor.guirlande_echec", "Dernier échec de commande")]),
    # Chauffage SdB : ACTIONNEUR, pas un capteur (C3 alimenté par le relais 433 MHz quand le chauffage marche ; envoie l'IR
    # au démarrage et sur ordre Wi-Fi, micro pour ses besoins locaux) : hors règle du suffixe (nœud « Noeud », trames
    # « NoeudChauffageSb » sur home/noeud/state). Pas de réglages de sommeil ; carte à part pour la vue Accueil → Actionneurs
    # (présence, RSSI et bouton du chauffage y sont déjà : voir packages/chauffage.yaml).
    dict(id="noeud", nom="Noeud", titre="Nœud chauffage SdB", type="actionneur", suffixe="", mode="wifi", unites=[],
         trames=[("home/noeud/state", "NOEUDCHAUFFAGESB")], ip="sensor.c3_chauffage_sdb_ip", sans_retenu=True, prise=True,
         mesures=[]),
]
CAPTEURS = [n for n in NOEUDS if n.get("type") != "actionneur"]
ACTIONNEURS = [n for n in NOEUDS if n.get("type") == "actionneur"]
LORA = [n["id"] for n in NOEUDS if n["mode"] == "lora"]
WIFI = [n["id"] for n in NOEUDS if n["mode"] == "wifi"]
SANS_RETENU = [n["id"] for n in NOEUDS if n.get("sans_retenu")]
# Mode maintenance : nœuds Wi-Fi à sommeil (Capteur 4.9, étape 1), nœuds LoRa de la vue (Capteur 5.0, étape 2) et nœuds
# alimentés par une prise du CYD principal (« prise » : Home-Assist 4.4 + Capteur 5.1, étape 3 ; même ordre retenu que
# les nœuds Wi-Fi, lu et exécuté par le CYD, qui publie l'état).
# Wi-Fi : HA publie, retenu, « ON AAAA-MM-JJ HH:MM » (heure de fin) / « OFF » sur home/conf<id>/maintenance.
# LoRa : commande « MAINTENANCE <min> » / « MAINTENANCE OFF » par la file du relais (script noeud_commande).
# Le nœud publie son état sur home/conf<id>/maintenance/etat (ACTIVE / INACTIVE / REFUSEE ; LoRa : relayé, non retenu ;
# « INACTIVE abandon : <raison> » si la reprise après un redémarrage échoue).
MAINTENANCE = [n for n in NOEUDS if (n in CAPTEURS and n["mode"] == "wifi" and not n.get("sans_retenu"))
               or (n["mode"] == "lora" and n.get("vue", True)) or n.get("prise")]
MAINTENANCE_WIFI = [n for n in MAINTENANCE if n["mode"] == "wifi"]
MAINTENANCE_RAPPEL_H = 2   # Maintenance oubliée : rappel au bout de 2 h, puis toutes les 2 h (22/11)


def trames(n):
    return n.get("trames") or [("home/thermometre/state", (u + n["suffixe"]).upper()) for u in n["unites"]]
# Réglages du détecteur jour / nuit (attributs de sensor.<id>_config, lecture seule) : (clé, libellé, unité)
PARAMS_JN = [("jn_sbas", "Seuil bas jour → nuit", "%"), ("jn_shaut", "Seuil haut nuit → jour", "%"),
             ("jn_ecl", "Remonter l'éclairement (1 oui, 0 non)", ""), ("jn_inter", "Intervalle de mesure", "s")]
# (jn_force : réglable comme le forçage des autres capteurs, voir CLES_ALERTE)
# Réglages du flotteur (Capteur 3.1, attributs de sensor.<id>_config, lecture seule) : (clé, libellé, unité)
PARAMS_FL = [("mfv_rev", "Réveil par le flotteur (1 oui, 0 non)", ""), ("mfv_revmin", "Anti-rafale", "s"),
             ("mfv_ack", "Confirmation par le contrôleur (1 oui, 0 non)", ""), ("mfv_ackn", "Essais de confirmation", "")]
# Délai d'alerte : préfixe NVS, côté Capteur, de chaque capteur unitaire. Clé dans la trame CONFIG et pour SET
# (Capteur 4.4) : <préfixe>_alerte, délai d'alerte saisi en MINUTES (0 = au plus tôt, 0 à 10080), relevé par le nœud
# au minimum (réveils pour couvrir le forçage + 60 s) s'il est plus court. (Capteur 3.9 à 4.3 : <préfixe>_retard,
# retard toléré en s ajouté au minimum ; champs retirés le 21/11/2026, tous les nœuds en 4.4.)
PREFIXES_RETARD = {"Th": "thhum", "Bat": "bat", "Flotteur": "mfv", "Jn": "jn", "Coul": "rgb"}
ALERTE_MAX_MIN = 10080
SUFFIXES_ALERTE = ("_force", "_alerte")
# Forçage de la remontée de mesure de chaque capteur (Capteur 3.9 : SET <préfixe>_force, 60 à 86400 s ;
# jn_force existait déjà)
FORCE_MIN_S = 60
FORCE_MAX_S = 86400
# Clés réglables de chaque capteur dans la config (forçage, délai d'alerte, ancien retard toléré)
CLES_ALERTE = sorted(set(p + suf for p in PREFIXES_RETARD.values() for suf in SUFFIXES_ALERTE))
LIBELLES_UNITES = {"Th": "thermomètre", "Bat": "batterie", "Flotteur": "flotteur", "Jn": "jour / nuit", "Coul": "voyant chaudière"}


# Capteurs unitaires d'un nœud : (unité, nom de l'équipement, préfixe de ses clés : <p>_force, <p>_alerte…)
def capteurs_unitaires(n):
    return [(u, u + n["suffixe"], PREFIXES_RETARD[u]) for u in n["unites"] if u in PREFIXES_RETARD]


# Capteurs surveillés hors des nœuds (binary_sensor <nom>_en_retard + mail) : thermomètre local du CYD principal
# (Home-Assist 3.9 : RETARD après 3 lectures ratées d'affilée, OK au retour)
CAPTEURS_ALERTE_HORS_NOEUDS = ["ThCYD"]


# Mise à jour du firmware à distance (MyOta, Relais-Lora 2.9) : appareils qui publient leurs étapes, retenues, sur
# home/ota/<topic> : « DEBUT|ECHEC|TRANSFERT|OK|RETOUR <version> <date> <heure> [détail] ». (topic, libellé)
# Nœuds (Capteur 4.5) : topic = nom du nœud ; les nœuds LoRa publient par le relais (non retenu, « 0.0.0.0 » en fin),
# les nœuds Wi-Fi ajoutent leur IP en fin de message : retirée de l'attribut message.
APPAREILS_OTA = [("RelaisLora", "Relais LoRa"), ("configuration", "CYD principal"), ("configaux", "CYD Aux"),
                 ("configaux2", "CYD Aux2"), ("ThChRDC", "ThChRDC"), ("ThCh1er", "ThCh1er"), ("ThSdb", "ThSdb"),
                 ("ThRemise", "ThRemise"), ("ThCave", "ThCave"),
                 ("Noeud", "NoeudChauffageSdb"), ("PrGuirlande", "PrGuirlande")]   # topic = nomEquipement du nœud (« Noeud »)


# Noms de tous les capteurs publiés sur home/alerte/<nom> par le CYD principal
def noms_alerte():
    return [nom_c for n in NOEUDS for _, nom_c, _ in capteurs_unitaires(n)] + CAPTEURS_ALERTE_HORS_NOEUDS


# Clés de config réglables des capteurs d'un nœud : <préfixe>_force, <préfixe>_alerte
def cles_alerte(n):
    return [PREFIXES_RETARD[u] + suf for u in n["unites"] if u in PREFIXES_RETARD for suf in SUFFIXES_ALERTE]


PARAMS = [("sleepi", "Intervalle deep sleep", 86400, "mdi:timer-outline"),
          ("sleeps", "Sommeil court (SLEEPS)", 86400, "mdi:timer-outline"),
          ("sleepm", "Sommeil moyen (SLEEPM)", 86400, "mdi:timer-outline"),
          ("sleepl", "Sommeil long (SLEEPL)", 86400, "mdi:timer-outline"),
          ("wakei", "Éveil maximum", 3600, "mdi:timer-sand")]


def liste_yaml(l):
    return "[" + ", ".join("'%s'" % x for x in l) + "]"


# ============================================================ PAQUET
# Version du firmware : « <nom> VERSION 3.4 31/10/2026 13:13 [IP] » sur le topic de configuration (Capteur 3.4,
# Relais-Lora 2.3, Home-Assist 3.5 : voir packages/cyd.yaml). État = numéro de version ; attributs : compilation
# (date et heure), recu (dernière réception). Gardé au redémarrage de HA (template à déclencheur).
def capteur_version(nom, i, topic, quand):
    return f"""  # ---------- {nom} : version du firmware ({quand}) ----------
  - trigger:
      - trigger: mqtt
        topic: "{topic}"
    conditions:
      - condition: template
        value_template: "{{{{ ' VERSION ' in trigger.payload }}}}"
    sensor:
      - name: "{nom} Version"
        unique_id: {i}_version
        icon: mdi:chip
        state: "{{{{ trigger.payload.split(' VERSION ')[1].split(' ')[0] }}}}"
        attributes:
          compilation: >-
            {{%- set w = trigger.payload.split(' VERSION ')[1].split(' ') -%}}
            {{{{ (w[1] ~ ' ' ~ w[2]) if w | count > 2 else '' }}}}
          recu: "{{{{ now().isoformat() }}}}"
"""


# Relais LoRa : signe de vie = « <nom> ALIVE <date> <heure> » toutes les 60 s (watchdog ALIVE, Relais-Lora 2.3) et toute
# autre trame du relais (sur son topic, annonce DEVICE RELAIS LORA, trames LoRa relayées : elles finissent par « 0.0.0.0 »).
# Connecté = dernier signal de moins de RELAIS_DELAI_ALERTE_S (3 périodes ALIVE) et pas de testament plus récent
# (« <nom> - Reconnect le ... », publié par le broker quand la connexion est perdue). Recalculé chaque minute (now()).
# sensor.relaislora_etat : réponse au STATUS (attribut « texte »).
RELAIS_DELAI_ALERTE_S = 180
ENTITES_RELAIS = """  # ---------- Relais LoRa : connexion (dernier signal récent, pas de testament plus récent) ----------
  - binary_sensor:
      - name: "RelaisLora Connexion"
        unique_id: relaislora_connexion
        device_class: connectivity
        state: >-
          {%- if has_value('sensor.relaislora_dernier_signal') -%}
            {%- set d = as_datetime(states('sensor.relaislora_dernier_signal')) -%}
            {%- set t = as_datetime(states('sensor.relaislora_testament')) if has_value('sensor.relaislora_testament') else none -%}
            {{ (now() - d).total_seconds() < """ + str(RELAIS_DELAI_ALERTE_S) + """ and (t is none or t < d) }}
          {%- else -%}
            false
          {%- endif -%}

  # ---------- Relais LoRa : testament (connexion MQTT perdue) ----------
  - trigger:
      - trigger: mqtt
        topic: "home/confrelaislora/state"
    conditions:
      - condition: template
        value_template: "{{ ' - Reconnect le ' in trigger.payload }}"
    sensor:
      - name: "RelaisLora Testament"
        unique_id: relaislora_testament
        device_class: timestamp
        icon: mdi:lan-disconnect
        state: "{{ now().isoformat() }}"

  # ---------- Relais LoRa : dernier signal (ALIVE, toute autre trame du relais, trame LoRa relayée) ----------
  - trigger:
      - trigger: mqtt
        topic: "home/confrelaislora/state"
      - trigger: mqtt
        topic: "home/configuration/command"
        value_template: "{{ 'oui' if value.upper().startswith('DEVICE RELAIS LORA') else 'non' }}"
        payload: "oui"
      - trigger: mqtt
        topic: "home/thermometre/state"
        value_template: "{{ 'oui' if value.endswith(' 0.0.0.0') else 'non' }}"
        payload: "oui"
    conditions:
      - condition: template
        value_template: "{{ ' - Reconnect le ' not in trigger.payload }}"
    sensor:
      - name: "RelaisLora Dernier signal"
        unique_id: relaislora_dernier_signal
        device_class: timestamp
        icon: mdi:access-point
        state: "{{ now().isoformat() }}"

  # ---------- Relais LoRa : réponse au STATUS (« === ÉTAT <nom> === », version, IP, uptime, files d'attente) ----------
  - trigger:
      - trigger: mqtt
        topic: "home/confrelaislora/state"
    conditions:
      - condition: template
        value_template: "{{ trigger.payload.startswith('=== ') }}"
    sensor:
      - name: "RelaisLora État"
        unique_id: relaislora_etat
        device_class: timestamp
        icon: mdi:router-wireless
        state: "{{ now().isoformat() }}"
        attributes:
          texte: "{{ trigger.payload }}"
"""


# Appareils 433 MHz du CYD principal vérifiés par un nœud de présence (Home-Assist 3.6) : (id HA, nom de l'appareil
# dans les trames du CYD, sous-topic). Le CYD publie sur home/<sous-topic>/state :
#   « <nom> ECHEC ON|OFF <essais> » (état voulu non atteint après N envois du code) ;
#   « <nom> NONVERIFIE » / « <nom> VERIFIE » (nœud en deep sleep : état non vérifié / de nouveau vérifié).
APPAREILS_VERIFIES = [("guirlande", "Guirlande", "guirlande")]


def entites_appareil_verifie(i, nom, sous_topic):
    return f"""  # ---------- {nom} : vérification par le nœud de présence (échec, non vérifié) ----------
  - trigger:
      - trigger: mqtt
        topic: "home/{sous_topic}/state"
    conditions:
      - condition: template
        value_template: "{{{{ trigger.payload.split(' ')[1:2] == ['ECHEC'] }}}}"
    sensor:
      - name: "{nom} Échec"
        unique_id: {i}_echec
        icon: mdi:alert
        state: >-
          {{%- set m = trigger.payload.split(' ') -%}}
          {{{{ m[2] ~ ' non atteint après ' ~ m[3] ~ ' essais' if m | count > 3 else trigger.payload }}}}
        attributes:
          recu: "{{{{ now().isoformat() }}}}"
  - trigger:
      - trigger: mqtt
        topic: "home/{sous_topic}/state"
    conditions:
      - condition: template
        value_template: "{{{{ trigger.payload.split(' ')[1:2] in [['NONVERIFIE'], ['VERIFIE']] }}}}"
    binary_sensor:
      - name: "{nom} Non vérifiée"
        unique_id: {i}_non_verifiee
        icon: mdi:help-circle
        state: "{{{{ trigger.payload.split(' ')[1] == 'NONVERIFIE' }}}}"
  # « <nom> VERIFICATION EN_COURS|FIN » (Home-Assist 3.6) : bouton de la vue Actionneurs remplacé par un sablier ;
  # retombe seul au bout de 2 min si la fin se perd (CYD redémarré...)
  - trigger:
      - trigger: mqtt
        topic: "home/{sous_topic}/state"
    conditions:
      - condition: template
        value_template: "{{{{ trigger.payload.split(' ')[1:2] == ['VERIFICATION'] }}}}"
    binary_sensor:
      - name: "{nom} Vérification en cours"
        unique_id: {i}_verification_en_cours
        icon: mdi:timer-sand
        auto_off: 120
        state: "{{{{ trigger.payload.split(' ')[2:3] == ['EN_COURS'] }}}}"
"""


def sablier_appareils_verifies(cartes):
    """Vue Actionneurs : bouton (custom:button-card sur switch.<app>) d'un appareil vérifié remplacé par deux cartes
    conditionnelles : le bouton hors vérification, un sablier inactif pendant (binary_sensor.<app>_verification_en_cours).
    Idempotent : une paire déjà présente (vue réexportée après installation) est d'abord ramenée au bouton seul."""
    for i, _nom, _st in APPAREILS_VERIFIES:
        capteur = f"binary_sensor.{i}_verification_en_cours"

        def condition_sur(c):
            return c.get("type") == "conditional" and any(k.get("entity") == capteur for k in c.get("conditions", []))

        def traite(liste):
            k = 0
            while k < len(liste):
                c = liste[k]
                if isinstance(c, dict) and condition_sur(c):
                    if any(cd.get("state_not") == "on" for cd in c["conditions"]):
                        liste[k] = c["card"]          # bouton d'origine
                    else:
                        del liste[k]                  # ancien sablier
                        continue
                    c = liste[k]
                if isinstance(c, dict) and c.get("type") == "custom:button-card" and c.get("entity") == f"switch.{i}":
                    sablier = {
                        "type": "custom:button-card", "entity": capteur, "name": c.get("name", _nom),
                        "icon": "mdi:timer-sand", "spin": True, "show_state": False,
                        "tap_action": {"action": "none"}, "hold_action": {"action": "none"},
                        "double_tap_action": {"action": "none"},
                        "styles": {"card": [{"height": "60px"}, {"background": "rgba(255,152,0,0.25)"}],
                                   "icon": [{"color": "orange"}]},
                    }
                    liste[k:k + 1] = [
                        {"type": "conditional", "conditions": [{"condition": "state", "entity": capteur, "state_not": "on"}], "card": c},
                        {"type": "conditional", "conditions": [{"condition": "state", "entity": capteur, "state": "on"}], "card": sablier},
                    ]
                    k += 2
                    continue
                if isinstance(c, dict):
                    for cle in ("cards",):
                        if isinstance(c.get(cle), list):
                            traite(c[cle])
                k += 1
        traite(cartes)


# Mode maintenance : {capteur unitaire (minuscules) : id du nœud} pour les nœuds de MAINTENANCE (texte Jinja)
def noeud_de_capteur():
    return "{" + ", ".join(f"'{nom_c.lower()}': '{n['id']}'" for n in MAINTENANCE
                           for _, nom_c, _ in capteurs_unitaires(n)) + "}"


# Mode maintenance : {id du nœud : [binary_sensor de ses capteurs en retard]} (texte Jinja)
def retards_de_noeud():
    return "{" + ", ".join(f"'{n['id']}': " + liste_yaml([f"binary_sensor.{nom_c.lower()}_en_retard"
                                                          for _, nom_c, _ in capteurs_unitaires(n)])
                           for n in MAINTENANCE) + "}"


# Mode maintenance (Capteur 4.9) : ordre au nœud (interrupteur, échéance) et suivi de son état (notifications, mail)
def automatisations_maintenance():
    booleens = "".join(f"          - input_boolean.{n['id']}_maintenance\n" for n in MAINTENANCE)
    etats = "".join(f"          - sensor.{n['id']}_maintenance\n" for n in MAINTENANCE)
    topics_etat = "".join(f"      - trigger: mqtt\n        topic: \"home/conf{n['id']}/maintenance/etat\"\n"
                          for n in MAINTENANCE)
    ids = liste_yaml([n["id"] for n in MAINTENANCE])
    lora = liste_yaml(LORA)
    prises = liste_yaml([n["id"] for n in MAINTENANCE if n.get("prise")])
    return f"""
  # ------------------------------------------------------------
  # Mode maintenance : ordre au nœud (22/11 : plus de fin automatique, la maintenance dure jusqu'à ce que l'utilisateur
  # éteigne l'interrupteur ; Capteur 5.4, Home-Assist 4.7).
  # Wi-Fi : « ON » / « OFF » RETENU sur home/conf<id>/maintenance (lu au réveil ; nœuds à prise : lu aussi par le CYD).
  # LoRa : « MAINTENANCE ON » par la file du relais (refusé si une commande y attend déjà) ; extinction : « MAINTENANCE
  # OFF » s'il est en maintenance (🔧), ANNULER si l'ordre attend encore dans la file (⏳).
  # Fin REFUSÉE tant que le nœud est invisible (interrupteur rallumé, notification) : à son retour il doit se savoir
  # encore en maintenance (nœud à prise : sinon il enverrait l'IR et allumerait le radiateur). Visible = nœud à prise :
  # présent d'après le CYD (lien /update dans l'état) ; autres : éveillé (dernière trame ni DEEPSLEEP ON ni offline).
  # ------------------------------------------------------------
  - id: noeuds_maintenance_ordre
    alias: Nœuds - Mode maintenance (ordre au nœud)
    mode: queued
    triggers:
      - trigger: state
        entity_id:
{booleens}        from: "off"
        to: "on"
        id: debut
      - trigger: state
        entity_id:
{booleens}        from: "on"
        to: "off"
        id: fin
    actions:
      - variables:
          capteur: "{{{{ trigger.entity_id.split('.')[1] | replace('_maintenance', '') }}}}"
          # Nœuds LoRa et nœuds à prise : mêmes listes que dans genere_noeuds.py
          lora: "{lora}"
          prises: "{prises}"
          attente: "{{{{ states('sensor.' ~ capteur ~ '_commande_en_attente') }}}}"
          etat: "{{{{ states('sensor.' ~ capteur ~ '_maintenance') }}}}"
          visible: >-
            {{{{ ('/update' in (state_attr('sensor.' ~ capteur ~ '_maintenance', 'message') or '')) if capteur in prises
               else is_state('binary_sensor.' ~ capteur ~ '_eveille', 'on') }}}}
      - choose:
          - conditions:
              - condition: trigger
                id: debut
            sequence:
              # Interrupteur rallumé après un refus de fin : déjà en maintenance, rien à renvoyer
              - condition: template
                value_template: "{{{{ etat != 'ACTIVE' }}}}"
              - if:
                  - condition: template
                    value_template: "{{{{ capteur in lora }}}}"
                then:
                  - if:
                      - condition: template
                        value_template: "{{{{ attente not in ['aucune', 'unknown', 'unavailable', ''] }}}}"
                    then:
                      - action: persistent_notification.create
                        data:
                          title: "❌ Maintenance de {{{{ capteur }}}} non envoyée"
                          message: >-
                            « {{{{ attente }}}} » attend déjà dans la file du relais. Annulez-la, ou attendez le
                            prochain réveil du nœud, puis rallumez l'interrupteur Maintenance.
                          notification_id: "maintenance_{{{{ capteur }}}}"
                      - action: input_boolean.turn_off
                        target:
                          entity_id: "input_boolean.{{{{ capteur }}}}_maintenance"
                    else:
                      - action: script.noeud_commande
                        data:
                          capteur: "{{{{ capteur }}}}"
                          commande: "MAINTENANCE ON"
                else:
                  - action: mqtt.publish
                    data:
                      topic: "home/conf{{{{ capteur }}}}/maintenance"
                      payload: "ON"
                      retain: true
          - conditions:
              - condition: trigger
                id: fin
            sequence:
              # Fin demandée, nœud invisible : refusée (sauf extinction après INACTIVE / REFUSEE / abandon)
              - if:
                  - condition: template
                    value_template: "{{{{ etat == 'ACTIVE' and not visible }}}}"
                then:
                  - action: persistent_notification.create
                    data:
                      title: "❌ {{{{ capteur }}}} : fin de maintenance refusée"
                      message: >-
                        Le nœud est invisible (redémarrage, panne, hors réseau…) : il doit se savoir encore en
                        maintenance quand il reviendra. Réessayez quand il sera de nouveau présent.
                      notification_id: "maintenance_{{{{ capteur }}}}"
                  - action: input_boolean.turn_on
                    target:
                      entity_id: "input_boolean.{{{{ capteur }}}}_maintenance"
                  - stop: "Fin refusée : nœud invisible"
              - choose:
                  - conditions:
                      - condition: template
                        value_template: "{{{{ capteur not in lora }}}}"
                    sequence:
                      - action: mqtt.publish
                        data:
                          topic: "home/conf{{{{ capteur }}}}/maintenance"
                          payload: "OFF"
                          retain: true
                  - conditions:
                      - condition: template
                        value_template: "{{{{ etat == 'ACTIVE' }}}}"
                    sequence:
                      - action: script.noeud_commande
                        data:
                          capteur: "{{{{ capteur }}}}"
                          commande: "MAINTENANCE OFF"
                  - conditions:
                      - condition: template
                        value_template: "{{{{ attente | upper | regex_search('^MAINTENANCE') }}}}"
                    sequence:
                      - action: script.noeud_commande
                        data:
                          capteur: "{{{{ capteur }}}}"
                          commande: "ANNULER"

  # ------------------------------------------------------------
  # Mode maintenance oubliée (22/11) : plus de fin automatique ; notification et mail au bout de
  # {MAINTENANCE_RAPPEL_H} h de maintenance, puis toutes les {MAINTENANCE_RAPPEL_H} h (durée comptée depuis l'allumage de
  # l'interrupteur ; depuis le démarrage de HA s'il a redémarré entre-temps)
  # ------------------------------------------------------------
  - id: noeuds_maintenance_rappel
    alias: Nœuds - Mode maintenance oubliée (rappel)
    mode: queued
    triggers:
      - trigger: time_pattern
        minutes: "/5"
    actions:
      - repeat:
          for_each: {ids}
          sequence:
            - variables:
                interrupteur: "input_boolean.{{{{ repeat.item }}}}_maintenance"
                duree_s: >-
                  {{{{ (as_timestamp(now()) - as_timestamp(states[interrupteur].last_changed)) | int(0)
                     if is_state(interrupteur, 'on') else 0 }}}}
            - if:
                - condition: template
                  value_template: >-
                    {{{{ duree_s >= {MAINTENANCE_RAPPEL_H * 3600} and duree_s % {MAINTENANCE_RAPPEL_H * 3600} < 300 }}}}
              then:
                - variables:
                    nom: "{{{{ state_attr(interrupteur, 'friendly_name') | replace(' Maintenance', '') }}}}"
                    heures: "{{{{ (duree_s / 3600) | round(0) | int }}}}"
                - action: persistent_notification.create
                  data:
                    title: "🔧 {{{{ nom }}}} en maintenance depuis {{{{ heures }}}} h"
                    message: "Penser à terminer la maintenance (interrupteur Maintenance de la carte du nœud)."
                    notification_id: "maintenance_rappel_{{{{ repeat.item }}}}"
                - action: notify.email_kebir
                  data:
                    title: "🔧 {{{{ nom }}}} en maintenance depuis {{{{ heures }}}} h"
                    message: >-
                      {{{{ nom }}}} est en maintenance depuis {{{{ heures }}}} h ({{{{ now().strftime('%d/%m/%Y %H:%M') }}}}) :
                      penser à la terminer (interrupteur Maintenance de la carte du nœud).

  # ------------------------------------------------------------
  # Commande d'un appareil du CYD refusée pour maintenance (Home-Assist 4.7 : « <nom> REFUSEE en maintenance » sur son
  # topic d'état ; le CYD republie aussi l'état réel, qui remet l'interrupteur de HA) → notification
  # ------------------------------------------------------------
  - id: appareils_commande_refusee_maintenance
    alias: Appareils CYD - Commande refusée (maintenance)
    mode: queued
    triggers:
      - trigger: mqtt
        topic: "home/+/state"
        value_template: "{{{{ 'oui' if value.endswith(' REFUSEE en maintenance') else 'non' }}}}"
        payload: "oui"
    actions:
      - action: persistent_notification.create
        data:
          title: "🔧 {{{{ trigger.payload | replace(' REFUSEE en maintenance', '') }}}} en maintenance"
          message: "Commande refusée : l'appareil est en maintenance ({{{{ now().strftime('%d/%m/%Y %H:%M') }}}})."
          notification_id: "refus_maintenance_{{{{ trigger.topic.split('/')[1] }}}}"

  # ------------------------------------------------------------
  # Démarrage de HA (22/11) : le CYD principal republie les états de ses appareils (commande ETATS, Home-Assist 4.7) :
  # ses réponses ONR / OFFR ne sont pas retenues, et les interrupteurs restaient « unknown » (le bouton envoyait OFF)
  # ------------------------------------------------------------
  - id: cyd_etats_au_demarrage_ha
    alias: CYD - États des appareils au démarrage de HA
    mode: single
    triggers:
      - trigger: homeassistant
        event: start
    actions:
      - delay: 20
      - action: mqtt.publish
        data:
          topic: "home/configuration/command"
          payload: "ETATS"
  # ------------------------------------------------------------
  # Mode maintenance : état publié par le nœud (sensor.<id>_maintenance) → notification ; sortie → interrupteur éteint
  # (efface l'ordre retenu) et mail des capteurs toujours en retard (mails suspendus pendant la maintenance) ;
  # refus : automatisation noeuds_maintenance_refus (ci-dessous)
  # ------------------------------------------------------------
  - id: noeuds_maintenance_etat
    alias: Nœuds Wi-Fi - Mode maintenance (notification)
    mode: queued
    triggers:
      - trigger: state
        entity_id:
{etats}    conditions:
      - condition: template
        value_template: >-
          {{{{ trigger.from_state is not none and trigger.from_state.state not in ['unknown', 'unavailable']
             and trigger.to_state.state != trigger.from_state.state }}}}
    actions:
      - variables:
          capteur: "{{{{ trigger.entity_id.split('.')[1] | replace('_maintenance', '') }}}}"
          nom: "{{{{ trigger.to_state.name | replace(' Maintenance', '') }}}}"
          etat: "{{{{ trigger.to_state.state }}}}"
          message: "{{{{ trigger.to_state.attributes.message | default('') }}}}"
          retards: >-
            {{%- set r = {retards_de_noeud()} -%}}
            {{{{ r.get(capteur, []) | select('is_state', 'on') | map('state_attr', 'friendly_name')
               | map('replace', ' En retard', '') | list }}}}
      - choose:
          - conditions:
              - condition: template
                value_template: "{{{{ etat == 'ACTIVE' }}}}"
            sequence:
              - action: persistent_notification.create
                data:
                  title: "🔧 {{{{ nom }}}} en maintenance"
                  message: "{{{{ message | regex_replace('^ACTIVE,? *', '') }}}}"
                  notification_id: "maintenance_{{{{ capteur }}}}"
          - conditions:
              - condition: template
                value_template: "{{{{ etat == 'INACTIVE' }}}}"
            sequence:
              - action: persistent_notification.create
                data:
                  # LoRa (Capteur 5.0) : « INACTIVE abandon : <raison> » si la reprise après un redémarrage a échoué
                  title: >-
                    {{{{ '⚠️ ' ~ nom ~ ' : maintenance abandonnée' if ' abandon' in message
                       else '✅ ' ~ nom ~ ' : fin de maintenance' }}}}
                  message: >-
                    {{%- if ' abandon' in message -%}}
                    {{{{ message | regex_replace('^INACTIVE abandon : ', '') }}}} ({{{{ now().strftime('%d/%m/%Y %H:%M') }}}}) ; {{{{ nom }}}} reprend son sommeil normal.
                    {{%- else -%}}
                    {{{{ nom }}}} a quitté la maintenance ({{{{ now().strftime('%d/%m/%Y %H:%M') }}}}) et reprend son sommeil normal.
                    {{%- endif -%}}
                    {{%- if retards %}} ⚠ Toujours sans nouvelles : {{{{ retards | join(', ') }}}}.{{%- endif %}}
                  notification_id: "maintenance_{{{{ capteur }}}}"
              - if:
                  - condition: template
                    value_template: "{{{{ is_state('input_boolean.' ~ capteur ~ '_maintenance', 'on') }}}}"
                then:
                  - action: input_boolean.turn_off
                    target:
                      entity_id: "input_boolean.{{{{ capteur }}}}_maintenance"
              - if:
                  - condition: template
                    value_template: "{{{{ retards | count > 0 }}}}"
                then:
                  - action: notify.email_kebir
                    data:
                      title: "⚠️ {{{{ retards | join(', ') }}}} : plus de nouvelles (fin de maintenance de {{{{ nom }}}})"
                      message: >-
                        ⚠ {{{{ retards | join(', ') }}}} : toujours en retard à la fin de la maintenance de {{{{ nom }}}}
                        ({{{{ now().strftime('%d/%m/%Y %H:%M') }}}}) ; mail suspendu pendant la maintenance.

  # ------------------------------------------------------------
  # Mode maintenance refusée (22/11) : réagit à CHAQUE message « REFUSEE … » du topic d'état (et non au changement d'état
  # du capteur, qui manquait un refus répété ou reçu alors que le capteur était encore inconnu) → notification et
  # interrupteur éteint
  # ------------------------------------------------------------
  - id: noeuds_maintenance_refus
    alias: Nœuds - Mode maintenance refusée
    mode: queued
    triggers:
{topics_etat}    conditions:
      - condition: template
        value_template: "{{{{ trigger.payload.split(' ')[0] | upper == 'REFUSEE' }}}}"
    actions:
      - variables:
          capteur: "{{{{ trigger.topic.split('/')[1][4:] }}}}"
          nom: "{{{{ (state_attr('sensor.' ~ capteur ~ '_maintenance', 'friendly_name') or capteur) | replace(' Maintenance', '') }}}}"
          message: "{{{{ trigger.payload | regex_replace(' \\\\d{{1,3}}(\\\\.\\\\d{{1,3}}){{3}}$', '') | replace('REFUSEE ', '') }}}}"
      - action: persistent_notification.create
        data:
          title: "❌ {{{{ nom }}}} : maintenance refusée"
          message: "{{{{ message }}}}"
          notification_id: "maintenance_{{{{ capteur }}}}"
      - action: input_boolean.turn_off
        target:
          entity_id: "input_boolean.{{{{ capteur }}}}_maintenance"
"""


def paquet():
    o = []
    w = o.append
    w("""# ============================================================
# PACKAGE : NŒUDS CAPTEURS - pilotage à distance des nœuds (LoRa et Wi-Fi)
# Généré par genere_noeuds.py : modifier la liste NOEUDS du générateur plutôt que ce fichier.
#
# Un nœud = une carte (un suffixe : Remise, Cave, ChRDC...) portant plusieurs capteurs unitaires
# (Th<Suffixe>, Bat<Suffixe>, Flotteur<Suffixe>...). Identifiant du nœud : th<suffixe> (ex. thchrdc).
#
# Topics : home/conf<id>/command  commandes
#          home/conf<id>/state    réponses du nœud (CONFIG, ETAT, accusés « COMMANDE reçue »)
#          home/conf<id>/attente  LoRa : commande en attente dans le relais (retenu, publié par le relais)
# File d'attente : LoRa = le relais (envoi au prochain réveil) ;
#                  Wi-Fi = commande publiée en RETENU, effacée par HA à l'accusé ou à la connexion (« online »).
# Entités : sensor.<id>_config (attributs sleepA, sleepI, sleepS, sleepM, sleepL, wakeI, erreur)
#           sensor.<id>_rapport (réponse STATUS), sensor.<id>_commande_en_attente
#           sensor.<id>_derniere_trame, binary_sensor.<id>_eveille
#           sensor.<id>_version (firmware, trame « <nom> VERSION 3.4 31/10/2026 13:13 » : Capteur 3.4),
#           sensor.relaislora_version (Relais-Lora 2.3), binary_sensor.relaislora_connexion,
#           sensor.relaislora_dernier_signal, sensor.relaislora_testament, sensor.relaislora_etat (réponse STATUS,
#           attribut texte) : vue Relais LoRa ; connexion = signal de moins de 3 min (ALIVE toutes les 60 s)
#           input_boolean.<id>_sleepa, input_number.<id>_sleepi / _sleeps / _sleepm / _sleepl / _wakei
#           input_text.<id>_commande (commande libre)
#           Délai d'alerte : input_number.<id>_<préfixe>_alerte (min, Capteur 4.4) de chaque capteur : thhum, bat, mfv,
#           jn, rgb ; attributs de même nom de sensor.<id>_config,
#           binary_sensor.<capteur>_en_retard (home/alerte/<capteur>, publié par le CYD principal ; attribut « le »),
#           automatisation « Capteurs - Mail capteur en retard ou revenu »
#           Mode maintenance (Capteur 4.9 Wi-Fi, 5.0 LoRa) : input_boolean.<id>_maintenance,
#           sensor.<id>_maintenance (22/11 : plus de durée ni d heure de fin)
#           (home/conf<id>/maintenance/etat) ; ordre retenu sur home/conf<id>/maintenance (Wi-Fi) ou commande
#           MAINTENANCE par la file du relais (LoRa)
# Les commandes sont décrites dans Doc/mqtt.docx § 3.2 (et l'aide « ? » de la page du relais).
# ============================================================

# Pas de bloc « mqtt: » ici : il est déjà un dictionnaire dans configuration.yaml (fusion de paquet refusée).
# Les capteurs MQTT sont donc des templates à déclencheur MQTT (comme packages/chauffage.yaml).
template:""")
    for n in NOEUDS:
        i, nom = n["id"], n["nom"]
        if n["mode"] == "lora":
            w(f"""  # ---------- {nom} : commande en attente dans le relais (« STATUS (envoi 1/10) » ou « aucune », retenu) ----------
  - trigger:
      - trigger: mqtt
        topic: "home/conf{i}/attente"
    sensor:
      - name: "{nom} Commande en attente"
        unique_id: {i}_commande_attente
        icon: mdi:timer-sand
        state: "{{{{ trigger.payload[:255] }}}}"
""")
        else:
            w(f"""  # ---------- {nom} : commande en attente = message retenu sur le topic command ----------
  # Vide, ou ancien testament retenu « <nom> offline » (ancien firmware) : « aucune »
  - trigger:
      - trigger: mqtt
        topic: "home/conf{i}/command"
    sensor:
      - name: "{nom} Commande en attente"
        unique_id: {i}_commande_attente
        icon: mdi:timer-sand
        state: >-
          {{%- set p = trigger.payload | trim -%}}
          {{{{ 'aucune' if p == '' or p | lower is search(' offline$') else p[:255] }}}}
""")
        # Actionneur : pas de config de sommeil ; le sensor Config est créé quand même (inutilisé, sans effet)
        w(f"""  # ---------- {nom} : réponse CONFIG (« {nom} CONFIG sleepA:1 sleepI:30 ... [ERREUR cle:val] <IP> ») ----------
  # LoRa (Capteur 3.9) : config trop longue pour une trame → « {nom} CONFIG ... » puis « {nom} CONFIGSUITE ... » ;
  # une trame CONFIGSUITE ne change que les attributs qu'elle contient (les autres gardent la valeur précédente),
  # une trame CONFIG remet à none ceux qu'elle ne contient pas. ERREUR est toujours dans la dernière trame.
  - trigger:
      - trigger: mqtt
        topic: "home/conf{i}/state"
        value_template: "{{{{ (value.split(' ') + [''])[1] | upper }}}}"
        payload: "CONFIG"
      - trigger: mqtt
        topic: "home/conf{i}/state"
        value_template: "{{{{ (value.split(' ') + [''])[1] | upper }}}}"
        payload: "CONFIGSUITE"
    sensor:
      - name: "{nom} Config"
        unique_id: {i}_config
        device_class: timestamp
        icon: mdi:cog
        state: "{{{{ now().isoformat() }}}}"
        attributes:""")
        # mute : absent de la réponse d'un firmware antérieur au 28/10/2026 → none
        # jn_* : nœud équipé du détecteur jour / nuit seulement ; mfv_* : nœud équipé du flotteur (fl) seulement
        # <préfixe>_force, <préfixe>_alerte : forçage et délai d'alerte (Capteur 4.4) de chaque capteur ; absents : none
        # sleepC : durée de sommeil en cours (Capteur 4.2 : temporaire SLEEPS/M/L ou sleepI ; absente avant : none)
        for k in (["sleepA", "sleepI", "sleepC", "sleepS", "sleepM", "sleepL", "wakeI", "mute"]
                  + ([c for c, _, _ in PARAMS_JN] if n.get("jn") else [])
                  + ([c for c, _, _ in PARAMS_FL] if n.get("fl") else [])
                  + cles_alerte(n)):
            w(f"""          {k}: >-
            {{%- set suite = (trigger.payload.split(' ') + [''])[1] | upper == 'CONFIGSUITE' -%}}
            {{%- set m = trigger.payload.split(' ERREUR')[0] | regex_findall(' {k}:(\\d+)') -%}}
            {{{{ m[0] | int if m else (this.attributes.get('{k}') if suite else none) }}}}""")
        w(f"""          erreur: >-
            {{%- set suite = (trigger.payload.split(' ') + [''])[1] | upper == 'CONFIGSUITE' -%}}
            {{%- set p = trigger.payload.split(' ERREUR ') -%}}
            {{{{ p[1] | regex_replace(' \\d{{1,3}}(\\.\\d{{1,3}}){{3}}$', '') if p | length > 1
               else (this.attributes.get('erreur', '') if suite else '') }}}}

  # ---------- {nom} : réponse STATUS ----------
  # Wi-Fi et LoRa : une ligne « {nom} ETAT <date> <heure> | [IP : <ip> | ]Wdog : ... | Uptime : ...s <IP> »
  # Ancien firmware Wi-Fi (avant Capteur 2.1) : plusieurs lignes « === ÉTAT {nom} === » (remises sur une ligne, séparées par « | »)
  - trigger:
      - trigger: mqtt
        topic: "home/conf{i}/state"
        value_template: >-
          {{{{ 'ETAT' if (value.split(' ') + [''])[1] | upper in ['ETAT', 'ÉTAT'] else '' }}}}
        payload: "ETAT"
    sensor:
      - name: "{nom} Rapport"
        unique_id: {i}_rapport
        icon: mdi:information-outline
        state: >-
          {{%- set p = trigger.payload -%}}
          {{%- if p.startswith('===') -%}}
            {{%- set s = p.split('\\n')[1:] | map('trim') | reject('eq', '') | join(' | ') -%}}
          {{%- else -%}}
            {{%- set s = p.split(' ', 2)[2] -%}}
          {{%- endif -%}}
          {{{{ (s | regex_replace(' {{2,}}', ' ') | regex_replace(' \\d{{1,3}}(\\.\\d{{1,3}}){{3}}$', ''))[:255] }}}}
        attributes:
          recu: "{{{{ now().isoformat() }}}}"

  # ---------- {nom} : activité (éveillé jusqu'à DEEPSLEEP ON, sans délai : même règle que les CYD) ----------
  - trigger:""")
        for topic, nom_trame in trames(n):
            w(f"""      - trigger: mqtt
        topic: "{topic}"
        value_template: "{{{{ value.split(' ')[0] | upper }}}}"
        payload: "{nom_trame}\"""")
        w(f"""      - trigger: mqtt
        topic: "home/conf{i}/state"
    binary_sensor:
      - name: "{nom} Éveillé"
        unique_id: {i}_eveille
        icon: mdi:sleep-off
        state: >-
          {{%- set p = trigger.payload | upper -%}}
          {{{{ 'DEEPSLEEP ON' not in p and not p.endswith(' OFFLINE') }}}}
    sensor:
      - name: "{nom} Dernière trame"
        unique_id: {i}_derniere_trame
        device_class: timestamp
        icon: mdi:access-point
        state: "{{{{ now().isoformat() }}}}"
""")
        w(capteur_version(nom, i, f"home/conf{i}/state", "au démarrage, pas au réveil d'un deep sleep, et après GET"))
        if n.get("ip_auto"):
            w(f"""  # ---------- {nom} : IP (dernier mot de ses trames sur son topic de configuration) ----------
  - trigger:
      - trigger: mqtt
        topic: "home/conf{i}/state"
    sensor:
      - name: "{nom} IP"
        unique_id: {i}_ip
        icon: mdi:ip-network
        state: >-
          {{%- set ip = trigger.payload.split(' ')[-1] -%}}
          {{{{ ip if ip is match('^\\d{{1,3}}(\\.\\d{{1,3}}){{3}}$') else this.state }}}}
""")
    # Capteur en retard : publié retenu par le CYD principal (Home-Assist 3.9) sur home/alerte/<capteur>,
    # « RETARD <date> <heure> » ou « OK <date> <heure> », pour les capteurs qui annoncent leur délai d'alerte (Capteur 3.9).
    # Nom comparé sans la casse (le CYD publie le nom tel qu'il est réglé chez lui). Attribut « le » : date et heure du
    # passage en retard ou du retour. État gardé au redémarrage de HA (et message retenu relu).
    for nom_c in noms_alerte():
            w(f"""  # ---------- {nom_c} : en retard (délai d'alerte dépassé) ----------
  - trigger:
      - trigger: mqtt
        topic: "home/alerte/+"
    conditions:
      - condition: template
        value_template: "{{{{ trigger.topic.split('/')[-1] | lower == '{nom_c.lower()}' }}}}"
    binary_sensor:
      - name: "{nom_c} En retard"
        unique_id: {nom_c.lower()}_en_retard
        device_class: problem
        icon: mdi:clock-alert-outline
        state: "{{{{ trigger.payload.split(' ')[0] | upper == 'RETARD' }}}}"
        attributes:
          le: "{{{{ trigger.payload.split(' ')[1:3] | join(' ') }}}}"
""")
    # Mise à jour du firmware : dernière étape publiée par l'appareil (message retenu, relu au redémarrage de HA ;
    # pas d'attribut horodaté, pour qu'une relecture identique ne relance pas l'automatisation)
    for top, lib in APPAREILS_OTA:
            w(f"""  # ---------- {lib} : mise à jour du firmware ----------
  - trigger:
      - trigger: mqtt
        topic: "home/ota/{top}"
    sensor:
      - name: "{top} Mise à jour firmware"
        unique_id: {top.lower()}_ota
        icon: mdi:update
        state: "{{{{ trigger.payload.split(' ')[0] | upper }}}}"
        attributes:
          message: "{{{{ trigger.payload | regex_replace(' \\\\d{{1,3}}(\\\\.\\\\d{{1,3}}){{3}}$', '') }}}}"
          appareil: "{lib}"
""")
    # Mode maintenance (Capteur 4.9) : état publié, retenu, par le nœud : « ACTIVE jusqu'à HH:MM, http://<IP>/update »,
    # « INACTIVE », « REFUSEE <raison> » (+ IP en fin, retirée de l'attribut message)
    for n in MAINTENANCE:
            w(f"""  # ---------- {n['nom']} : mode maintenance (état publié par le nœud) ----------
  - trigger:
      - trigger: mqtt
        topic: "home/conf{n['id']}/maintenance/etat"
    sensor:
      - name: "{n['nom']} Maintenance"
        unique_id: {n['id']}_maintenance
        icon: mdi:wrench
        state: "{{{{ trigger.payload.split(' ')[0] | upper | replace(',', '') }}}}"
        attributes:
          message: "{{{{ trigger.payload | regex_replace(' \\\\d{{1,3}}(\\\\.\\\\d{{1,3}}){{3}}$', '') }}}}"
""")
    w(capteur_version("RelaisLora", "relaislora", "home/confrelaislora/state", "au démarrage et après STATUS"))
    for a in APPAREILS_VERIFIES:
        w(entites_appareil_verifie(*a))
    w(ENTITES_RELAIS)
    w("input_boolean:")
    for n in CAPTEURS:
        w(f"""  # ---------- {n['nom']} ----------
  {n['id']}_sleepa:
    name: "{n['nom']} Deep sleep actif"
    icon: mdi:sleep
  {n['id']}_mute:
    name: "{n['nom']} Mesures muettes"
    icon: mdi:volume-off
""")
    for n in MAINTENANCE:
        w(f"""  {n['id']}_maintenance:
    name: "{n['nom']} Maintenance"
    icon: mdi:wrench
""")
    w("input_number:")
    for n in CAPTEURS:
        w(f"  # ---------- {n['nom']} (bornes du capteur : 1 à 86400 s, wakeI 1 à 3600 s) ----------")
        for k, lib, mx, ic in PARAMS:
            w(f"""  {n['id']}_{k}:
    name: "{n['nom']} {lib}"
    min: 1
    max: {mx}
    step: 1
    mode: box
    unit_of_measurement: "s"
    icon: {ic}""")
        for u, nom_c, k in capteurs_unitaires(n):
            w(f"""  {n['id']}_{k}_force:
    name: "{n['nom']} Forçage {LIBELLES_UNITES[u]}"
    min: {FORCE_MIN_S}
    max: {FORCE_MAX_S}
    step: 1
    mode: box
    unit_of_measurement: "s"
    icon: mdi:timer-refresh-outline""")
            w(f"""  {n['id']}_{k}_alerte:
    name: "{n['nom']} Délai d'alerte {LIBELLES_UNITES[u]}"
    min: 0
    max: {ALERTE_MAX_MIN}
    step: 1
    mode: box
    unit_of_measurement: "min"
    icon: mdi:clock-alert-outline""")
        w("")
    w("input_text:")
    for n in NOEUDS:
        w(f"""  # ---------- {n['nom']} ----------
  {n['id']}_commande:
    name: "{n['nom']} Commande libre"
    max: 100
    icon: mdi:console
""")
    w(f"""script:
  # ------------------------------------------------------------
  # Envoie une commande au nœud.
  # LoRa : via la file d'attente du relais (envoyée au prochain réveil ; ANNULER est traité par le relais).
  # Wi-Fi : publiée en RETENU (le nœud la lit à son réveil) ; effacée par l'automatisation
  #         « Nœuds Wi-Fi - Effacer la commande retenue » ; ANNULER = effacement du message retenu.
  #         Nœuds « sans_retenu » (toujours éveillés, sans « online ») : publiée sans retenu.
  # Refusée si une commande attend déjà (sauf ANNULER) : une nouvelle commande remplacerait celle qui attend.
  # ------------------------------------------------------------
  noeud_commande:
    alias: Nœud capteur - Envoyer une commande
    icon: mdi:send
    mode: queued
    fields:
      capteur:
        name: Nœud
        description: Identifiant du nœud (thremise, thchrdc...)
        required: true
        example: thchrdc
        selector:
          text:
      commande:
        name: Commande
        description: GET, STATUS, REBOOT, ANNULER, SET cle:valeur..., SLEEP..., WDOG...
        required: true
        example: STATUS
        selector:
          text:
    sequence:
      - variables:
          # Nœuds LoRa (les autres sont en Wi-Fi) : même liste que dans genere_noeuds.py
          lora: "{liste_yaml(LORA)}"
          wifi: "{{{{ capteur not in lora }}}}"
          # Nœuds Wi-Fi toujours éveillés sans « online » : commande non retenue (même liste que dans genere_noeuds.py)
          sans_retenu: "{liste_yaml(SANS_RETENU)}"
          retenu: "{{{{ wifi and capteur not in sans_retenu }}}}"
          cmd: "{{{{ commande | trim }}}}"
          attente: "{{{{ states('sensor.' ~ capteur ~ '_commande_en_attente') }}}}"
      - if:
          - condition: template
            value_template: "{{{{ cmd == '' }}}}"
        then:
          - stop: "Commande vide"
      - if:
          - condition: template
            value_template: >-
              {{{{ cmd | upper != 'ANNULER' and attente not in ['aucune', 'unknown', 'unavailable', ''] }}}}
        then:
          - action: persistent_notification.create
            data:
              title: "Nœud {{{{ capteur }}}}"
              message: >-
                Commande « {{{{ cmd }}}} » refusée : « {{{{ attente }}}} » est déjà en attente.
                Annulez-la d'abord, ou attendez le prochain réveil du nœud.
          - stop: "Une commande est déjà en attente"
      - action: mqtt.publish
        data:
          topic: "home/conf{{{{ capteur }}}}/command"
          payload: "{{{{ '' if wifi and cmd | upper == 'ANNULER' else cmd }}}}"
          retain: "{{{{ retenu }}}}"

  # ------------------------------------------------------------
  # Efface le message retenu du topic command (commande restée en retenu, ancien testament « <nom> offline »...)
  # Sans effet sur la file du relais (il ignore un message vide).
  # ------------------------------------------------------------
  noeud_nettoyer_retenu:
    alias: Nœud capteur - Nettoyer le message retenu
    icon: mdi:broom
    mode: queued
    fields:
      capteur:
        name: Nœud
        description: Identifiant du nœud (thremise, thchrdc...)
        required: true
        example: thchrdc
        selector:
          text:
    sequence:
      - action: mqtt.publish
        data:
          topic: "home/conf{{{{ capteur }}}}/command"
          payload: ""
          retain: true

  # ------------------------------------------------------------
  # Un seul SET avec les réglages qui diffèrent de la dernière config reçue
  # ------------------------------------------------------------
  noeud_enregistrer:
    alias: Nœud capteur - Enregistrer les réglages
    icon: mdi:content-save
    mode: queued
    fields:
      capteur:
        name: Nœud
        description: Identifiant du nœud (thremise, thchrdc...)
        required: true
        example: thchrdc
        selector:
          text:
    sequence:
      - variables:
          cfg: "sensor.{{{{ capteur }}}}_config"
          params: >-
            {{%- set ns = namespace(s='') -%}}
            {{%- set a = 1 if is_state('input_boolean.' ~ capteur ~ '_sleepa', 'on') else 0 -%}}
            {{%- if a != state_attr(cfg, 'sleepA') -%}}{{%- set ns.s = ns.s ~ ' sleepA:' ~ a -%}}{{%- endif -%}}
            {{#- mute : seulement si le firmware le connaît (présent dans la dernière config reçue) -#}}
            {{%- set m = 1 if is_state('input_boolean.' ~ capteur ~ '_mute', 'on') else 0 -%}}
            {{%- if state_attr(cfg, 'mute') is not none and m != state_attr(cfg, 'mute') -%}}{{%- set ns.s = ns.s ~ ' mute:' ~ m -%}}{{%- endif -%}}
            {{%- for k in ['sleepI', 'sleepS', 'sleepM', 'sleepL', 'wakeI'] -%}}
              {{%- set v = states('input_number.' ~ capteur ~ '_' ~ k | lower) | float(0) | int -%}}
              {{%- if v > 0 and v != state_attr(cfg, k) -%}}{{%- set ns.s = ns.s ~ ' ' ~ k ~ ':' ~ v -%}}{{%- endif -%}}
            {{%- endfor -%}}
            {{#- Forçages et délais d'alerte : seulement ceux de la dernière config reçue et dont le champ existe ;
                 délai 0 permis (au plus tôt), forçage de {FORCE_MIN_S} s au moins -#}}
            {{%- for k in {liste_yaml(CLES_ALERTE)} -%}}
              {{%- if state_attr(cfg, k) is not none and states('input_number.' ~ capteur ~ '_' ~ k) not in ['unknown', 'unavailable'] -%}}
                {{%- set v = states('input_number.' ~ capteur ~ '_' ~ k) | float(-1) | int -%}}
                {{%- if v >= 0 and v != state_attr(cfg, k) -%}}{{%- set ns.s = ns.s ~ ' ' ~ k ~ ':' ~ v -%}}{{%- endif -%}}
              {{%- endif -%}}
            {{%- endfor -%}}
            {{{{- ns.s | trim -}}}}
          # Réglages trop courts (faute de frappe, champs restés au minimum) : 10 s au moins
          trop_courts: >-
            {{%- set ns = namespace(l=[]) -%}}
            {{%- for k in ['sleepI', 'sleepS', 'sleepM', 'sleepL', 'wakeI'] -%}}
              {{%- if states('input_number.' ~ capteur ~ '_' ~ k | lower) | float(0) < 10 -%}}{{%- set ns.l = ns.l + [k] -%}}{{%- endif -%}}
            {{%- endfor -%}}
            {{{{- ns.l | join(', ') -}}}}
      # Sans config reçue, les champs ne reflètent pas le nœud (valeur minimale à la création) : envoi refusé
      - if:
          - condition: template
            value_template: "{{{{ state_attr(cfg, 'sleepI') is none }}}}"
        then:
          - action: persistent_notification.create
            data:
              title: "Nœud {{{{ capteur }}}}"
              message: >-
                Config du nœud inconnue : cliquez d'abord sur « Relire » et attendez son réveil,
                les réglages se rempliront avec ses vraies valeurs.
          - stop: "Config inconnue"
      - if:
          - condition: template
            value_template: "{{{{ trop_courts != '' }}}}"
        then:
          - action: persistent_notification.create
            data:
              title: "Nœud {{{{ capteur }}}}"
              message: "Envoi refusé : durée inférieure à 10 s pour {{{{ trop_courts }}}}."
          - stop: "Durée trop courte"
      - if:
          - condition: template
            value_template: "{{{{ params == '' }}}}"
        then:
          - action: persistent_notification.create
            data:
              title: "Nœud {{{{ capteur }}}}"
              message: "Aucun réglage modifié : rien à envoyer."
          - stop: "Aucune modification"
      - action: script.noeud_commande
        data:
          capteur: "{{{{ capteur }}}}"
          commande: "SET {{{{ params }}}}"

  # ------------------------------------------------------------
  # Envoie la commande libre saisie dans input_text.<nœud>_commande, puis vide le champ
  # ------------------------------------------------------------
  noeud_commande_libre:
    alias: Nœud capteur - Envoyer la commande libre
    icon: mdi:console
    mode: queued
    fields:
      capteur:
        name: Nœud
        description: Identifiant du nœud (thremise, thchrdc...)
        required: true
        example: thchrdc
        selector:
          text:
    sequence:
      - variables:
          cmd: "{{{{ states('input_text.' ~ capteur ~ '_commande') | trim }}}}"
      # 22/11 : champ vide (état « unknown » à vide) : rien envoyé (« unknown » partait au nœud)
      - condition: template
        value_template: "{{{{ cmd not in ['', 'unknown', 'unavailable'] }}}}"
      - action: script.noeud_commande
        data:
          capteur: "{{{{ capteur }}}}"
          commande: "{{{{ cmd }}}}"
      - action: input_text.set_value
        target:
          entity_id: "input_text.{{{{ capteur }}}}_commande"
        data:
          value: ""

automation:
  # ------------------------------------------------------------
  # Config reçue du nœud : recopiée dans les réglages (input_boolean / input_number)
  # ------------------------------------------------------------
  - id: capteurs_lora_synchro_reglages
    alias: Nœuds capteurs - Recopier la config reçue dans les réglages
    mode: queued
    triggers:
      - trigger: state
        entity_id:""")
    for n in CAPTEURS:
        w(f"          - sensor.{n['id']}_config")
    w(f"""    actions:
      - variables:
          capteur: "{{{{ trigger.entity_id.split('.')[1] | replace('_config', '') }}}}"
      - if:
          - condition: template
            value_template: "{{{{ state_attr(trigger.entity_id, 'sleepA') is not none }}}}"
        then:
          - action: >-
              input_boolean.turn_{{{{ 'on' if state_attr(trigger.entity_id, 'sleepA') == 1 else 'off' }}}}
            target:
              entity_id: "input_boolean.{{{{ capteur }}}}_sleepa"
      - if:
          - condition: template
            value_template: "{{{{ state_attr(trigger.entity_id, 'mute') is not none }}}}"
        then:
          - action: >-
              input_boolean.turn_{{{{ 'on' if state_attr(trigger.entity_id, 'mute') == 1 else 'off' }}}}
            target:
              entity_id: "input_boolean.{{{{ capteur }}}}_mute"
      - repeat:
          for_each: ["sleepI", "sleepS", "sleepM", "sleepL", "wakeI"]
          sequence:
            - if:
                - condition: template
                  value_template: "{{{{ state_attr(trigger.entity_id, repeat.item) is number }}}}"
              then:
                - action: input_number.set_value
                  target:
                    entity_id: "input_number.{{{{ capteur }}}}_{{{{ repeat.item | lower }}}}"
                  data:
                    value: "{{{{ state_attr(trigger.entity_id, repeat.item) }}}}"
      # Forçages et délais d'alerte, si le nœud les envoie et que le champ existe
      - repeat:
          for_each: {liste_yaml(CLES_ALERTE)}
          sequence:
            - if:
                - condition: template
                  value_template: >-
                    {{{{ state_attr(trigger.entity_id, repeat.item) is number
                       and states('input_number.' ~ capteur ~ '_' ~ repeat.item) not in ['unknown', 'unavailable'] }}}}
              then:
                - action: input_number.set_value
                  target:
                    entity_id: "input_number.{{{{ capteur }}}}_{{{{ repeat.item }}}}"
                  data:
                    value: "{{{{ state_attr(trigger.entity_id, repeat.item) }}}}"

  # ------------------------------------------------------------
  # Capteur en retard / revenu (home/alerte/<capteur>, publié par le CYD principal) : mail.
  # Déclenché par le changement d'état (pas par le message MQTT) : le message retenu relu au redémarrage de HA
  # ne renvoie pas de mail.
  # ------------------------------------------------------------
  - id: capteurs_alerte_retard_mail
    alias: Capteurs - Mail capteur en retard ou revenu
    description: Délai d'alerte dépassé (Capteur 3.9, Home-Assist 3.9)
    mode: queued
    triggers:
      - trigger: state
        entity_id:""")
    for nom_c in noms_alerte():
            w(f"          - binary_sensor.{nom_c.lower()}_en_retard")
    # Passage à « on » depuis « off » ou « unknown » (1er message reçu = déjà un retard) ; pas depuis « unavailable »
    # (rechargement des templates) ni « on » (changement d'attribut seul)
    w(f"""        to: "on"
        not_from:
          - "on"
          - "unavailable"
      - trigger: state
        entity_id:""")
    for nom_c in noms_alerte():
            w(f"          - binary_sensor.{nom_c.lower()}_en_retard")
    w(f"""        from: "on"
        to: "off"
    conditions:
      # Mode maintenance (Capteur 4.9) : pas de mail pendant la maintenance du nœud (téléversement, redémarrages) ;
      # à la sortie, mail si le capteur est toujours en retard (automatisation noeuds_maintenance_etat)
      - condition: template
        value_template: >-
          {{%- set noeuds = {noeud_de_capteur()} -%}}
          {{%- set c = trigger.entity_id.split('.')[1] | replace('_en_retard', '') -%}}
          {{{{ c not in noeuds or not is_state('sensor.' ~ noeuds[c] ~ '_maintenance', 'ACTIVE') }}}}
    actions:
      - variables:
          capteur: "{{{{ trigger.to_state.name | replace(' En retard', '') }}}}"
          le: "{{{{ trigger.to_state.attributes.le | default(now().strftime('%d/%m/%Y %H:%M:%S')) }}}}"
          date: "{{{{ le.split(' ')[0] }}}}"
          heure: "{{{{ (le.split(' ') + [''])[1][:5] }}}}"
      - action: notify.email_kebir
        data:
          title: >-
            {{{{ '⚠️ ' ~ capteur ~ ' : plus de nouvelles' if trigger.to_state.state == 'on'
               else '✅ ' ~ capteur ~ ' : de retour' }}}}
          message: >-
            {{%- if trigger.to_state.state == 'on' -%}}
            ⚠ {{{{ capteur }}}} : aucune nouvelle depuis le {{{{ date }}}} à {{{{ heure }}}} (délai d'alerte dépassé).
            {{%- else -%}}
            ✅ {{{{ capteur }}}} : de nouveau des nouvelles ({{{{ date }}}} à {{{{ heure }}}}).
            {{%- endif -%}}
""")
    w(automatisations_maintenance())
    w(f"""
  # ------------------------------------------------------------
  # Mise à jour du firmware à distance : notification à chaque étape, mail du résultat (OK, ECHEC, RETOUR)
  # Déclenchée par un changement du message (pas par sa relecture au redémarrage de HA : même message, rien ne change)
  # ------------------------------------------------------------
  - id: firmware_mise_a_jour_notification
    alias: Firmware - Mise à jour à distance (notification et mail)
    mode: queued
    triggers:
      - trigger: state
        entity_id:
{''.join(f"          - sensor.{top.lower()}_mise_a_jour_firmware" + chr(10) for top, _ in APPAREILS_OTA)}        attribute: message
    conditions:
      - condition: template
        value_template: >-
          {{{{ trigger.from_state is not none and trigger.from_state.state not in ['unknown', 'unavailable']
             and trigger.to_state.attributes.message is defined }}}}
    actions:
      - variables:
          appareil: "{{{{ trigger.to_state.attributes.appareil }}}}"
          etape: "{{{{ trigger.to_state.state }}}}"
          message: "{{{{ trigger.to_state.attributes.message }}}}"
          icone: >-
            {{{{ {{'OK': '✅', 'ECHEC': '❌', 'RETOUR': '↩️', 'DEBUT': '⏳', 'TRANSFERT': '⏳', 'ATTENTE': '🔧'}}.get(etape, 'ℹ️') }}}}
          libelle: >-
            {{{{ {{'OK': 'mise à jour réussie', 'ECHEC': 'mise à jour refusée ou échouée',
                 'RETOUR': 'retour au firmware précédent', 'DEBUT': 'mise à jour commencée',
                 'TRANSFERT': 'firmware reçu, redémarrage',
                 'ATTENTE': 'prêt pour une mise à jour'}}.get(etape, etape) }}}}
      - action: persistent_notification.create
        data:
          title: "{{{{ icone }}}} {{{{ appareil }}}} : {{{{ libelle }}}}"
          message: "{{{{ message }}}}"
      - if:
          - condition: template
            value_template: "{{{{ etape in ['OK', 'ECHEC', 'RETOUR'] }}}}"
        then:
          - action: notify.email_kebir
            data:
              title: "{{{{ icone }}}} {{{{ appareil }}}} : {{{{ libelle }}}}"
              message: "{{{{ icone }}}} {{{{ appareil }}}} : {{{{ libelle }}}}. Détail : {{{{ message }}}}"

  # ------------------------------------------------------------
  # Appareils RF vérifiés par un nœud de présence : notification quand le CYD principal signale un échec
  # (« <nom> ECHEC ON|OFF <essais> » sur home/<appareil>/state, Home-Assist 3.6)
  # ------------------------------------------------------------
  - id: appareils_rf_echec_commande
    alias: Appareils RF - Échec de commande (nœud de présence)
    description: Le CYD principal n'a pas atteint l'état voulu après N envois du code (Home-Assist 3.6)
    mode: queued
    triggers:
      - trigger: mqtt
        topic: "home/+/state"
        value_template: "{{{{ 'oui' if value.split(' ')[1:2] == ['ECHEC'] else 'non' }}}}"
        payload: "oui"
    actions:
      - variables:
          m: "{{{{ trigger.payload.split(' ') }}}}"
          message: >-
            {{{{ m[0] }}}} : commande {{{{ m[2] if m | count > 2 else '?' }}}} non réalisée après
            {{{{ m[3] if m | count > 3 else '?' }}}} essais ({{{{ now().strftime('%d/%m/%Y %H:%M') }}}}).
            Vérifier la prise RF et le nœud de présence.
      - action: persistent_notification.create
        data:
          title: "{{{{ m[0] }}}} : échec de commande"
          message: "{{{{ message }}}}"
          notification_id: "echec_{{{{ m[0] | lower }}}}"

  # ------------------------------------------------------------
  # Nœuds Wi-Fi : efface la commande retenue dès que le nœud l'a reçue, c.-à-d. à son accusé
  # (« <nom> COMMANDE reçue ... ») ou à sa connexion (« <nom> online le ... », publié APRÈS ses abonnements :
  # la commande retenue lui est déjà remise). Évite qu'elle soit rejouée à chaque réveil (REBOOT en boucle).
  # ------------------------------------------------------------
  - id: noeuds_wifi_effacer_commande_retenue
    alias: Nœuds Wi-Fi - Effacer la commande retenue
    mode: queued
    triggers:
      # home/+/state couvre home/thermometre/state (« online ») et home/conf<id>/state (accusé) ;
      # filtré dans le déclencheur pour ne pas lancer l'automatisation à chaque mesure
      - trigger: mqtt
        topic: "home/+/state"
        value_template: >-
          {{{{ 'oui' if (' COMMANDE reçue ' in value or ' online le ' in value) else 'non' }}}}
        payload: "oui"
    variables:
      # Nœuds Wi-Fi : même liste que dans genere_noeuds.py
      wifi: "{liste_yaml(WIFI)}"
      capteur: "{{{{ (trigger.payload.split(' ') + [''])[0] | lower }}}}"
    conditions:
      - condition: template
        value_template: >-
          {{{{ capteur in wifi
             and states('sensor.' ~ capteur ~ '_commande_en_attente') not in ['aucune', 'unknown', 'unavailable', ''] }}}}
    actions:
      - action: mqtt.publish
        data:
          topic: "home/conf{{{{ capteur }}}}/command"
          payload: ""
          retain: true
""")
    return "\n".join(o)


# ============================================================ VUE
def bouton(nom, icone, script, i, commande=None, confirmation=None, rouge=False, indent=14):
    p = " " * indent
    s = [f"{p}- type: button", f"{p}  name: {nom}", f"{p}  icon: {icone}", f"{p}  tap_action:",
         f"{p}    action: perform-action", f"{p}    perform_action: script.{script}", f"{p}    data:",
         f"{p}      capteur: {i}"]
    if commande:
        s.append(f"{p}      commande: {commande}")
    if confirmation:
        s += [f"{p}    confirmation:", f"{p}      text: {confirmation}"]
    if rouge:
        s += [f"{p}  card_mod:", f"{p}    style: |", f"{p}      ha-card {{", f"{p}        height: 60px !important;",
              f"{p}        background: rgba(200,0,0,0.2) !important;", f"{p}      }}",
              f"{p}      ha-icon {{ color: red !important; }}"]
    else:
        s += [f"{p}  card_mod:", f'{p}    style: "ha-card {{ height: 60px !important; }}"']
    return "\n".join(s)


# Mode maintenance : carte entities (interrupteur) + markdown d'état, indentées de « indent » espaces.
# ⏳ ordre envoyé, pas encore confirmé (nœud endormi, ordre dans la file du relais, CYD qui ferme la prise) ; 🔧 confirmé
def cartes_maintenance(n, indent):
    i, nom = n["id"], n["nom"]
    if n.get("prise"):
        attente = f"⏳ **En attente du CYD principal** (prise de {n.get('titre', nom)})"
    elif n["mode"] == "lora":
        attente = f"⏳ **En attente du réveil** de {nom} (ordre dans la file du relais)"
    else:
        attente = f"⏳ **En attente du réveil** de {nom}"
    lignes = [
        "- type: entities",
        "  title: Maintenance",
        "  entities:",
        f"    - entity: input_boolean.{i}_maintenance",
        "      name: Maintenance (jusqu'à extinction ; refusée si le nœud est invisible)",
        "- type: markdown",
        "  content: |",
        f"    {{% set m = states('sensor.{i}_maintenance') %}}",
        f"    {{% set msg = state_attr('sensor.{i}_maintenance', 'message') or '' %}}",
        "    {% if m == 'ACTIVE' %}🔧 **En maintenance** : {{ msg | regex_replace('^ACTIVE,? *', '') }}",
        f"    {{% elif is_state('input_boolean.{i}_maintenance', 'on') %}}{attente}",
        "    {% elif m == 'REFUSEE' %}❌ **Dernière demande refusée** : {{ msg | replace('REFUSEE ', '') }}",
        "    {% elif ' abandon' in msg %}⚠️ **Dernière maintenance abandonnée** : {{ msg | replace('INACTIVE abandon : ', '') }}",
        "    {% else %}Pas en maintenance.{% endif %}",
    ]
    return "\n".join(" " * indent + l for l in lignes)


# Teinte de fond de chaque nœud (cartes entities et markdown de sa section, pas les boutons), pour les distinguer ;
# transparence faible : lisible en thème clair comme en thème sombre
FONDS_NOEUDS = ["rgba(33,150,243,0.15)",   # bleu
                "rgba(76,175,80,0.15)",    # vert
                "rgba(255,152,0,0.15)",    # orange
                "rgba(156,39,176,0.15)",   # violet
                "rgba(0,150,136,0.15)",    # bleu-vert
                "rgba(233,30,99,0.15)",    # rose
                "rgba(121,85,72,0.18)"]    # brun


def fond_cartes(texte, couleur):
    import re
    # Ajoute card_mod (fond) sous chaque « - type: entities » / « - type: markdown » de la section
    return re.sub(r"^( *)- type: (entities|markdown)$",
                  lambda m: (f"{m.group(0)}\n{m.group(1)}  card_mod:\n"
                             f"{m.group(1)}    style: \"ha-card {{ background: {couleur} !important; }}\""),
                  texte, flags=re.M)


def vue():
    o = []
    w = o.append
    w("""# Vue « Nœuds capteurs » du tableau Système (https://ha.jbil.org/dashboard-systeme/noeuds-capteurs)
# Généré par genere_noeuds.py (entités et scripts : packages/noeuds_capteurs.yaml).
# Installation : tableau Système → ✏️ → vue « Capteurs LoRa » (ou « + » nouvelle vue) → ⋮ → « Modifier en YAML »
# → remplacer par ce fichier → Enregistrer.
type: sections
max_columns: 4
title: Nœuds capteurs
path: noeuds-capteurs
icon: mdi:access-point-network
show_icon_and_title: true
sections:""")
    for rang, n in enumerate(CAPTEURS):
        if not n.get("vue", True):
            continue
        debut = len(o)
        i, nom, wifi = n["id"], n["nom"], n["mode"] == "wifi"
        icone = "mdi:wifi" if wifi else "mdi:radio-tower"
        w(f"""  # ======================= {nom} ({'Wi-Fi' if wifi else 'LoRa'}) =======================
  - type: grid
    cards:
      - type: vertical-stack
        cards:
          - type: heading
            heading: {nom} · {'Wi-Fi' if wifi else 'LoRa'}
            heading_style: title
            icon: {icone}
          - type: entities
            entities:
              - entity: binary_sensor.{i}_eveille
                name: Éveillé
              - entity: sensor.{i}_derniere_trame
                name: Dernière trame
                format: relative
              - entity: sensor.{i}_commande_en_attente
                name: Commande en attente
              - entity: sensor.{i}_config
                name: Config reçue
                format: relative
              - entity: sensor.{i}_version
                name: Firmware
              - type: attribute
                entity: sensor.{i}_version
                attribute: compilation
                name: Compilé le""")
        if n["mesures"]:
            w("""          - type: entities
            title: Mesures
            entities:""")
            for e, lib in n["mesures"]:
                w(f"""              - entity: {e}
                name: {lib}""")
        if capteurs_unitaires(n):
            # Délai d'alerte (home/alerte/<capteur>, CYD principal) : une ligne par capteur
            w("""          - type: markdown
            title: Nouvelles des capteurs
            content: |""")
            # Délai d'alerte recalculé comme le nœud (CCapteurBase::getDelaiMinimumS / getDelaiAlerteS, global.h
            # DELAI_ALERTE_EVEIL_S 10, DELAI_ALERTE_MARGE_S 60) d'après la dernière CONFIG : explique l'heure des mails.
            # <p>_alerte (min) relevé au minimum
            w(f"""              {{% set cfg = 'sensor.{i}_config' %}}
              {{% set sc = state_attr(cfg, 'sleepC') or state_attr(cfg, 'sleepI') %}}
              {{% set sa = state_attr(cfg, 'sleepA') %}}""")
            for u, nom_c, p in capteurs_unitaires(n):
                b = f"binary_sensor.{nom_c.lower()}_en_retard"
                w(f"""              {{% if is_state('{b}', 'on') %}}⚠️ **{nom_c}** : aucune nouvelle depuis le {{{{ state_attr('{b}', 'le') }}}}
              {{% elif is_state('{b}', 'off') %}}✅ **{nom_c}** : OK
              {{% else %}}❔ **{nom_c}** : pas encore d'information (nœud ou CYD antérieur à la 3.9 ?)
              {{% endif %}}
              {{%- set f = state_attr(cfg, '{p}_force') %}}{{% set al = state_attr(cfg, '{p}_alerte') %}}
              {{%- if f is not none and al is not none %}}
              {{%- set f = f | int %}}
              {{%- if sa | int(0) == 1 and sc | int(0) > 0 %}}{{% set s = sc | int %}}{{% set nb = [((f + s - 1) // s), 1] | max %}}{{% set it = nb * (s + 10) %}}
              {{%- else %}}{{% set it = f %}}{{% endif %}}
              {{%- set mini = it + 60 %}}
              {{%- set d = [al | int * 60, mini] | max -%}}
              — alerte après **{{{{ (d // 3600) ~ ' h ' ~ '%02d' | format((d % 3600) // 60) if d >= 3600 else ((d // 60) ~ ' min') }}}}** sans nouvelle
              ({{{{ 'au plus tôt' if al | int == 0 else ('délai saisi ' ~ al ~ ' min, relevé au minimum' if d == mini else 'délai saisi ' ~ al ~ ' min') }}}} ;
              minimum {{{{ (mini // 3600) ~ ' h ' ~ '%02d' | format((mini % 3600) // 60) if mini >= 3600 else ((mini // 60) ~ ' min') }}}} :
              forçage {{{{ f }}}} s{{% if sa | int(0) == 1 %}} = {{{{ nb }}}} réveils de {{{{ s }}}} s + 10 s{{% endif %}}, marge 60 s)
              {{% endif %}}
""")  # Ligne vide : un paragraphe par capteur
        if n.get("jn"):
            w("""          - type: entities
            title: Jour / nuit (réglages reçus ; SET jn_... par la commande libre)
            entities:""")
            for k, lib, unite in PARAMS_JN:
                w(f"""              - type: attribute
                entity: sensor.{i}_config
                attribute: {k}
                name: {lib}""")
                if unite:
                    w(f'                suffix: " {unite}"')
            # Rappel de la syntaxe, sous les valeurs (détail dans l'aide en bas de la vue)
            w("""          - type: markdown
            content: |
              Ex. : `SET jn_sbas 15 jn_shaut 25` (commande libre) — clés : `jn_sbas` `jn_shaut` (0 à 100 %, bas < haut),
              `jn_ecl` 0/1, `jn_inter` (1 à 3600 s) ; forçage et délai d'alerte : dans les Réglages""")
        if n.get("fl"):
            w("""          - type: entities
            title: Flotteur (réglages reçus ; SET mfv_... par la commande libre)
            entities:""")
            for k, lib, unite in PARAMS_FL:
                w(f"""              - type: attribute
                entity: sensor.{i}_config
                attribute: {k}
                name: {lib}""")
                if unite:
                    w(f'                suffix: " {unite}"')
            w("""          - type: markdown
            content: |
              Ex. : `SET mfv_revmin 300 mfv_ack 1` (commande libre) — clés : `mfv_rev` 0/1 (réveil par le flotteur),
              `mfv_revmin` (0 à 86400 s), `mfv_ack` 0/1 (confirmation par le contrôleur), `mfv_ackn` (1 à 10 envois)""")
        w(f"""          - type: markdown
            content: |
              {{% set sc = state_attr('sensor.{i}_config', 'sleepC') %}}
              {{% set si = state_attr('sensor.{i}_config', 'sleepI') %}}
              {{% if sc is not none %}}
              💤 **Sommeil en cours** : {{{{ sc }}}} s{{% if sc != si %}} (temporaire SLEEPS/M/L ; SLEEPI pour revenir à l'intervalle standard, {{{{ si }}}} s){{% else %}} (intervalle standard){{% endif %}}.

              {{% endif %}}
              {{% if state_attr('sensor.{i}_config', 'mute') == 1 %}}
              🔇 **Mesures muettes** : {nom} n'émet plus ses mesures (MUTE OFF pour les rétablir).

              {{% endif %}}""")
        if wifi and n.get("ip"):
            w(f"""              {{% set ip = states('{n['ip']}') %}}
              {{% if ip not in ['unknown', 'unavailable', ''] %}}
              **Page Web** : [{{{{ ip }}}}](http://{{{{ ip }}}}/)

              {{% endif %}}""")
        w(f"""              {{% set r = states('sensor.{i}_rapport') %}}
              {{% if r not in ['unknown', 'unavailable'] %}}
              **État** (reçu {{{{ relative_time(as_datetime(state_attr('sensor.{i}_rapport', 'recu'))) }}}}) :

              {{{{ r | replace(' | ', '  \\n') }}}}
              {{% else %}}
              *Pas encore de réponse au bouton État.*
              {{% endif %}}
              {{% set e = state_attr('sensor.{i}_config', 'erreur') %}}
              {{% if e %}}

              ⚠️ **Refusé par le nœud** : {{{{ e }}}}
              {{% endif %}}
          - type: horizontal-stack
            cards:""")
        w(bouton("Relire", "mdi:refresh", "noeud_commande", i, "GET", indent=14))
        w(bouton("État", "mdi:information", "noeud_commande", i, "STATUS", indent=14))
        w(bouton("Annuler", "mdi:cancel", "noeud_commande", i, "ANNULER", indent=14))
        w(bouton("Redémarrer", "mdi:restart", "noeud_commande", i, "REBOOT",
                 confirmation=f"Redémarrer {nom} à son prochain réveil ?", rouge=True, indent=14))
        w(f"""      - type: vertical-stack
        cards:""")
        if n in MAINTENANCE:
            w(cartes_maintenance(n, 10))
        w(f"""          - type: entities
            title: Réglages (envoyés au prochain réveil)
            entities:
              - entity: input_boolean.{i}_sleepa
                name: Deep sleep actif""")
        for k, lib, _, _ in PARAMS:
            w(f"""              - entity: input_number.{i}_{k}
                name: {lib}""")
        w(f"""              - entity: input_boolean.{i}_mute
                name: Mesures muettes""")
        for u, nom_c, k in capteurs_unitaires(n):
            w(f"""              - entity: input_number.{i}_{k}_force
                name: Forçage {LIBELLES_UNITES[u]}
              - entity: input_number.{i}_{k}_alerte
                name: Délai d'alerte {LIBELLES_UNITES[u]} (min, 0 = au plus tôt)""")
        w(f"""          - type: button
            name: Enregistrer
            icon: mdi:content-save
            tap_action:
              action: perform-action
              perform_action: script.noeud_enregistrer
              data:
                capteur: {i}
            # Grisé et non cliquable tant qu'aucune config n'a été reçue du nœud (le script refuse aussi)
            card_mod:
              style: |
                ha-card {{
                  height: 60px !important;
                  {{% if states('sensor.{i}_config') in ['unknown', 'unavailable'] %}}
                  opacity: 0.4;
                  pointer-events: none;
                  {{% endif %}}
                }}
          - type: entities
            title: Commande libre
            entities:
              - entity: input_text.{i}_commande
                name: Commande
          - type: horizontal-stack
            cards:""")
        w(bouton("Envoyer", "mdi:send", "noeud_commande_libre", i, indent=14))
        w(bouton("Nettoyer retenu", "mdi:broom", "noeud_nettoyer_retenu", i,
                 confirmation=f"Effacer le message retenu sur home/conf{i}/command ?", indent=14))
        w("")
        o[debut:] = [fond_cartes("\n".join(o[debut:]), FONDS_NOEUDS[rang % len(FONDS_NOEUDS)])]
    # Actionneurs (NoeudChauffageSdb) : une section avec leur carte de diagnostic (22/11, déplacée de la vue Actionneurs)
    for rang, n in enumerate(ACTIONNEURS, start=len(CAPTEURS)):
        corps = [l for l in carte_actionneur(n).split("\n") if not l.startswith("#")]
        corps = [("        " + l) if l else l for l in corps]
        corps[0] = "      - " + corps[0].lstrip()
        w(f"  # ======================= {n.get('titre', n['nom'])} (actionneur) =======================\n"
          "  - type: grid\n    cards:\n" + fond_cartes("\n".join(corps), FONDS_NOEUDS[rang % len(FONDS_NOEUDS)]))
    w("""  # ======================= Aide =======================
  - type: grid
    cards:
      - type: markdown
        title: Commandes d'un nœud capteur
        content: |
          Casse indifférente, durées en secondes. Une commande part au **prochain réveil** du nœud
          (LoRa : file d'attente du relais ; Wi-Fi : message retenu, effacé dès que le nœud l'a reçu) ;
          une seule à la fois : annuler d'abord pour en changer.

          | Commande | Effet |
          |---|---|
          | `GET` | Relit la configuration |
          | `SET cle:valeur ...` | Modifie des paramètres : `sleepA` 0/1, `sleepI` `sleepS` `sleepM` `sleepL` (1 à 86400), `wakeI` (1 à 3600), `mute` 0/1 |
          | `SET jn_sbas 15 jn_shaut 25` | Détecteur jour / nuit (ThCave) : `jn_sbas` seuil bas jour → nuit, `jn_shaut` seuil haut nuit → jour (0 à 100 %, bas < haut), `jn_ecl` remonter l'éclairement 0/1, `jn_inter` intervalle de mesure (1 à 3600 s) |
          | `SET mfv_revmin 300 mfv_ack 1` | Flotteur (ThRemise, Capteur 3.1) : `mfv_rev` réveil par le flotteur 0/1, `mfv_revmin` anti-rafale (0 à 86400 s), `mfv_ack` confirmation par le contrôleur 0/1, `mfv_ackn` nombre d'envois sans confirmation avant de dormir (1 à 10) |
          | `SET thhum_force 3600 thhum_alerte 180` | Forçage d'un capteur (envoi même sans changement, 60 à 86400 s) et délai d'alerte, en **minutes** (0 à 10080, 0 = au plus tôt ; Capteur 4.4) ; aussi dans les Réglages : `thhum_` thermomètre, `bat_` batterie, `mfv_` flotteur, `jn_` jour / nuit, `rgb_` voyant chaudière. Le CYD signale le capteur au-delà (mail) |
          | `MUTE ON` / `MUTE OFF` | Mesures muettes : plus aucune mesure émise (réponses aux commandes, REVEIL, DEEPSLEEP ON et ALIVE inchangés), enregistré dans le nœud ; en LoRa, une trame « MUET » remplace les mesures (le relais peut ainsi encore lui envoyer ses commandes) |
          | `SLEEP ENABLE` / `SLEEP DISABLE` | Active / désactive le deep sleep |
          | `SLEEP n` | Intervalle = n s, et active le deep sleep |
          | `SLEEPS` / `SLEEPM` / `SLEEPL` | Applique la durée courte / moyenne / longue |
          | `SLEEPS n` (idem M, L) | Règle la durée courte (moyenne, longue) sans l'appliquer |
          | `WDOG ENABLE` / `WDOG DISABLE` / `WDOG s` | Watchdog ALIVE (ignoré en deep sleep) |
          | `STATUS` | Rapport d'état (bouton État) |
          | `REBOOT` | Redémarre le nœud |
          | `ANNULER` | Vide la commande en attente (LoRa : traitée par le relais ; Wi-Fi : efface le message retenu) |

          **Après un flash** : cliquer d'abord sur « Relire », pour que HA connaisse la config du nouveau firmware
          (sinon Enregistrer ignore les réglages que l'ancienne config ne contenait pas, comme « Mesures muettes »).

          **Maintenance** (nœuds Wi-Fi à sommeil ThChRDC, ThCh1er, ThSdb : Capteur 4.9 ; nœuds LoRa ThRemise, ThCave :
          Capteur 5.0) : interrupteur Maintenance (durée de 5 à 120 min). Au prochain réveil (⏳), le nœud reste éveillé
          jusqu'à la fin (🔧), mesures et commandes inchangées, mise à jour par le réseau possible (profil `<nœud>_ota`),
          puis reprend son sommeil normal (redémarrage). Nœud LoRa : ordre `MAINTENANCE <min>` par la file du relais
          (refusé si une commande y attend), Wi-Fi de la maison obligatoire (répéteur près du nœud), durée comptée à
          partir de son entrée ; refus ou abandon (Wi-Fi absent au redémarrage…) affichés avec leur raison. Pas de mail
          « plus de nouvelles » pendant la maintenance ; à la fin, mail si un capteur est toujours en retard. La
          commande `OTA` n'existe plus (remplacée par la maintenance).
          Nœuds alimentés par une prise du CYD principal (PrGuirlande, NoeudChauffageSdb ; Home-Assist 4.4, Capteur 5.1) :
          le CYD ferme la prise (la guirlande s'allume ; le chauffage SdB reste éteint, refusé s'il est en marche),
          refuse les commandes de l'appareil (bouton « MAINT. »), publie l'état, puis remet la guirlande comme avant ou
          coupe la prise du chauffage.

          **Nettoyer retenu** : efface le message retenu du topic `home/conf<nœud>/command` (commande restée en
          retenu, ancien testament « offline »…). Sans effet sur la file du relais.

          L'automatisation « Cuve - SLEEP et ACK flotteur » n'envoie pas son SLEEP quand une commande attend.

          Page du relais (réseau local) : [Capteurs LoRa](http://{{ states('input_text.ip_relaislora') }}/capteurs)
      - type: markdown
        title: Timings et mails « plus de nouvelles »
        content: |
          **1. Sommeil** — un nœud sur piles dort, se réveille, mesure, envoie, se rendort.
          - `sleepI` : intervalle standard (ex. 900 s = 15 min).
          - `sleepS` / `sleepM` / `sleepL` : durées courte / moyenne / longue (ex. 120 / 300 / 600 s), appliquées
            **temporairement** par les commandes SLEEPS / SLEEPM / SLEEPL ; SLEEPI ramène à `sleepI`.
          - `sleepC` (lecture seule) : durée **en cours**, affichée « 💤 Sommeil en cours ».
          - Qui change le sommeil tout seul : ThCh1er selon l'écart à la consigne du thermostat Chaudière RDC
            (`packages/thermostat_sommeil.yaml` : arrêt → SLEEPI ; écart ≤ 1 °C → SLEEPS ; ≤ 2 °C → SLEEPM ;
            au-delà → SLEEPL) ; ThSdb de même (`packages/thsdb_sommeil.yaml`).

          **2. Envoi d'une mesure** — à chaque réveil le nœud mesure, mais n'envoie que si :
          - la valeur a **changé** (d'au moins 0,2 °C, 5 % d'humidité ou 0,05 V pour la batterie), ou
          - le **forçage** est échu (`<capteur>_force`, ex. 3600 s) : envoi même sans changement, au premier réveil
            qui suit l'échéance.

          Le thermomètre change souvent : il envoie à presque chaque réveil. La **batterie** ne change presque
          jamais : elle n'envoie **qu'au forçage**, donc une seule trame par heure.

          **3. Délai d'alerte** (`<capteur>_alerte`, Réglages, en **minutes**, Capteur 4.4) — saisi par capteur, joint
          par le nœud à chaque mesure (`alerte:<s>`), surveillé par le CYD principal, qui publie `home/alerte/<capteur>` ;
          HA envoie alors le mail.

          Le nœud ne peut pas annoncer moins que son **minimum** : s'il est plus court, le délai saisi est relevé.
          **0 = au plus tôt** (le minimum).

          > minimum = nombre de réveils pour couvrir le forçage × (sommeil + 10 s) + 60 s

          | Sommeil en cours | Minimum (forçage 3600 s) |
          |---|---|
          | 120 s (SLEEPS) | 30 × 130 + 60 = 3960 s = **1 h 06** |
          | 300 s (SLEEPM) | 12 × 310 + 60 = 3780 s = **1 h 03** |
          | 600 s (SLEEPL) | 6 × 610 + 60 = 3720 s = **1 h 02** |
          | 900 s (SLEEPI) | 4 × 910 + 60 = 3700 s = **1 h 01 min 40** |
          | sans deep sleep | 3600 + 60 = 3660 s = **1 h 01** |

          Ex. délai 180 min : alerte à 3 h pile, quel que soit le sommeil en cours. Le délai affiché sous « Nouvelles
          des capteurs » est recalculé de la même façon d'après la dernière config.

          **4. Les mails**
          - « ⚠ X : aucune nouvelle depuis le *J à H* » : *H* = heure du **dernier message reçu** de X ; le mail
            part à *H* + délai d'alerte (ex. dernière trame 22:14, sommeil 120 s → mail à 23:20).
          - « ✅ X : de nouveau des nouvelles (*J à H*) » : *H* = heure du message qui a mis fin au silence.

          **5. Réglage** (Capteur/doc/Réglages des nœuds, 21/11/2026) : **180 min** partout (une ou deux trames
          forcées perdues sans mail), sauf les capteurs critiques à **0** (au plus tôt, vers 1 h) : flotteur de
          ThRemise et voyant de la chaudière (ThSdb). Au plus tôt, une seule trame forcée perdue suffit à déclencher
          l'alerte.
""")
    return "\n".join(o)


# ============================================================ CARTE D'UN ACTIONNEUR
# Carte (vertical-stack) à coller dans la vue de l'actionneur : complète ce qui y est déjà (présence, RSSI, bouton)
def carte_actionneur(n):
    i, nom, titre = n["id"], n["nom"], n.get("titre", n["nom"])
    o = []
    w = o.append
    w(f"""# Carte « {titre} » pour le tableau Accueil → vue Actionneurs (https://ha.jbil.org/dashboard-accueil/lumieres)
# Généré par genere_noeuds.py (entités et scripts : packages/noeuds_capteurs.yaml).
# Installation : vue Actionneurs → ✏️ → « + Ajouter une carte » dans la section du chauffage → « Manuel » → coller → Enregistrer.
type: vertical-stack
cards:
  # Titre porté par la carte entities : une carte heading en tête de pile était recouverte par la suivante
  - type: entities
    title: {titre}
    icon: mdi:remote
    entities:
      - entity: sensor.{i}_derniere_trame
        name: Dernière trame
        format: relative
      - entity: sensor.{i}_commande_en_attente
        name: Commande en attente
      - entity: sensor.{i}_version
        name: Firmware
      - type: attribute
        entity: sensor.{i}_version
        attribute: compilation
        name: Compilé le
  - type: markdown
    content: |
      {{% set ip = states('{n['ip']}') %}}
      {{% if ip not in ['unknown', 'unavailable', ''] %}}
      **{nom}** : [page Web](http://{{{{ ip }}}}/) · [journal](http://{{{{ ip }}}}/logs) ({{{{ ip }}}})

      {{% endif %}}
      {{% set r = states('sensor.{i}_rapport') %}}
      {{% if r not in ['unknown', 'unavailable'] %}}
      **État** (reçu {{{{ relative_time(as_datetime(state_attr('sensor.{i}_rapport', 'recu'))) }}}}) :

      {{{{ r | replace(' | ', '  \\n') }}}}
      {{% else %}}
      *Pas encore de réponse au bouton État (le nœud n'est joignable que chauffage en marche).*
      {{% endif %}}
  - type: horizontal-stack
    cards:""")
    w(bouton("État", "mdi:information", "noeud_commande", i, "STATUS", indent=6))
    w(bouton("Annuler", "mdi:cancel", "noeud_commande", i, "ANNULER", indent=6))
    w(bouton("Redémarrer", "mdi:restart", "noeud_commande", i, "REBOOT",
             confirmation=f"Redémarrer le {titre} (seulement s'il est sous tension) ?", rouge=True, indent=6))
    if n in MAINTENANCE:
        w(cartes_maintenance(n, 2))
    w(f"""  - type: entities
    entities:
      - entity: input_text.{i}_commande
        name: Commande libre
  - type: horizontal-stack
    cards:""")
    w(bouton("Envoyer", "mdi:send", "noeud_commande_libre", i, indent=6))
    w(bouton("Nettoyer retenu", "mdi:broom", "noeud_nettoyer_retenu", i,
             confirmation=f"Effacer le message retenu sur home/conf{i}/command ?", indent=6))
    w("")
    return "\n".join(o)


# ============================================================ VUE ACCUEIL → ACTIONNEURS
# Vue complète = celle de l'export .storage/lovelace.dashboard_accueil (à rafraîchir depuis HA avant de régénérer si la
# vue a été modifiée dans HA) + la carte de chaque actionneur, placée juste après la pile des boutons (remplacée si présente).
EXPORT_ACCUEIL = os.path.join(HA, ".storage", "lovelace.dashboard_accueil")
VUE_ACTIONNEURS = "lumieres"
# Modèle d'un appareil 433 MHz du CYD (écrit pour la lumière de la cave : switch.lumiere_cave / switch.lumiere_cave_enable
# de configuration.yaml), même présentation que le projecteur : cadenas (ENABLE / DISABLE) + bouton (ON / OFF)
LUMIERE_CAVE_ENTITE = "switch.lumiere_cave"
CARTE_APPAREIL_433 = """
type: horizontal-stack
cards:
  - type: custom:button-card
    entity: switch.lumiere_cave_enable
    name: ''
    show_name: false
    tap_action:
      action: toggle
    icon: |
      [[[return states['switch.lumiere_cave_enable'].state === 'on' ? 'mdi:lock-open' : 'mdi:lock']]]
    styles:
      card:
        - height: 60px
        - width: 60px
        - background: |
            [[[return states['switch.lumiere_cave_enable'].state === 'on' ? 'rgba(0,200,0,0.2)' : 'rgba(200,0,0,0.2)']]]
      icon:
        - color: |
            [[[return states['switch.lumiere_cave_enable'].state === 'on' ? 'green' : 'red']]]
  - type: custom:button-card
    entity: switch.lumiere_cave
    name: Lumière cave
    tap_action:
      action: toggle
    icon: mdi:lightbulb
    styles:
      card:
        - height: 60px
        - background: |
            [[[return states['switch.lumiere_cave'].state === 'on' ? 'rgba(0,200,0,0.2)' : 'rgba(200,0,0,0.2)']]]
      icon:
        - color: |
            [[[return states['switch.lumiere_cave'].state === 'on' ? 'green' : 'red']]]
"""
# Bouton du chauffage de la chambre du rez-de-chaussée (switch.chauffage_rdc / switch.chauffage_rdc_enable de
# configuration.yaml) : le modèle, couleur du bouton = état de l'interrupteur (dernière commande)
CHAUFFAGE_RDC_ENTITE = "switch.chauffage_rdc"
CARTE_CHAUFFAGE_RDC = CARTE_APPAREIL_433.replace("switch.lumiere_cave", CHAUFFAGE_RDC_ENTITE) \
    .replace("name: Lumière cave", "name: Chauffage RdC").replace("icon: mdi:lightbulb", "icon: mdi:radiator")
# Lumière de la cave : la prise n'a pas de retour (switch.lumiere_cave = dernière commande, peut être fausse) ; couleur
# du bouton = état MESURÉ par ThCave (sensor.jncave_etat), comme sa pastille sur le CYD : Jour = vert, Nuit = rouge,
# sinon gris. Le cadenas et l'action (bascule de switch.lumiere_cave) sont inchangés.
_JN = "(states['sensor.jncave_etat'] ? states['sensor.jncave_etat'].state : '')"
CARTE_LUMIERE_CAVE = CARTE_APPAREIL_433 \
    .replace("[[[return states['switch.lumiere_cave'].state === 'on' ? 'rgba(0,200,0,0.2)' : 'rgba(200,0,0,0.2)']]]",
             "[[[const e = " + _JN + "; return e === 'Jour' ? 'rgba(0,200,0,0.2)' : e === 'Nuit' ? 'rgba(200,0,0,0.2)' : 'rgba(128,128,128,0.2)']]]") \
    .replace("[[[return states['switch.lumiere_cave'].state === 'on' ? 'green' : 'red']]]",
             "[[[const e = " + _JN + "; return e === 'Jour' ? 'green' : e === 'Nuit' ? 'red' : 'grey']]]")
assert CARTE_LUMIERE_CAVE.count("sensor.jncave_etat") == 4 and "states['switch.lumiere_cave'].state" not in CARTE_LUMIERE_CAVE
# Indicateur jour / nuit de la cave (sensor.jncave_etat / sensor.jncave_eclairement de configuration.yaml), juste
# au-dessus du bouton de la lumière cave : même présentation que l'indicateur « C3 » au-dessus du chauffage SdB
JOUR_NUIT_CAVE_ENTITE = "sensor.jncave_etat"
CARTE_JOUR_NUIT_CAVE = """
type: custom:button-card
entity: sensor.jncave_etat
show_icon: false
show_name: false
show_state: false
show_label: true
tap_action:
  action: none
hold_action:
  action: more-info
label: |
  [[[
    const e = states['sensor.jncave_eclairement'];
    const v = e ? parseFloat(e.state) : NaN;
    if (entity && (entity.state === 'Jour' || entity.state === 'Nuit'))
      return isNaN(v) ? `Cave · ${entity.state}` : `Cave · ${entity.state} · ${v} %`;
    return 'Cave · —';
  ]]]
styles:
  card:
    - height: 40px
    - background: |
        [[[
          if (entity && entity.state === 'Jour') return 'rgba(255,200,0,0.2)';
          if (entity && entity.state === 'Nuit') return 'rgba(0,0,150,0.25)';
          return 'rgba(128,128,128,0.2)';
        ]]]
  label:
    - font-size: 15px
    - font-weight: 600
    - color: |
        [[[
          if (entity && entity.state === 'Jour') return 'darkorange';
          if (entity && entity.state === 'Nuit') return 'royalblue';
          return 'grey';
        ]]]
"""

# Prise Eve du poêle RDC : son bouton est dans la vue « Poêle » (vue-poele.yaml, 02/12/2026), plus dans Actionneurs ;
# retiré d'ici si un export de la vue le contient encore
POELE_PRISE_ENTITE = "switch.eve_energy_20ebo8301"


# Bloc Chaudière en tête de la vue Actionneurs : titre « Chaudière », carte ThSdb (capteur de la DEL : éveillé / endormi,
# réveil ou endormissement estimé, boutons Réveiller / Endormir, délai — packages/thsdb_sommeil.yaml), boutons de la chaudière
# (cadenas + marche / arrêt, tirés de la 1re pile de l'export), puis titre « Autres actionneurs ».
# La carte ThSdb est reprise telle quelle de vue-chaudiere.yaml (source unique), ligne du délai comprise.
VUE_CHAUDIERE = os.path.join(HA, "vue-chaudiere.yaml")
THSDB_EVEILLE = "binary_sensor.thsdb_eveille"
TITRE_CHAUDIERE = {"type": "heading", "heading": "Chaudière", "heading_style": "title", "icon": "mdi:fire"}
TITRE_AUTRES = {"type": "heading", "heading": "Autres actionneurs", "heading_style": "title", "icon": "mdi:toggle-switch"}


def defait_bloc_chaudiere(cartes):
    """Vue réexportée après installation : retire les titres et la pile Chaudière, et remet les boutons de la chaudière
    en tête de la 1re pile (état de l'export d'origine). À appeler AVANT toute insertion par position."""
    titres = (TITRE_CHAUDIERE["heading"], TITRE_AUTRES["heading"])
    pile_chaudiere = next((c for c in cartes if c.get("type") == "vertical-stack" and c.get("cards")
                           and c["cards"][0].get("entity") == THSDB_EVEILLE), None)
    cartes[:] = [c for c in cartes if c is not pile_chaudiere
                 and not (c.get("type") == "heading" and c.get("heading") in titres)]
    if pile_chaudiere is not None:
        cartes[0]["cards"].insert(0, pile_chaudiere["cards"][-1])


def bloc_chaudiere(cartes):
    """Ajoute le bloc Chaudière en tête (après defait_bloc_chaudiere : l'export est ramené à son état d'origine)."""
    import json
    import yaml
    # Boutons de la chaudière : la carte de la 1re pile qui pilote switch.chaudiere
    pile = cartes[0]["cards"]
    k = next(k for k, c in enumerate(pile) if '"switch.chaudiere"' in json.dumps(c))
    boutons = pile.pop(k)
    # Carte ThSdb de la vue Chaudière (état, boutons Réveiller / Endormir, délai), suivie des boutons de la chaudière
    vue = yaml.safe_load(open(VUE_CHAUDIERE, encoding="utf-8"))
    thsdb = next(c for c in json_cartes(vue) if c.get("type") == "vertical-stack" and c.get("cards")
                 and c["cards"][0].get("entity") == THSDB_EVEILLE)
    thsdb = {"type": "vertical-stack", "cards": thsdb["cards"] + [boutons]}
    cartes[:0] = [dict(TITRE_CHAUDIERE), thsdb, dict(TITRE_AUTRES)]


def json_cartes(vue):
    """Toutes les cartes de 1er niveau des sections d'une vue."""
    return [c for s in vue.get("sections", []) for c in s.get("cards", [])]


def vue_actionneurs():
    import json
    import yaml

    class Dumper(yaml.SafeDumper):
        pass

    # Chaînes sur plusieurs lignes (JavaScript des button-card, markdown) en bloc littéral, comme dans l'éditeur de HA
    Dumper.add_representer(str, lambda d, s: d.represent_scalar(
        "tag:yaml.org,2002:str", s, style="|" if "\n" in s else None))
    cfg = json.load(open(EXPORT_ACCUEIL, encoding="utf-8"))["data"]["config"]
    vue = next(v for v in cfg["views"] if v.get("path") == VUE_ACTIONNEURS)
    cartes = vue["sections"][0]["cards"]
    defait_bloc_chaudiere(cartes)
    # Carte « Programmes chauffage SDB » (liste fixe de switch.schedule_*, entités supprimées depuis) retirée le 19/11 ;
    # l'export peut être plus ancien : ne pas la remettre (doublon de la scheduler-card « Programmation chauffage SDB »)
    cartes[:] = [c for c in cartes if c.get("title") != "Programmes chauffage SDB"]
    for n in ACTIONNEURS:
        titre = n.get("titre", n["nom"])
        # 22/11 : la carte de l'actionneur (diagnostic du nœud) est dans la vue « Nœuds capteurs » ; retirée d'ici si
        # l'export la contient encore (titre porté par sa 1re carte : entities, ou heading dans l'ancienne version)
        cartes[:] = [c for c in cartes if not (c.get("type") == "vertical-stack" and c.get("cards")
                                              and titre in (c["cards"][0].get("title"), c["cards"][0].get("heading")))]
    # Lumière cave (prise 433 MHz du CYD) : cadenas + bouton comme le projecteur, tout en bas (peu utilisée) ;
    # remplacée si présente (couleur d'après la mesure jour / nuit), ajoutée sinon
    i = next((i for i, c in enumerate(cartes) if LUMIERE_CAVE_ENTITE in json.dumps(c)), None)
    if i is None:
        cartes.append(yaml.safe_load(CARTE_LUMIERE_CAVE))
    else:
        cartes[i] = yaml.safe_load(CARTE_LUMIERE_CAVE)
    # Jour / nuit de la cave : juste au-dessus de la lumière cave (remplacé si présent)
    cartes[:] = [c for c in cartes if c.get("entity") != JOUR_NUIT_CAVE_ENTITE]
    i = next(i for i, c in enumerate(cartes) if LUMIERE_CAVE_ENTITE in json.dumps(c))
    cartes.insert(i, yaml.safe_load(CARTE_JOUR_NUIT_CAVE))
    # Chauffage RdC (prise 433 MHz du CYD) : juste au-dessus du bloc de la cave (jour / nuit + lumière), ajouté s'il manque
    if not any(CHAUFFAGE_RDC_ENTITE in json.dumps(c) for c in cartes):
        cartes.insert(i, yaml.safe_load(CARTE_CHAUFFAGE_RDC))
    # Prise du poêle RDC : dans la vue Poêle (vue-poele.yaml), pas ici
    cartes[:] = [c for c in cartes if c.get("entity") != POELE_PRISE_ENTITE]
    sablier_appareils_verifies(cartes)
    bloc_chaudiere(cartes)
    entete = (f"# Vue « {vue.get('title')} » du tableau Accueil (https://ha.jbil.org/dashboard-accueil/{VUE_ACTIONNEURS})\n"
              "# Généré par genere_noeuds.py à partir de .storage/lovelace.dashboard_accueil + carte(s) des actionneurs.\n"
              "# Installation : tableau Accueil → ✏️ → vue Actionneurs → ⋮ → « Modifier en YAML » → remplacer par ce fichier.\n")
    return entete + yaml.dump(vue, Dumper=Dumper, allow_unicode=True, sort_keys=False, width=1000)


# ============================================================ VUE SYSTÈME → DIAGNOSTIC
# Vue complète = celle de l'export .storage/lovelace.dashboard_systeme (à rafraîchir depuis HA avant de régénérer si la
# vue a été modifiée dans HA) + section « Versions des firmwares » (remplacée si présente), en tête.
EXPORT_SYSTEME = os.path.join(HA, ".storage", "lovelace.dashboard_systeme")
VUE_DIAGNOSTIC = "diagnostic"
TITRE_VERSIONS = "Versions des firmwares"
# (entité, libellé, famille de firmware) : ⚠️ si la version est plus ancienne que la plus récente de sa famille
EQUIPEMENTS_VERSION = (
    [("sensor.cyd_version", "CYD principal", "Home-Assist"),
     ("sensor.cyd_aux_version", "CYD Aux", "Home-Assist"),
     ("sensor.cyd_aux2_version", "CYD Aux 2", "Home-Assist"),
     ("sensor.relaislora_version", "Relais LoRa", "Relais-Lora")]
    + [(f"sensor.{n['id']}_version", n.get("titre", n["nom"]), "Capteur") for n in NOEUDS if n.get("vue", True)])


def carte_versions():
    lignes = ",\n".join(f"    ('{e}', '{lib}', '{fam}')" for e, lib, fam in EQUIPEMENTS_VERSION)
    contenu = ("{%- set eq = [\n" + lignes + "\n] -%}\n"
               "{%- set ns = namespace(max={}) -%}\n"
               "{%- for e, lib, fam in eq -%}\n"
               "  {%- set v = states(e) -%}\n"
               "  {%- if v | regex_match('^[0-9]+(\\.[0-9]+)*$') -%}\n"
               "    {%- set t = v.split('.') | map('int') | list -%}\n"
               "    {%- if fam not in ns.max or t > ns.max[fam] -%}{%- set ns.max = dict(ns.max, **{fam: t}) -%}{%- endif -%}\n"
               "  {%- endif -%}\n"
               "{%- endfor -%}\n"
               "| Équipement | Firmware | Version | Compilée le | Reçue |\n"
               "|:--|:--|:--:|:--:|:--|\n"
               "{%- for e, lib, fam in eq %}\n"
               "{%- set v = states(e) %}\n"
               "{%- set connue = v | regex_match('^[0-9]+(\\.[0-9]+)*$') %}\n"
               "{%- set r = state_attr(e, 'recu') %}\n"
               "| {{ lib }} | {{ fam }} | "
               "{% if not connue %}—{% elif (v.split('.') | map('int') | list) < ns.max[fam] %}⚠️ **{{ v }}**{% else %}{{ v }}{% endif %} | "
               "{{ state_attr(e, 'compilation') or '—' }} | "
               "{{ relative_time(as_datetime(r)) if r else 'jamais' }} |\n"
               "{%- endfor %}\n\n"
               "⚠️ : plus ancienne que la version la plus récente du même firmware. "
               "Envoyée au démarrage, et en réponse à GET (nœuds) ou STATUS (CYD, relais).\n")
    return {"type": "grid", "cards": [
        {"type": "heading", "heading": TITRE_VERSIONS, "heading_style": "title", "icon": "mdi:chip"},
        {"type": "markdown", "content": contenu, "grid_options": {"columns": "full"}}]}


TITRE_OTA = "Mises à jour du firmware"


def carte_ota():
    lignes = ",\n".join(f"    ('sensor.{top.lower()}_mise_a_jour_firmware', '{lib}')" for top, lib in APPAREILS_OTA)
    contenu = ("{%- set eq = [\n" + lignes + "\n] -%}\n"
               "| Appareil | Dernière étape | Détail | Quand |\n"
               "|:--|:--:|:--|:--|\n"
               "{%- for e, lib in eq %}\n"
               "{%- set s = states(e) %}\n"
               "| {{ lib }} | "
               "{{ {'OK': '✅ OK', 'ECHEC': '❌ ÉCHEC', 'RETOUR': '↩️ RETOUR', 'DEBUT': '⏳ début', "
               "'TRANSFERT': '⏳ transfert', 'ATTENTE': '🔧 en attente'}.get(s, '—') }} | "
               "{{ state_attr(e, 'message') or 'aucune mise à jour' }} | "
               "{{ relative_time(states[e].last_changed) if s not in ['unknown', 'unavailable'] else '—' }} |\n"
               "{%- endfor %}\n\n"
               "**Comment** : dans VS Code, profil `<appareil>_ota` puis flèche « Upload » (ou page `http://<IP>/update`, "
               "même mot de passe, secret.h). Notification à chaque étape, mail du résultat.\n\n"
               "- **Relais LoRa, CYD** : toujours joignables ; **NoeudChauffageSdb**, **PrGuirlande** : mode maintenance "
               "(le CYD principal alimente la prise sans allumer le chauffage), attendre 🔧 puis Upload.\n"
               "- **Nœud Wi-Fi** : éveillé (`sleepA:0`) ou **mode maintenance** (vue Nœuds capteurs : interrupteur Maintenance, "
               "attendre 🔧 au réveil du nœud, puis Upload ; sommeil normal rétabli à la fin).\n"
               "- **Nœud LoRa** (ThRemise .240, ThCave .241) : répéteur Wi-Fi à quelques mètres du nœud (pas collé), "
               "**mode maintenance** (interrupteur, ordre remis au réveil par le relais), attendre 🔧, puis Upload ; "
               "le nœud reste en maintenance après le redémarrage. OK environ 15 s après le redémarrage.\n")
    return {"type": "grid", "cards": [
        {"type": "heading", "heading": TITRE_OTA, "heading_style": "title", "icon": "mdi:update"},
        {"type": "markdown", "content": contenu, "grid_options": {"columns": "full"}}]}


def vue_diagnostic():
    import json
    import yaml

    class Dumper(yaml.SafeDumper):
        pass

    Dumper.add_representer(str, lambda d, s: d.represent_scalar(
        "tag:yaml.org,2002:str", s, style="|" if "\n" in s else None))
    cfg = json.load(open(EXPORT_SYSTEME, encoding="utf-8"))["data"]["config"]
    vue = next(v for v in cfg["views"] if v.get("path") == VUE_DIAGNOSTIC)
    vue.pop("cards", None)  # « cards: [] » ajouté par HA dans une vue en sections
    vue["sections"] = [s for s in vue["sections"]
                       if not (s.get("cards") and s["cards"][0].get("heading") in (TITRE_VERSIONS, TITRE_OTA))]
    vue["sections"].insert(0, carte_versions())
    vue["sections"].insert(1, carte_ota())
    entete = (f"# Vue « {vue.get('title')} » du tableau Système (https://ha.jbil.org/dashboard-systeme/{VUE_DIAGNOSTIC})\n"
              "# Généré par genere_noeuds.py à partir de .storage/lovelace.dashboard_systeme + section « Versions des firmwares »\n"
              "# (sensor.<id>_version : packages/noeuds_capteurs.yaml et packages/cyd.yaml).\n"
              "# Installation : tableau Système → ✏️ → vue Diagnostic → ⋮ → « Modifier en YAML » → remplacer par ce fichier.\n")
    return entete + yaml.dump(vue, Dumper=Dumper, allow_unicode=True, sort_keys=False, width=1000)


# ============================================================ VUE SYSTÈME → RELAIS LORA
def vue_relais():
    noms = ", ".join(f"'{n['id']}': '{n['nom']}'" for n in NOEUDS if n["mode"] == "lora")
    return """# Vue « Relais LoRa » du tableau Système (https://ha.jbil.org/dashboard-systeme/relais-lora)
# Généré par genere_noeuds.py (entités : packages/noeuds_capteurs.yaml ; IP : automatisation « Relais LoRa - Recevoir IP »).
# Installation : tableau Système → ✏️ → « + » (nouvelle vue) → ⋮ → « Modifier en YAML » → remplacer par ce fichier → Enregistrer.
type: sections
max_columns: 4
title: Relais LoRa
path: relais-lora
icon: mdi:router-wireless
show_icon_and_title: true
sections:
  - type: grid
    cards:
      - type: heading
        heading: Relais LoRa
        heading_style: title
        icon: mdi:router-wireless
      - type: markdown
        content: |
          {% set ip = states('input_text.ip_relaislora') %}
          {% if is_state('binary_sensor.relaislora_connexion', 'on') %}🟢 **Connecté**{% elif is_state('binary_sensor.relaislora_connexion', 'off') %}🔴 **Déconnecté**{% else %}⚪ **Inconnu**{% endif %} · IP **{{ ip }}**<br>
          Dernier signal : {% if has_value('sensor.relaislora_dernier_signal') %}il y a {{ relative_time(as_datetime(states('sensor.relaislora_dernier_signal'))) }}{% else %}aucun{% endif %}<br>
          {%- set v = states('sensor.relaislora_version') -%}
          Firmware : {% if v in ['unknown', 'unavailable'] %}*pas encore reçu*{% else %}**{{ v }}**, compilé le {{ state_attr('sensor.relaislora_version', 'compilation') }}{% endif %}

          [🌐 Page Web](http://{{ ip }}/) · [📡 Capteurs LoRa](http://{{ ip }}/capteurs) · [📜 Journal](http://{{ ip }}/logs)
      - type: button
        name: État
        icon: mdi:information
        tap_action:
          action: perform-action
          perform_action: mqtt.publish
          data:
            topic: home/confrelaislora/command
            payload: STATUS
        hold_action:
          action: none
        grid_options:
          columns: 6
          rows: 1
      - type: button
        name: Redémarrer
        icon: mdi:restart
        tap_action:
          action: perform-action
          perform_action: mqtt.publish
          data:
            topic: home/confrelaislora/command
            payload: REBOOT
          confirmation:
            text: Redémarrer le relais LoRa ? Les commandes en attente pour les nœuds LoRa seront perdues.
        hold_action:
          action: none
        grid_options:
          columns: 6
          rows: 1
        card_mod:
          style: |
            ha-card {
              background: rgba(200,0,0,0.2) !important;
            }
            ha-icon, ha-state-icon { color: red !important; }
  - type: grid
    cards:
      - type: heading
        heading: État (réponse au bouton État)
        heading_style: title
        icon: mdi:clipboard-text-outline
      - type: markdown
        content: |
          {%- set t = state_attr('sensor.relaislora_etat', 'texte') -%}
          {%- if not t -%}
          *Pas encore de réponse : bouton État.*
          {%- else -%}
          {%- set noms = {""" + noms + """} -%}
          {%- set lignes = t.split('\\n') -%}
          Reçu il y a {{ relative_time(as_datetime(states('sensor.relaislora_etat'))) }} (horloge du relais : {{ lignes[1] }})

          | | |
          |:--|:--|
          {%- for l in lignes[2:] if ' : ' in l and not l.startswith('home/') %}
          {%- set k = l.split(' : ', 1)[0] | trim %}
          {%- set v = l.split(' : ', 1)[1] | trim %}
          {%- if k == 'Uptime' %}{% set n = v | replace('s', '') | int(0) %}{% set v = (n // 86400) ~ ' j ' ~ ((n % 86400) // 3600) ~ ' h ' ~ ((n % 3600) // 60) ~ ' min' %}{% endif %}
          | {{ k }} | {{ v }} |
          {%- endfor %}

          **Files d'attente des nœuds LoRa**

          | Nœud | Dernière trame | En attente |
          |:--|:--|:--|
          {%- for l in lignes if l.startswith('home/') %}
          {%- set id = l.split(' : ', 1)[0] | replace('home/conf', '') | replace('/command', '') %}
          {%- set p = l.split(' : ', 1)[1].split(' — en attente : ') %}
          | {{ noms.get(id, id) }} | {{ p[0] | replace('dernière trame ', '') }} | {{ p[1] if p | count > 1 else 'aucune' }} |
          {%- endfor %}
          {%- endif %}
"""


def ecrit(chemin, texte):
    with open(chemin, "w", encoding="utf-8", newline="\r\n") as f:
        f.write(texte)
    print("écrit :", chemin)


ecrit(os.path.join(HA, "packages", "noeuds_capteurs.yaml"), paquet())
ecrit(os.path.join(HA, "vue-noeuds-capteurs.yaml"), vue())
ecrit(os.path.join(HA, "vue-actionneurs.yaml"), vue_actionneurs())
ecrit(os.path.join(HA, "vue-diagnostic.yaml"), vue_diagnostic())
ecrit(os.path.join(HA, "vue-relais-lora.yaml"), vue_relais())
