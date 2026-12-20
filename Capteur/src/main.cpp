#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <esp_task_wdt.h> // Chien de garde de loop()
#include "global.h"
#include "MyConfig.h"
#include "MyVersion.h"
#ifdef _WIFI_MODE_
#include "MyWifi.h"
#include "Diagnostic.h" // gDiag sert aussi au Wi-Fi, même sans MQTT (__DESACTIVE_ENVOI_MQTT__)
#ifndef __DESACTIVE_ENVOI_MQTT__
#include "MyMqtt.h"
#endif
#include "MyWebServer.h"
#endif
#ifdef _RCSWITCH_MODE_
#include "MyRCSwitch.h"
#include "MyCC1101.h"
#endif
#ifdef _LORA_P2P_MODE_
#include "MyLoraRxTx.h"
#endif
#ifdef CAPTEUR_DS18B20
#include "MyDS18B20.h"
#endif
#ifdef CAPTEUR_DHT20
#include "DHT20Sensor.h"
#endif
#ifdef FLOTTEUR_VERTICAL
#include "MyTor.h"
#endif
#ifdef CAPTEUR_RGB_TCS34725
#include <Wire.h>
#include <Adafruit_TCS34725.h>
#include "DetecteurRGB_TCS34725.h"
#endif

#ifdef CAPTEUR_BATTERIE
#include "MyBatterieAA.h"
#endif
#ifdef CAPTEUR_JOUR_NUIT
#include "MyJourNuit.h"
#endif
#ifdef CAPTEUR_MICRO_MAX4466
#include "MyMax4466.h"
#endif
#ifdef CAPTEUR_PRESENCE_RESEAU
#include "MyPresenceReseauElectrique.h"
#endif
#include "MyDateTime.h"
#include "MyOta.h"
#include "secret.h"   // OTA_MOT_DE_PASSE (exclu du dépôt ; modèle : secret.exemple.h)
#include <WebServer.h>




// === OBJETS GLOBAUX ===
CMyDateTime mDateTime;
CConfig config("Thermomètre ThCh1er", mDateTime);
#ifdef _WIFI_MODE_ 
CWifi mWifi[MAX_WIFI_NETS];
WiFiClient wifiClient;
#ifndef __DESACTIVE_ENVOI_MQTT__
CMqtt mqtt(wifiClient, config/*, mRmoteTH1*/);
#endif
#ifndef __DESACTIVE_ENVOI_MQTT__
MyWebServer webServer(config, mqtt, mWifi);
#else
MyWebServer webServer(config, mWifi);
#endif
#endif
#ifdef _RCSWITCH_MODE_
CCC1101 mCC1101;
CMyRCSwitch mRCSwitch(config);
#endif
#ifdef _LORA_P2P_MODE_
CMyLoraRxTx mLoraRxTx(config); //, radio);
#endif
#ifdef CAPTEUR_DS18B20
MyDS18B20 ds18b20(DS18B20_PIN, mDateTime);  
#endif
#ifdef CAPTEUR_DHT20
DHT20Sensor dht20(mDateTime);  
#endif
#ifdef CAPTEUR_BATTERIE
CBatterieAA mBatterie(BATTERIE_PIN, mDateTime);
#endif
#ifdef CAPTEUR_JOUR_NUIT
CJourNuit mJourNuit(JOUR_NUIT_PIN, JOUR_NUIT_ALIM_PIN, mDateTime);
#endif
#ifdef CAPTEUR_PRESENCE_RESEAU
CPresenceReseauElectrique mPresence(mDateTime);
#endif
#ifdef FLOTTEUR_VERTICAL
CTor mFlotteurVertical(mDateTime);  
#endif
#ifdef CAPTEUR_RGB_TCS34725
CDetecteurRGB_TCS34725 mCapteurRGB(mDateTime);
#endif
#ifdef CAPTEUR_MICRO_MAX4466
CMax4466 mMicro(mDateTime);
#endif
#ifdef ACTIONNEUR_IR
CActionneurIR mActionneurIR(mDateTime);
#endif



void print();
void printBoardInfo();

//-------------------------------------------------------------------------------------------
// Publication des MESURES des capteurs (commande MUTE ON/OFF, clé SET mute) : en mode muet, la mesure n'est
// pas émise mais elle est déclarée remontée (retour 0), sinon le capteur ne s'endormirait plus (mbMesureRemontee).
// Les réponses aux commandes, CONFIG, online, REVEIL, DEEPSLEEP ON et ALIVE ne passent pas par ici : jamais muets.
//-------------------------------------------------------------------------------------------
#ifdef _WIFI_MODE_
#ifndef __DESACTIVE_ENVOI_MQTT__
int publieMesureMqtt(const char* topic, const char* payload) {
  if (config.mbMute) {
    Serial.printf("[MUTE] Mesure non publiée (MQTT) : %s\n", payload);
    return 0;
  }
  return mqtt.publish(topic, payload);
}
#endif
#endif
#ifdef _LORA_P2P_MODE_
// LoRa : Relais-Lora n'envoie une commande en attente qu'après avoir reçu une trame du capteur (il le sait alors
// à l'écoute). Muet, le capteur émet donc à la place de ses mesures une trame de présence « <nom> MUET » sur son
// topic de config, au plus une par MUTE_INTERVALLE_PRESENCE_MS : sinon il ne pourrait plus recevoir MUTE OFF.
const unsigned long MUTE_INTERVALLE_PRESENCE_MS = 5000UL; // = FILE_CMD_NOUVEAU_REVEIL_MS du relais
int publieMesureLora(const char* payload) {
  if (config.mbMute) {
    static unsigned long ulDernierePresence = 0;
    static bool bPresenceEmise = false;
    Serial.printf("[MUTE] Mesure non émise (LoRa) : %s\n", payload);
    if (bPresenceEmise && millis() - ulDernierePresence < MUTE_INTERVALLE_PRESENCE_MS) return 0;
    String sPresence = config.topic_config_state + " " + config.nomEquipement + " MUET";
    int ret = mLoraRxTx.sendPacket(sPresence.c_str());
    if (ret == 0) {
      bPresenceEmise = true;
      ulDernierePresence = millis();
    }
    return ret;
  }
  return mLoraRxTx.sendPacket(payload);
}
#endif




//-------------------------------------------------------------------------------------------
//      Mise à jour du firmware à distance (Capteur 4.5, MyOta)
//-------------------------------------------------------------------------------------------
// Nœud Wi-Fi : PlatformIO (--upload-port <IP>) et page http://<IP>/update quand il est éveillé (sleepA:0 ou mode
// maintenance) ; étapes publiées, retenues, sur home/ota/<nom>. Nœud LoRa : en mode maintenance seulement (Wi-Fi de la
// maison, voir plus bas) ; étapes envoyées par LoRa au relais (trame « home/ota/<nom> … »).
// 5.0 : commande OTA et point d'accès de secours « <nom>-MAJ » supprimés (remplacés par le mode maintenance).
#if defined(_LORA_P2P_MODE_) && !defined(_WIFI_MODE_)
// 5.5 : la maintenance LoRa sert aussi la page de configuration (réglages du nœud et des capteurs, calibre des piles...)
// et le journal, comme un nœud Wi-Fi : un seul serveur sur le port 80, /update ajouté à celui de la page
static MyWebServer* spServeurOta = nullptr;   // Serveur Web : page de configuration + /update (nœud LoRa en maintenance)

// Page de configuration, /update et ArduinoOTA, sur le Wi-Fi de la maison
static void demarreServeurOta() {
  if (spServeurOta != nullptr) return;
  spServeurOta = new MyWebServer(config);
  spServeurOta->setup();
  gOta.ajoutePagesWeb(spServeurOta->serveur());
  gOta.demarreArduinoOta();
}
#endif

//-------------------------------------------------------------------------------------------
//      Mode maintenance (Capteur 4.9, nœuds Wi-Fi ; voir global.h)
//-------------------------------------------------------------------------------------------
#if defined(_WIFI_MODE_) && !defined(__DESACTIVE_ENVOI_MQTT__)
static bool sbEnMaintenance = false;   // Maintenance en cours
static String ssSortieMaintenance;    // Sortie demandée (raison) : faite par loop(), pas dans le callback MQTT

static void publieEtatMaintenance(const String& sEtat) {
  Serial.println("Maintenance : " + sEtat);
  #ifdef NOEUD_A_PRISE
  // Nœud alimenté par une prise commandée (5.1, 5.2) : l'état est publié par le CYD principal, pas par le nœud
  return;
  #endif
  mqtt.publish(config.topic_maintenance_etat.c_str(), sEtat.c_str(), true);
}

// Sortie : état INACTIVE (remis au broker avant de couper : écho de powerDown()), puis redémarrage, qui rétablit le
// sommeil normal ; le message retenu relu au redémarrage (OFF) est ignoré.
// Appelée par loop() seulement : powerDown() fait tourner le client MQTT, à éviter dans son propre callback.
static void sortMaintenance(const String& sPourquoi) {
  #ifdef NOEUD_A_PRISE
  // Nœud alimenté par une prise commandée (5.1, 5.2) : pas de redémarrage (chauffage SdB : il vaudrait demande de
  // marche ; présence : inutile) ; neutralisation levée, le CYD remet la prise comme il faut
  Serial.println("Maintenance : fin (" + sPourquoi + "), fonctionnement normal rétabli");
  sbEnMaintenance = false;
  ssSortieMaintenance = "";
  config.mbMaintenance = false;
  return;
  #endif
  Serial.println("Maintenance : fin (" + sPourquoi + "), redémarrage");
  publieEtatMaintenance("INACTIVE");
  mqtt.powerDown();
  delay(200);
  ESP.restart();
}

// Message retenu de HA sur topic_maintenance : « ON » ou « OFF » (5.4 : plus d'heure de fin, la maintenance dure
// jusqu'à l'OFF demandé par l'utilisateur ; l'heure après « ON », envoyée par HA avant la 5.4, est ignorée)
static void traiteMaintenance(const String& sMessage) {
  String s = sMessage; s.trim();
  String sMaj = s; sMaj.toUpperCase();
  if (sMaj.startsWith("OFF")) {
    if (sbEnMaintenance) ssSortieMaintenance = "OFF reçu";
    return;
  }
  if (!sMaj.startsWith("ON")) {
    Serial.println("Maintenance : message ignoré : " + s);
    return;
  }
  sbEnMaintenance = true;
  config.mbMaintenance = true;
  publieEtatMaintenance("ACTIVE, http://" + WiFi.localIP().toString() + "/update");
}

// Appelée par loop() : sortie demandée (OFF)
static void suitMaintenance() {
  if (sbEnMaintenance && ssSortieMaintenance.length() > 0) sortMaintenance(ssSortieMaintenance);
}
#endif

//-------------------------------------------------------------------------------------------
//      Mode maintenance (Capteur 5.0, nœuds LoRa ; voir global.h)
//-------------------------------------------------------------------------------------------
// Étapes : connexion au Wi-Fi de la maison → heure NTP → maintenance active (serveur /update, ArduinoOTA). Non bloquant
// (suitMaintenanceLora() dans loop) : le nœud doit accuser la commande par LoRa et garder ses mesures.
#if defined(_LORA_P2P_MODE_) && !defined(_WIFI_MODE_)
#include <Preferences.h>
enum EtapeMaintenanceLora { MNT_AUCUNE, MNT_WIFI, MNT_NTP, MNT_ACTIVE };
static EtapeMaintenanceLora seEtapeMnt = MNT_AUCUNE;
static bool sbRepriseMnt = false;            // Reprise au démarrage (marque trouvée en NVS), sinon entrée par commande
static unsigned long sulDebutEtapeMnt = 0;   // millis() du début de l'étape Wi-Fi ou NTP
static unsigned long sulDernierePresenceMnt = 0;
static String ssSortieMnt;                   // Sortie demandée (MAINTENANCE OFF) : faite par loop()
static const char* NVS_MAINTENANCE = "maintenance";

// 5.4 : marque « maintenance en cours » en NVS (gardée par un téléversement ou une coupure : reprise au démarrage) ;
// plus d'heure de fin (« fin » des versions 5.0 à 5.3 : lue comme une marque, puis effacée)
static void enregistreMarqueMnt(bool b) {
  Preferences p;
  p.begin(NVS_MAINTENANCE, false);
  p.putBool("active", b);
  p.remove("fin");
  p.end();
}

static bool lisMarqueMnt() {
  Preferences p;
  p.begin(NVS_MAINTENANCE, true);
  bool b = p.getBool("active", false) || p.getULong64("fin", 0) != 0;
  p.end();
  return b;
}

static void effaceMarqueMnt() { if (lisMarqueMnt()) enregistreMarqueMnt(false); }

// État envoyé par LoRa, publié par le relais sur home/conf<x>/maintenance/etat
static void annonceMnt(const String& sEtat) {
  Serial.println("Maintenance : " + sEtat);
  mLoraRxTx.sendPacket((config.topic_maintenance_etat + " " + sEtat).c_str());
}

static void annonceActiveMnt() {
  annonceMnt("ACTIVE, http://" + WiFi.localIP().toString() + "/update (Wi-Fi " + String(WiFi.RSSI()) + " dBm)");
}

// Wi-Fi de la maison, à l'adresse fixe du profil ; non bloquant
static void connecteWifiMaisonMnt() {
  WiFi.mode(WIFI_STA);
  // 4.7 : balayage de tous les canaux puis point d'accès le plus fort (répéteur près du nœud plutôt que la box lointaine ;
  // par défaut WIFI_FAST_SCAN prend le premier point d'accès trouvé portant le bon nom)
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  #ifdef OTA_IP_FIXE
  IPAddress ip, passerelle, masque(255, 255, 255, 0);
  ip.fromString(OTA_IP_FIXE);
  passerelle.fromString(OTA_PASSERELLE);
  WiFi.config(ip, passerelle, masque, passerelle);
  #endif
  WiFi.begin(FORCE_WIFI_SSID, FORCE_WIFI_PASSWD);
  sulDebutEtapeMnt = millis();
  seEtapeMnt = MNT_WIFI;
}

// Échec de l'entrée (refus) ou de la reprise au démarrage (abandon) : raison annoncée, Wi-Fi coupé, sommeil normal
static void echecMnt(const String& sRaison) {
  annonceMnt(sbRepriseMnt ? "INACTIVE abandon : " + sRaison : "REFUSEE " + sRaison);
  effaceMarqueMnt();
  seEtapeMnt = MNT_AUCUNE;
  config.mbMaintenance = false;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

// Sortie (MAINTENANCE OFF) : NVS effacée, INACTIVE émis (fin d'émission attendue), puis redémarrage
static void sortieMnt(const String& sPourquoi) {
  Serial.println("Maintenance : fin (" + sPourquoi + "), redémarrage");
  effaceMarqueMnt();
  annonceMnt("INACTIVE");
  unsigned long ulDebut = millis();
  while (mLoraRxTx.emissionEnCours() && millis() - ulDebut < 3000) delay(10);
  // 5.4 : nouveau firmware validé avant de redémarrer. Une sortie moins de OTA_ANNONCE_OK_LORA_MS après le démarrage
  // d'un firmware téléversé redémarrait avant sa validation : retour à l'ancien (ThCave, 22/11/2026 12:33)
  if (!gOta.estConfirme() && mLoraRxTx.nbEmissions() > 0) gOta.confirme();
  delay(200);
  ESP.restart();
}

// Commande « MAINTENANCE ON » / « MAINTENANCE OFF » (CConfig::handleMqttCommand, argument en majuscules).
// 5.4 : plus de durée, la maintenance dure jusqu'à MAINTENANCE OFF ; « MAINTENANCE <min> » (HA avant la 5.4) vaut ON.
static void traiteMaintenanceLora(const String& sArgument) {
  String sArg = sArgument; sArg.trim();
  if (sArg == "OFF") {
    if (seEtapeMnt != MNT_AUCUNE) ssSortieMnt = "MAINTENANCE OFF reçu";
    else Serial.println("Maintenance : OFF reçu hors maintenance, ignoré");
    return;
  }
  bool bNombre = sArg.length() > 0;
  for (char c : sArg) if (!isdigit(c)) bNombre = false;
  if (sArg != "ON" && !(bNombre && sArg.toInt() > 0)) {
    annonceMnt("REFUSEE attendu : MAINTENANCE ON ou MAINTENANCE OFF (reçu : " + sArg + ")");
    return;
  }
  if (seEtapeMnt == MNT_ACTIVE) { annonceActiveMnt(); return; }   // Déjà en maintenance : état rappelé
  if (seEtapeMnt != MNT_AUCUNE) return;   // Connexion déjà en cours (commande renvoyée par le relais)
  sbRepriseMnt = false;
  config.mbMaintenance = true;            // Plus de deep sleep pendant la connexion
  connecteWifiMaisonMnt();
}

// Démarrage : marque en NVS (maintenance en cours avant un téléversement ou une coupure) → reprise
static void repriseMaintenanceLora() {
  if (!lisMarqueMnt()) return;
  Serial.println("Maintenance : marque trouvée en NVS, reprise");
  sbRepriseMnt = true;
  config.mbMaintenance = true;
  connecteWifiMaisonMnt();
}

// Appelée par loop()
static void suitMaintenanceLora() {
  if (seEtapeMnt == MNT_AUCUNE) return;
  if (ssSortieMnt.length() > 0) { sortieMnt(ssSortieMnt); return; }
  if (seEtapeMnt == MNT_WIFI) {
    if (WiFi.status() == WL_CONNECTED) {
      // 5.4 : plus d'heure de fin, donc plus d'attente de l'heure NTP (étape MNT_NTP inutilisée)
      if (!sbRepriseMnt) enregistreMarqueMnt(true);
      demarreServeurOta();
      seEtapeMnt = MNT_ACTIVE;
      sulDernierePresenceMnt = millis();
      annonceActiveMnt();
    }
    else if (millis() - sulDebutEtapeMnt >= OTA_WIFI_ATTENTE_S * 1000UL)
      echecMnt("Wi-Fi de la maison introuvable en " + String(OTA_WIFI_ATTENTE_S) + " s" + (sbRepriseMnt ? " au redémarrage" : ""));
    return;
  }
  // MNT_ACTIVE
  if (spServeurOta != nullptr) spServeurOta->loop();
  if (millis() - sulDernierePresenceMnt >= MAINTENANCE_PRESENCE_LORA_S * 1000UL && !mLoraRxTx.emissionEnCours()) {
    sulDernierePresenceMnt = millis();
    mLoraRxTx.sendPacket((config.topic_config_state + " " + config.nomEquipement + " EVEIL").c_str());
  }
}
#endif

//-------------------------------------------------------------------------------------------
//      SETUP
//-------------------------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  gOta.debutDemarrage();   // Nouveau firmware à l'essai : retour au précédent sans connexion à temps
  unsigned long start = millis();
  while(!Serial && millis() - start < 5000); // Attend max 5 secondes (USB CDC : re-énumération après reboot)

  Serial.println("\n\n=== Démarrage de " + String(config.nomEquipement) + " (version " + versionComplete() + ") ===");

  randomSeed(esp_random());  // Initialisation aléatoire (esp_random = RNG matériel)
  printBoardInfo();  // affiche "Carte détectée : ESP32-C3 Super Mini" ou S3

  //--------------------------------------------------------------------------------------------
  // Neutralisation des broches des capteurs/actionneurs non utilisés
  //--------------------------------------------------------------------------------------------
  // But : un capteur/actionneur désactivé en commentant son #define dans global.h (ex :
  // CAPTEUR_DS18B20) ne doit pas rester "alimenté" via une broche flottante ou tirée par une
  // pull-up externe. On la repasse en INPUT_PULLDOWN (comme le fait déjà le nettoyage GPIO avant
  // deep-sleep dans MyConfig.cpp) plutôt qu'en OUTPUT/LOW : ça évite tout conflit si la broche
  // est en réalité câblée à autre chose, tout en la ramenant à un niveau bas défini.
  //
  // Certaines broches sont réutilisées d'une fonctionnalité à l'autre selon la config active
  // (ex : DS18B20_PIN et BATTERIE_PIN partagent la broche 2 quand CAPTEUR_DS18B20 est désactivé ;
  // LED_CAPTEUR_RGB_PIN et DEFAULT_TOR_PIN partagent la broche 1 sur ESP32-C3). On ne peut donc
  // pas neutraliser "la broche du capteur X" seulement parce que X est désactivé : il faut
  // vérifier qu'aucune fonctionnalité active ne la réclame. D'où l'approche par listes : on
  // recense les broches réellement utilisées (usedPins, dépend des #ifdef actifs) et on neutralise
  // toute broche candidate (candidatePins, toujours définie quelle que soit la config) qui n'y
  // figure pas.
  {
    // Broches réellement utilisées par les fonctionnalités actives.
    // Sentinelle 255 en fin de tableau : garantit un tableau non vide (donc valide en C++) même
    // si aucun capteur/actionneur n'est actif ; 255 n'est jamais une broche GPIO valide sur ces cartes.
    const uint8_t usedPins[] = {
      #ifdef CAPTEUR_DS18B20
      DS18B20_PIN,
      #endif
      #ifdef CAPTEUR_BATTERIE
      BATTERIE_PIN,
      #endif
      #ifdef FLOTTEUR_VERTICAL
      DEFAULT_TOR_PIN,
      #endif
      #ifdef CAPTEUR_JOUR_NUIT
      JOUR_NUIT_PIN, JOUR_NUIT_ALIM_PIN,
      #endif
      #if defined(CAPTEUR_DHT20) || defined(CAPTEUR_RGB_TCS34725)
      DEFAULT_SDA_PIN, DEFAULT_SCL_PIN, // bus I2C partagé entre DHT20 et le capteur RGB
      #endif
      #ifdef CAPTEUR_RGB_TCS34725
      CAPTEUR_RGB_TCS34725_INTERRUPT,
      #ifdef LED_CAPTEUR_RGB
      LED_CAPTEUR_RGB_PIN,
      #endif
      #endif
      #if IS_ESP32_C3 && defined(_RCSWITCH_MODE_)
      CC1101_GDO0, CC1101_CS, CC1101_MOSI, CC1101_MISO, CC1101_SCK, CC1101_POWER_GND_GPIO,
      #endif
      #ifdef CAPTEUR_MICRO_MAX4466
      CAPTEUR_MICRO_MAX4466_PIN, CAPTEUR_MICRO_MAX4466_LED_PIN,
      #endif
      #ifdef ACTIONNEUR_IR
      ACTIONNEUR_IR_PIN, ACTIONNEUR_IR_LED_PIN,
      #endif
      #if IS_ESP32_S3 && defined(_LORA_P2P_MODE_)
      LORA_MISO_PIN, LORA_SCK_PIN, LORA_MOSI_PIN, LORA_CS_PIN,
      LORA_DIO2_PIN, LORA_DIO1_PIN, LORA_RESET_PIN, LORA_BUSY_PIN,
      #endif
      255
    };

    // Toutes les broches candidates du montage (capteurs + actionneurs prévus sur cette carte),
    // utilisées ou non par la config active.
    const uint8_t candidatePins[] = {
      DS18B20_PIN, BATTERIE_PIN, DEFAULT_TOR_PIN,
      JOUR_NUIT_PIN, JOUR_NUIT_ALIM_PIN,
      DEFAULT_SDA_PIN, DEFAULT_SCL_PIN,
      CAPTEUR_RGB_TCS34725_INTERRUPT, LED_CAPTEUR_RGB_PIN,
      #if IS_ESP32_C3
      CC1101_GDO0, CC1101_CS, CC1101_MOSI, CC1101_MISO, CC1101_SCK, CC1101_POWER_GND_GPIO,
      CAPTEUR_MICRO_MAX4466_PIN,
      #endif
      #if IS_ESP32_S3
      LORA_MISO_PIN, LORA_SCK_PIN, LORA_MOSI_PIN, LORA_CS_PIN,
      LORA_DIO2_PIN, LORA_DIO1_PIN, LORA_RESET_PIN, LORA_BUSY_PIN,
      #endif
    };

    for (uint8_t candidate : candidatePins) {
      bool used = false;
      for (uint8_t u : usedPins) {
        if (u == candidate) { used = true; break; }
      }
      if (!used) {
        pinMode(candidate, INPUT_PULLDOWN);
      }
    }
  }

  #ifdef _RCSWITCH_MODE_
  pinMode(CC1101_POWER_GND_GPIO, OUTPUT);
  digitalWrite(CC1101_POWER_GND_GPIO, CC1101_ON);  // Allume le CC1101
  #endif

  #ifdef ACTIONNEUR_IR
  pinMode(ACTIONNEUR_IR_LED_PIN, OUTPUT);
  digitalWrite(ACTIONNEUR_IR_LED_PIN, LOW);  // LED IR éteinte au démarrage
  #endif
  #ifdef CAPTEUR_MICRO_MAX4466
  pinMode(CAPTEUR_MICRO_MAX4466_LED_PIN, OUTPUT);
  digitalWrite(CAPTEUR_MICRO_MAX4466_LED_PIN, LOW);  // LED bleue (son) éteinte au démarrage
  #endif
  
  
  config.setPrefixNVS("cfg_");

  #ifdef _LORA_P2P_MODE_
  #if IS_ESP32_S3
  // Lève le maintien de CS / RESET / RXEN posé avant le deep sleep (CConfig::enterDeepSleep()), sinon RadioLib ne peut plus les piloter
  gpio_hold_dis((gpio_num_t)LORA_CS_PIN);
  gpio_hold_dis((gpio_num_t)LORA_RESET_PIN);
  gpio_hold_dis((gpio_num_t)LORA_DIO2_PIN);
  #endif
  int ret = mLoraRxTx.setup();
  if (ret != 0) {
    Serial.println("Erreur init LoRa RX/TX : " + String(ret));
  }
  #endif


  #ifdef _LORA_P2P_MODE_
  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mLoraRxTx.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return mqtt.publish(topic, payload);
  });
  #endif
  #endif
  #endif // _LORA_P2P_MODE_

  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  config.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return mqtt.publish(topic, payload);
  });
  config.setMqttPowerDownCallback([]() { mqtt.powerDown(); }); // Déconnexion propre avant deep sleep
  #endif
  #endif
  Serial.printf("\n=== %s %s ===\n",config.nomEquipement.c_str(), versionComplete().c_str());

  //================================================== DS18B20 ==================================================
  #ifdef CAPTEUR_DS18B20
  Serial.println("Initialisation DS18B20...");
  ds18b20.begin("th_");
  config.ds18b20 = &ds18b20;
  #ifdef _WIFI_MODE_
  // Thermomètre Chambre 1er - publication MQTT
  #ifndef __DESACTIVE_ENVOI_MQTT__
  ds18b20.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return publieMesureMqtt(topic, payload);
  });
  #endif
  #endif
  #ifdef _RCSWITCH_MODE_
  ds18b20.mRCSwitch = &mRCSwitch;
  #endif
  #ifdef _LORA_P2P_MODE_
  ds18b20.setLoraP2PPublishCallback([](const char* payload) -> int {
      return publieMesureLora(payload);
  });
  #endif
  #endif // CAPTEUR_DS18B20
  //================================================== Batterie ==================================================
  #ifdef CAPTEUR_BATTERIE
  mBatterie.setup("bat_");
  config.mBatterieAA = &mBatterie;

  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mBatterie.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return publieMesureMqtt(topic, payload);
  });
  #endif
  #endif
  #ifdef _RCSWITCH_MODE_
  //mBatterie.mRCSwitch = &mRCSwitch;
  #endif
  #ifdef _LORA_P2P_MODE_
  config.mLoraRxTx = &mLoraRxTx;
  mBatterie.setLoraP2PPublishCallback([](const char* payload) -> int {
      return publieMesureLora(payload);
  });
  #endif
  #endif // CAPTEUR_BATTERIE
  //================================================== Jour / nuit =================================================
  #ifdef CAPTEUR_JOUR_NUIT
  Serial.println("Initialisation jour/nuit...");
  mJourNuit.setup("jn_");
  config.mJourNuit = &mJourNuit;
  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mJourNuit.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return publieMesureMqtt(topic, payload);
  });
  #endif
  #endif
  #ifdef _LORA_P2P_MODE_
  config.mLoraRxTx = &mLoraRxTx;
  mJourNuit.setLoraP2PPublishCallback([](const char* payload) -> int {
      return publieMesureLora(payload);
  });
  #endif
  #endif // CAPTEUR_JOUR_NUIT
  //================================================== Présence sur le réseau électrique ==========================
  #ifdef CAPTEUR_PRESENCE_RESEAU
  Serial.println("Initialisation présence réseau électrique...");
  mPresence.setup("pr_");
  config.mPresence = &mPresence;
  // PRESENT n'est pas une mesure : publié même en mode muet (MUTE), comme ALIVE
  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mPresence.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return mqtt.publish(topic, payload);
  });
  #endif
  #endif
  #ifdef _LORA_P2P_MODE_
  config.mLoraRxTx = &mLoraRxTx;
  mPresence.setLoraP2PPublishCallback([](const char* payload) -> int {
      return mLoraRxTx.sendPacket(payload);
  });
  #endif
  #endif // CAPTEUR_PRESENCE_RESEAU
  //================================================== DHT20 ==================================================
  #ifdef CAPTEUR_DHT20
  Serial.println("Initialisation DHT20...");
  dht20.begin("thhum_");
  config.dht20 = &dht20;
  dht20.domotique_prefix = "home/";
  Serial.printf("void loop() - dht20.domotique_prefix : %s\n", dht20.domotique_prefix.c_str()); Serial.flush();
  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  dht20.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return publieMesureMqtt(topic, payload);
  });
  #endif
  #endif
  #ifdef _RCSWITCH_MODE_
  dht20.mRCSwitch = &mRCSwitch;
  #endif
  #ifdef _LORA_P2P_MODE_
  dht20.setLoraP2PPublishCallback([](const char* payload) -> int {
      return publieMesureLora(payload);
  });
  #endif
  #endif // CAPTEUR_DHT20

  //================================================== FLOTTEUR ==================================================
  #ifdef FLOTTEUR_VERTICAL
  Serial.println("Initialisation FLOTTEUR...");
  mFlotteurVertical.setup("mfv_");
  config.mFlotteurVertical = &mFlotteurVertical;
  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mFlotteurVertical.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return publieMesureMqtt(topic, payload);
  });
  #endif
  #endif // _WIFI_MODE_
  #ifdef _RCSWITCH_MODE_
  mFlotteurVertical.mRCSwitch = &mRCSwitch;
  #endif
  #ifdef _LORA_P2P_MODE_
  mFlotteurVertical.setLoraP2PPublishCallback([](const char* payload) -> int {
      return publieMesureLora(payload);
  });
  #endif
  #endif // FLOTTEUR_VERTICAL
//================================================== Capteur RGB ==================================================
  #ifdef CAPTEUR_RGB_TCS34725
  Serial.println("Initialisation CAPTEUR_RGB_TCS34725...");
  mCapteurRGB.begin("rgb_");
  config.mCapteurRGB = &mCapteurRGB;
  mCapteurRGB.domotique_prefix = "home/";
  Serial.printf("void loop() - mCapteurRGB.domotique_prefix : %s\n", mCapteurRGB.domotique_prefix.c_str()); Serial.flush();
  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mCapteurRGB.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return publieMesureMqtt(topic, payload);
  });
  #endif
  #endif
  #ifdef _RCSWITCH_MODE_
  mCapteurRGB.mRCSwitch = &mRCSwitch;
  #endif
  #ifdef _LORA_P2P_MODE_
  mCapteurRGB.setLoraP2PPublishCallback([](const char* payload) -> int {
      return publieMesureLora(payload);
  });
  #endif
  #endif // CAPTEUR_RGB_TCS34725
//================================================== Micro MAX4466 ==================================================
  #ifdef CAPTEUR_MICRO_MAX4466
  Serial.println("Initialisation CAPTEUR_MICRO_MAX4466...");
  mMicro.setup("mic_");
  config.mMicro = &mMicro;
  mMicro.setLedPin(CAPTEUR_MICRO_MAX4466_LED_PIN); // LED bleue à l'état bas, flash à chaque bip valide
  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mMicro.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return mqtt.publish(topic, payload, false); // Version qui renvoie le vrai résultat (-3 si MQTT non connecté) : voir CActionneurIR
  });
  #endif
  #endif // _WIFI_MODE_
  #endif // CAPTEUR_MICRO_MAX4466
//================================================== Actionneur IR ==================================================
  #ifdef ACTIONNEUR_IR
  Serial.println("Initialisation ACTIONNEUR_IR...");
  mActionneurIR.setup("ir_", ACTIONNEUR_IR_LED_PIN); // LED témoin allumée pendant l'émission
  config.mActionneurIR = &mActionneurIR;
  #ifdef _WIFI_MODE_
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mActionneurIR.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return mqtt.publish(topic, payload, false);
  });
  #endif
  #endif // _WIFI_MODE_
  #ifdef CAPTEUR_MICRO_MAX4466
  mActionneurIR.mMicro = &mMicro;
  mMicro.onBip = [](int val) -> bool { return mActionneurIR.onBip(val); };
  // Noeud alimenté par le relais 433 MHz : l'état mémorisé en NVS ne veut plus rien dire au démarrage
  if (mActionneurIR.active) mMicro.setEtatInconnu();
  #endif
  #endif // ACTIONNEUR_IR


  config.setup();
  #if defined(_WIFI_MODE_) && !defined(__DESACTIVE_ENVOI_MQTT__)
  config.onMaintenance = traiteMaintenance;
  #endif
  #if defined(_LORA_P2P_MODE_) && !defined(_WIFI_MODE_)
  config.onMaintenanceLora = traiteMaintenanceLora;
  // Nœud LoRa : étapes envoyées au relais (DATE et TIME remplacés par son heure) ; ArduinoOTA démarre avec la
  // maintenance (Wi-Fi de la maison)
  gOta.begin(config.nomEquipement, OTA_MOT_DE_PASSE, String(VERSION),
             [](const char* topic, const char* msg) { mLoraRxTx.sendPacket((String(topic) + " " + msg).c_str()); },
             []() { return String("DATE TIME"); }, false);
  config.onAvantDeepSleep = []() { if (mLoraRxTx.nbEmissions() > 0) gOta.confirme(); };
  repriseMaintenanceLora();   // 5.0 : maintenance interrompue par un téléversement (5.4 : marque en NVS)
  #endif

  #ifdef _RCSWITCH_MODE_
  mCC1101.setup();
  mRCSwitch.setup();
  #endif

  #ifdef _WIFI_MODE_
  #ifdef FORCE_CONNEXION_WIFI
  // Mettre votre SSID mais n'oubliez pas de le retirer
  for(int i=0; i< MAX_WIFI_NETS; i++) {
    mWifi[i].wifi_ssid = FORCE_WIFI_SSID; mWifi[i].wifi_password=FORCE_WIFI_PASSWD; // On met le SSI et le password par défaut dans toutes les connexions
    if (i==0) mWifi[i].active=true; else mWifi[i].active=false;           // On ne laisse active que la première
    String prefix = String("wifi")  + String("_") + String(i) + String("_"); // On met en place les préfixes NVS
    mWifi[i].setPrefixNVS(prefix.c_str());
  }
  //#undef MAX_WIFI_NETS
  //#define MAX_WIFI_NETS 1
  #else
  //#ifndef _RCSWITCH_MODE_
  for(int i=0; i< MAX_WIFI_NETS; i++) {
    String prefix = String("wifi")  + String("_") + String(i) + String("_");
    mWifi[i].setup(prefix.c_str());
  }
  //#endif
  #endif
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mqtt.setup("mqtt_");
  #ifdef FORCE_CONNEXION_WIFI
  // Connexion forcée : identifiants MQTT de secret.h (remplacent ceux de la NVS)
  mqtt.mqtt_server   = FORCE_MQTT_SERVER;
  mqtt.mqtt_port     = FORCE_MQTT_PORT;
  mqtt.mqtt_user     = FORCE_MQTT_USER;
  mqtt.mqtt_password = FORCE_MQTT_PWD;
  #endif
  #endif
  #endif //_WIFI_MODE_

  print(); // Affiche toute la config
  
  #ifdef _WIFI_MODE_
  int i = 0;
  while(true) {
    Serial.printf("WiFi %d : %s\n", i, mWifi[i].nomEquipement.c_str()); Serial.flush();
    if (mWifi[i].active) {
//      mWifi[i].setup();
      mWifi[i].begin();
      if (WiFi.status() != WL_CONNECTED) {
        Serial.println("\nEchec de la connexion");
      }
      else break;
    }
    i = (i + 1) % MAX_WIFI_NETS;
  }
  config.setWifi(&mWifi[i]);
  gDiag.ulWifi = millis();

  // Configurer et synchroniser l'heure
  Serial.println("\nSynchronisation de l'heure...");
  mDateTime.setup(); // Attend la synchro NTP seulement si l'heure n'est pas connue (mise sous tension)
  gDiag.ulNtp = millis();
  
  // Afficher la date et l'heure
  Serial.println("\n========== DATE ET HEURE ==========");
  Serial.print("DateTime: ");
  Serial.println(mDateTime.getDateTime());
  Serial.print("Date seule: ");
  Serial.println(mDateTime.getDate());
  Serial.print("Heure seule: ");
  Serial.println(mDateTime.getTime());
  Serial.print("Format ISO: ");
  Serial.println(mDateTime.getDateTimeISO());
  Serial.println("===================================\n");

  if (WiFi.status() == WL_CONNECTED) {
    webServer.setup();
    #ifndef __DESACTIVE_ENVOI_MQTT__
    gOta.begin(config.nomEquipement, OTA_MOT_DE_PASSE, String(VERSION),
               [](const char* topic, const char* msg) { mqtt.publish(topic, msg, true); },
               []() { return mDateTime.getDate() + " " + mDateTime.getTime(); });
    gOta.ajoutePagesWeb(webServer.serveur());
    #endif
  }
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mqtt.begin();
  #endif
  #endif

  #ifndef TEST_EMISSION_RCS
  // Nécessite wifi et mqtt
  config.traiteReveil();
  // Plus de remontée forcée ici : le premier passage dans loop() de chaque capteur publie déjà
  // (lastRead == 0), d'où des trames en double à chaque réveil.
  #endif // TEST_EMISSION_RCS

  #ifdef ACTIONNEUR_IR
  // Le noeud n'est alimenté que lorsque le relais 433 MHz est fermé : la mise sous tension vaut demande ON.
  // 5.1 : envoyée par loop() une fois l'ordre de maintenance lu (écho MQTT), jamais avant (voir global.h)
  #if defined(_WIFI_MODE_) && !defined(__DESACTIVE_ENVOI_MQTT__)
  mActionneurIR.onEstEnMaintenance = []() { return config.mbMaintenance; };
  #ifdef CAPTEUR_MICRO_MAX4466
  mMicro.onEstEnMaintenance = []() { return config.mbMaintenance; };
  #endif
  #else
  mActionneurIR.demandeEtat(1);
  #endif
  #endif

  // Chien de garde de loop() : redémarrage si un tour de boucle dure plus de LOOP_WDT_TIMEOUT_S secondes
  // (nœud figé le 31/10/2026 : ni mesures ni page Web). La trame REVEIL suivante porte « Cause reset : TASK_WDT ».
  esp_task_wdt_init(LOOP_WDT_TIMEOUT_S, true);
  esp_task_wdt_add(NULL);
}



//-------------------------------------------------------------------------------------------
//      LOOP
//-------------------------------------------------------------------------------------------
void loop() {
  esp_task_wdt_reset(); // Chien de garde de loop() (voir fin de setup())

  // Test de la commande du MosFet - DEBUT
  /*unsigned long temps = 10000UL;
  pinMode(CC1101_POWER_GPIO, OUTPUT);
  digitalWrite(CC1101_POWER_GPIO, CC1101_ON);  // Allume le CC1101
  delay(temps);
  pinMode(CC1101_POWER_GPIO, OUTPUT);
  digitalWrite(CC1101_POWER_GPIO, CC1101_OFF);  // Eteint le CC1101
  delay(temps);
  return;*/
  // Test de la commande du MosFet - FIN

  #ifdef TEST_EMISSION_RCS
  //-------------------------------------
  // TEST
  //-------------------------------------
  static unsigned long ttt=0L;
  static int index=0;
  #define nbMes 4
  static float mes[nbMes][2] = {
                          {10.0,90.0},
                          {20.0,80.0},
                          {40.0,60.0},
                          {-12.0,2.0}
                        };
  if (millis() - ttt > 5000 || ttt == 0L) {
    dht20.readAndPublishTEST(mes[index][0], mes[index][1]); 
    //dht20.mRCSwitch->envoieCode(nullptr, 0);
    ttt = millis();
    index = (index+1) % nbMes;
    delay(10);
    return;
  }
  else {
    delay(10);
    return;
  }
  //-------------------------------------
  // TEST FIN
  //-------------------------------------
  #endif // TEST_EMISSION_RCS
  
  config.loop();

  // Mise à jour du firmware à distance (voir MyOta, mode maintenance)
  gOta.loop();
  // OTA_TEST_RETOUR (essai seulement : PLATFORMIO_BUILD_FLAGS=-DOTA_TEST_RETOUR) : firmware jamais validé, pour vérifier
  // le retour automatique au précédent au bout de OTA_DELAI_VALIDATION_S
  #if defined(OTA_TEST_RETOUR)
  #elif defined(_WIFI_MODE_) && !defined(__DESACTIVE_ENVOI_MQTT__)
  if (!gOta.estConfirme() && mqtt.isConnected()) gOta.confirme();   // MQTT connecté : nouveau firmware validé
  #elif defined(_LORA_P2P_MODE_)
  // 1re trame LoRa émise : validé ; « OK » envoyé seul, après la rafale de trames du démarrage (4.8 : perdu au milieu),
  // ou juste avant le deep sleep s'il vient plus tôt (sinon le réveil ferait revenir au firmware précédent)
  if (!gOta.estConfirme() && mLoraRxTx.nbEmissions() > 0 && millis() >= OTA_ANNONCE_OK_LORA_MS) gOta.confirme();
  #endif
  #if defined(_WIFI_MODE_) && !defined(__DESACTIVE_ENVOI_MQTT__)
  suitMaintenance();
  #elif defined(_LORA_P2P_MODE_) && !defined(_WIFI_MODE_)
  suitMaintenanceLora();
  #endif

  #ifdef _WIFI_MODE_
  // Pas de deep sleep entre deux tours de loop() (DEBUG_NO_DEEP_SLEEP force mbDeepSleepActive à false
  // dans CConfig::setup(), ou désactivé dynamiquement via NVS/web/MQTT) : le WiFi peut rester up
  // indéfiniment et se couper sans qu'aucun redémarrage ne vienne le reconnecter. On surveille donc
  // la connexion ici et on retente le profil actuellement utilisé.
  static unsigned long wifiDownSince = 0; // 0 = pas de coupure en cours
  if (!config.mbDeepSleepActive || config.mbMaintenance) {   // 4.9 : maintenance = éveil permanent
    static unsigned long lastWifiReconnectAttempt = 0;
    const unsigned long WIFI_RECONNECT_INTERVAL_MS = 30000;
    if (WiFi.status() != WL_CONNECTED) {
      if (wifiDownSince == 0) wifiDownSince = millis(); // 1ère détection de la coupure
      if (millis() - lastWifiReconnectAttempt > WIFI_RECONNECT_INTERVAL_MS) {
        lastWifiReconnectAttempt = millis();
        Serial.println("WiFi déconnecté - tentative de reconnexion...");
        if (config.mWifi != nullptr) config.mWifi->begin();
      }
    }
  }
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mqtt.loop();  // Toujours actif, même écran éteint. Reconnecte le MQTT une fois le WiFi revenu (voir CMqtt::loop()).
  #endif

  // WiFi revenu après une coupure détectée ci-dessus : on publie la durée approximative de la coupure.
  // Placé après mqtt.loop() pour laisser le temps au client MQTT de se reconnecter avant d'envoyer le message.
  if (wifiDownSince != 0 && WiFi.status() == WL_CONNECTED) {
    unsigned long dureeSec = (millis() - wifiDownSince) / 1000;
    String msg = config.nomEquipement + " WIFI RECONNECTE apres coupure d'environ " + String(dureeSec) + " s";
    Serial.println(msg);
    #ifndef __DESACTIVE_ENVOI_MQTT__
    mqtt.publish(config.topic_config_state.c_str(), msg.c_str());
    #endif
    wifiDownSince = 0;
  }

  webServer.loop();
  #endif
 
  #ifdef _LORA_P2P_MODE_
  int retLora = mLoraRxTx.loop();
  switch(retLora) {
    case -1 : 
    Serial.printf("void loop() - mLoraRxTx.loop() : Erreur de lecture des données reçues\n");
    break;
    case -9 : 
    Serial.printf("void loop() - mLoraRxTx : Module Lora P2P non initialisé\n");
    break;
    default:
    break;
  }
  #endif

  String sDate = "DATE";
  String sHeure = "TIME"; // Jeton remplacé par Relais-Lora
  #ifdef _WIFI_MODE_
  sDate = mDateTime.getDate();
  sHeure = mDateTime.getTime();
  #endif

  //------------------------------------------------------------------------------------
  // DS18B20
  //------------------------------------------------------------------------------------
  #ifdef CAPTEUR_DS18B20
  static bool dsDejaAffiche = false;
 
  int ret = ds18b20.loop();
  if (ret == -1) {
    dsDejaAffiche = false;
    Serial.println("ds18b20.readTemperature() - échec");
  } 
  else if (ret == 0) {
    dsDejaAffiche = false;
    Serial.println(String(ds18b20.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Température " + String(ds18b20.getLastTemperature(), 1) + " °C inchangé");
  } 
  else if (ret == 1 && ds18b20.active) { // Température changée
    Serial.println(String(ds18b20.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Température " + String(ds18b20.getLastTemperature(), 1) + " °C changée");
    dsDejaAffiche = false;
  } 
  else if (ret == -9) { // Inactif
    if (!dsDejaAffiche) {
      String s = "Thermomètre " + ds18b20.nomEquipement + " inactif";
      Serial.println(s);
      dsDejaAffiche = true;
    }
    }
  #endif


  
  #ifdef CAPTEUR_BATTERIE
  int retTension = mBatterie.loop();
  static bool BatInactifDejaAffiche = false;

  if (retTension == -1) {
    Serial.println("mBatterie.readTension() - échec");
    BatInactifDejaAffiche = false;
  }
  else if (retTension == 0) {
    Serial.println(String(mBatterie.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Tension " + String(mBatterie.getLastTension(), 1) + " V inchangé");
    BatInactifDejaAffiche = false;
  }
  else if (retTension == 1 && mBatterie.active) { // Température changée
    Serial.println(String(mBatterie.nomEquipement) + " - " + sDate + " - " + sHeure  + " - " + "Tension " + String(mBatterie.getLastTension(), 1) + " V changée");
    BatInactifDejaAffiche = false;
  }
  else if (retTension == -9) { // Inactif
    if (!BatInactifDejaAffiche) {
      String s = "[Main] Tension " + mBatterie.nomEquipement + " inactif";
      Serial.println(s);
      BatInactifDejaAffiche = true;
    }
  }
  #endif // CAPTEUR_BATTERIE

  //------------------------------------------------------------------------------------
  // Jour / nuit
  //------------------------------------------------------------------------------------
  #ifdef CAPTEUR_JOUR_NUIT
  static bool JnInactifDejaAffiche = false;
  int retJn = mJourNuit.loop();
  if (retJn == -1) {
    Serial.println("[Main] mJourNuit.readEclairement() - échec");
    JnInactifDejaAffiche = false;
  }
  else if (retJn == 0 || retJn == 1) {
    Serial.println("[Main] " + mJourNuit.nomEquipement + " - " + sDate + " - " + sHeure + " - " + mJourNuit.getLastEtatTexte() + " - Eclairement " + String(mJourNuit.getLastEclairement()) + " %" + (retJn == 1 ? " remonté" : " inchangé"));
    JnInactifDejaAffiche = false;
  }
  else if (retJn == -9) { // Inactif
    if (!JnInactifDejaAffiche) {
      Serial.println("[Main] Jour/nuit " + mJourNuit.nomEquipement + " inactif");
      JnInactifDejaAffiche = true;
    }
  }
  #endif // CAPTEUR_JOUR_NUIT

  //------------------------------------------------------------------------------------
  // Présence sur le réseau électrique : annonce de démarrage (retentée tant qu'elle n'est pas publiée)
  //------------------------------------------------------------------------------------
  #ifdef CAPTEUR_PRESENCE_RESEAU
  if (mPresence.loop() == 1)
    Serial.println("[Main] " + mPresence.nomEquipement + " - " + sDate + " - " + sHeure + " - PRESENT publié (démarrage)");
  #endif // CAPTEUR_PRESENCE_RESEAU

  //------------------------------------------------------------------------------------
  // DHT20
  //------------------------------------------------------------------------------------
  #ifdef CAPTEUR_DHT20
  static bool DHT20InactifDejaAffiche = false;
  int retdht20 = dht20.loop();
  if (retdht20 == -1) {
    Serial.println("[Main] dht20.readTemperature() - échec");
    DHT20InactifDejaAffiche = false;
  } 
  else if (retdht20 == 0) {
    Serial.println("[Main] " + String(dht20.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Température " + String(dht20.getLastTemperature(), 1) + " °C inchangé");
    Serial.println("[Main] " + String(dht20.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Humidite " + String(dht20.getLastHumidite(), 1) + " % inchangé");
    DHT20InactifDejaAffiche = false;
  } 
  else if (retdht20 == 1 && dht20.active) { // Température changée
    Serial.println("[Main] " + String(dht20.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Température " + String(dht20.getLastTemperature(), 1) + " °C changée");
    Serial.println("[Main] " + String(dht20.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Humidite " + String(dht20.getLastHumidite(), 1) + " % changée");
    DHT20InactifDejaAffiche = false;
  } 
  else if (retdht20 == -9) { // Inactif
    if (!DHT20InactifDejaAffiche) {
      String s = "[Main] Thermomètre " + dht20.nomEquipement + " inactif";
      Serial.println(s);
      DHT20InactifDejaAffiche = true;
    }
  }
  #endif


  //------------------------------------------------------------------------------------
  // Flotteur vertical
  //------------------------------------------------------------------------------------
  #ifdef FLOTTEUR_VERTICAL
  static bool FVInactifDejaAffiche = false;
  int retFV = mFlotteurVertical.loop();
  if (retFV == -1) {
    Serial.println("[Main] mFlotteurVertical.readMesure() - échec");
    FVInactifDejaAffiche = false;
  } 
  else if (retFV == 0) {
    Serial.println("[Main] " + String(mFlotteurVertical.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Etat " + String(mFlotteurVertical.getLastMesure()) + " inchangé");
    FVInactifDejaAffiche = false;
  } 
  else if (retFV == 1 && mFlotteurVertical.active) { // Mesure changée
    Serial.println("[Main] " + String(mFlotteurVertical.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Etat " + String(mFlotteurVertical.getLastMesure()) + " changé");
    FVInactifDejaAffiche = false;
  } 
  else if (retFV == -9) { // Inactif
    if (!FVInactifDejaAffiche) {
      String s = "[Main] Capteur " + mFlotteurVertical.nomEquipement + " inactif";
      Serial.println(s);
      FVInactifDejaAffiche = true;
      }
    }
  #endif

  //------------------------------------------------------------------------------------
  // Capteur RGB
  //------------------------------------------------------------------------------------
  #ifdef CAPTEUR_RGB_TCS34725
  static bool RGBInactifDejaAffiche = false;
  int retRGB = mCapteurRGB.loop();
  if (retRGB == -1) {
    Serial.println("mCapteurRGB.readTemperature() - échec");
    RGBInactifDejaAffiche = false;
  } 
  else if (retRGB == 0) {
    Serial.println(String(mCapteurRGB.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Couleur 0x" + String(mCapteurRGB.getLastR(), HEX) + " inchangé");
    Serial.println(String(mCapteurRGB.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Luminosité 0x" + String(mCapteurRGB.getLastLuminosite(), HEX) + " inchangé");
    RGBInactifDejaAffiche = false;
  } 
  else if (retRGB == 1 && mCapteurRGB.active) { // Température changée
    Serial.println(String(mCapteurRGB.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Couleur 0x" + String(mCapteurRGB.getLastR(), HEX) + " changée");
    Serial.println(String(mCapteurRGB.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Luminosité 0x" + String(mCapteurRGB.getLastLuminosite(), HEX) + " changée");
    RGBInactifDejaAffiche = false;
  } 
  else if (retRGB == -9) { // Inactif
    if (!RGBInactifDejaAffiche) {
      String s = "Equipement " + mCapteurRGB.nomEquipement + " inactif";
      Serial.println(s);
      RGBInactifDejaAffiche = true;
    }
  }
  #endif

  //------------------------------------------------------------------------------------
  // Micro MAX4466 (bloc d'acquisition de 16 ms à chaque tour)
  //------------------------------------------------------------------------------------
  #ifdef CAPTEUR_MICRO_MAX4466
  static bool MicInactifDejaAffiche = false;
  int retMic = mMicro.loop();
  if (retMic == 0 || retMic == 1) {
    Serial.println("[Main] " + String(mMicro.nomEquipement) + " - " + sDate + " - " + sHeure + " - " + "Etat " + String(mMicro.getLastMesure()) + (retMic == 1 ? " changé" : " inchangé"));
    MicInactifDejaAffiche = false;
  }
  else if (retMic == -9) { // Inactif
    if (!MicInactifDejaAffiche) {
      Serial.println("[Main] Capteur " + mMicro.nomEquipement + " inactif");
      MicInactifDejaAffiche = true;
    }
  }
  #endif

  //------------------------------------------------------------------------------------
  // Actionneur IR (attente du bip après émission, publication du résultat)
  //------------------------------------------------------------------------------------
  #ifdef ACTIONNEUR_IR
  #if defined(_WIFI_MODE_) && !defined(__DESACTIVE_ENVOI_MQTT__)
  // Demande de marche de la mise sous tension (5.1) : seulement après lecture des messages retenus (écho de connexion,
  // ordre de maintenance compris) ; en maintenance, pas d'IR. MQTT injoignable : jamais (télécommande en secours).
  static bool sbIrDemarrageTraite = false;
  if (!sbIrDemarrageTraite && config.mbRetenusLus) {
    sbIrDemarrageTraite = true;
    if (config.mbMaintenance) Serial.println("[Main] Mode maintenance : pas d'IR de mise sous tension");
    else mActionneurIR.demandeEtat(1);
  }
  #endif
  mActionneurIR.loop();
  #endif

    delay(10);
}



void print() {
  Serial.println("\n=== CONFIGURATION CHARGÉE DEPUIS NVS ===");
  
  config.print();
  Serial.println();

  #ifdef _WIFI_MODE_
  Serial.println("[WiFi]");
  for (int i=0; i< MAX_WIFI_NETS; i++) {
    mWifi[i].print();
    Serial.println();
  }
  
  #ifndef __DESACTIVE_ENVOI_MQTT__
  mqtt.print();
  Serial.println();
  #endif
  #endif

  #ifdef CAPTEUR_DS18B20
  Serial.println("[DS18B20]");
  ds18b20.print();
  #endif

  #ifdef CAPTEUR_DHT20
  Serial.println("[DHT20]");
  dht20.print();
  #endif

  #ifdef FLOTTEUR_VERTICAL
  Serial.println("[FLOTTEUR VERTICAL]");
  mFlotteurVertical.print();
  #endif

  #ifdef CAPTEUR_RGB_TCS34725
  Serial.println("[CAPTEUR RGB]");
  mCapteurRGB.print();
  #endif

  #ifdef CAPTEUR_MICRO_MAX4466
  Serial.println("[MICRO MAX4466]");
  mMicro.print();
  #endif

  #ifdef ACTIONNEUR_IR
  Serial.println("[ACTIONNEUR IR]");
  mActionneurIR.print();
  #endif

  #ifdef CAPTEUR_BATTERIE
  Serial.println("[Batterie AA]");
  mBatterie.print();
  #endif

  #ifdef CAPTEUR_JOUR_NUIT
  Serial.println("[Jour / nuit]");
  mJourNuit.print();
  #endif

  #ifdef CAPTEUR_PRESENCE_RESEAU
  Serial.println("[Présence réseau électrique]");
  mPresence.print();
  #endif

  Serial.println("============================================\n");
  Serial.flush();
}

// -----------------------------------------------------------------------------
// Affichage au démarrage pour vérifier la détection
// -----------------------------------------------------------------------------
void printBoardInfo() {
  Serial.print("Carte détectée : ");
  Serial.println(BOARD_NAME);
#if IS_ESP32_C3
  Serial.println("Mode ESP32-C3 activé");
#elif IS_ESP32_S3
  Serial.println("Mode ESP32-S3 activé");
#endif
}