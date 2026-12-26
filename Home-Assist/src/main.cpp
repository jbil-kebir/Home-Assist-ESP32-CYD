#include "global.h"
#include "MyVersion.h"
#include <Arduino.h>
#include <vector>

#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#ifdef __LOCAL_MODE__
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#endif
#include <WiFi.h>
#include <PubSubClient.h>
#include "MyConfig.h"
#include "MyEcran.h"
#include "MyWifi.h"
#include "MyMqtt.h"
#include "MyWebServer.h"
#ifdef __LOCAL_MODE__
#include "MyCC1101.h"
#include "MyRCSwitch.h"
#include "MyDS18B20.h"
#include "MyDHT20.h"
//#include "MyRadioTherm.h"
#else
#include "RemoteChaudiere.h"
#include "RemoteRCDevice.h"
#endif
#include "MyDateTime.h"
#include "RemoteTh.h"
#include "RemoteDHT20.h"
#include "RemoteBatAA.h"
#include "RemoteCapteurBase.h"
#include "MyIPModule.h"





// === OBJETS GLOBAUX ===
#include "MyOta.h"
#include "CSauvegarde.h"
#include "secret.h"   // OTA_MOT_DE_PASSE (exclu du dépôt ; modèle : secret.exemple.h)
CConfig config(NOM_EQUIPEMENT);
CWifi mWifi[MAX_WIFI_NETS];
CEcran ecran(config);
WiFiClient wifiClient;
CMqtt mqtt(wifiClient, config, ecran);
MyWebServer webServer(config, ecran, mqtt, mWifi);
CMyRCSwitch mGeneralRCSwitch(config); // Pourrait faire doublon avec l'héritage "class CRCDevice : public CMyRCSwitch"

#ifdef __LOCAL_MODE__
CCC1101 mCC1101;
#ifdef __LOCAL_DS18B20__
extern MyDS18B20 ds18b20;
#elif defined(__LOCAL_DHT20__)
extern MyDHT20 dht20;
#endif
extern CChaudiere chaudiere;
extern CRCDevice projecteur;
extern CRCDevice guirlande;
extern CRCDevice lumiereCave;
extern CRCDevice chauffageRdc;
extern CNoeudChauffageIRSound  chauffageSb;
#else // Chaudière, thermomètre principal et équipements 433 MHz distants
extern CRemoteChaudiere mRemoteChaudiere;
extern CRemoteThermo mRemoteThMain;
extern CRemoteBatterieAA mRemoteBatMain;
extern CRemoteRCDevice mRemoteProjecteur;
extern CRemoteRCDevice mRemoteGuirlande;
extern CRemoteRCDevice mRemoteLumiereCave;
extern CRemoteRCDevice mRemoteChauffageRdc;
extern CRemoteNoeudChauffageIRSound mRemoteChauffage;
#endif // __LOCAL_MODE__

extern CRemoteThermo mRemoteThCh1er;
extern CRemoteBatterieAA mRemoteBatThCh1er;

extern CRemoteThermo mRemoteThSdb;
extern CRemoteBatterieAA mRemoteBatSdb;

extern CRemoteDHT20 mRemoteThCave;
extern CRemoteTor mRemoteTor;
extern CRemoteBatterieAA mRemoteBatCave;
extern CRemoteJourNuit mRemoteJnCave;

extern CRemoteDHT20 mRemoteThNomade;
extern CRemoteTor mRemoteTorNomade;
extern CRemoteBatterieAA mRemoteBatNomade;

extern CRemoteTor mRemoteTorChauffageSb;

extern CRemoteTor mRemoteNewNas;
extern CRemoteTor mRemoteBigNas;

extern CRemoteDHT20 mRemoteThRemise;
extern CRemoteBatterieAA mRemoteBatRemise;

extern CRemoteDHT20 mRemoteThChRdc;
extern CRemoteBatterieAA mRemoteBatChRdc;


// DBG_NONE,
// DBG_MQTT, _CAPTEURS, DBG_ACTIONNEURS, DBG_CHAUDIERE, DBG_CONFIG, DBG_RESEAU, DBG_ECRAN,
// DBG_ALL
//uint32_t gDebugFlags = DBG_CHAUDIERE|DBG_MQTT;
//uint32_t gDebugFlags = DBG_ALL;
uint32_t gDebugFlags = DBG_ACTIONNEURS;

CMyDateTime mDateTime;

static void mqttLogPublish(const char* msg) {
    mqtt.publish("home/log", msg, false);
}

static String getLogTime() {
    return mDateTime.getTime();
}


std::vector<CIPModule> mvsControleurs; // Liste des controleurs du réseau
std::vector<CIPModule> mvsEsclaves; // Liste des modules capteurs et effecteurs (cartes ESP32 C3/S3)
void initControleursEtEsclaves() {
    mvsControleurs.clear();
    mvsEsclaves.clear();
}
//
// Retour
// 0 : RAS, on ajoute
// -1 : Equipement existant : on note seulement le contact (heure du dernier message)
// -2 : Un champ est vide
// attenteMax (s) : silence maximal avant retrait de la liste (voir CConfig::purgeControleurs()).
//   Capteurs : leur intervalle de watchdog, relu à chaque message. 0 : inchangé (module existant) ou jamais retiré (nouveau).
//
int ajouterControleur(const String& nom, const String& ip, unsigned long attenteMax = 0) {
  //Serial.printf("int ajouterControleur() - %s %s\n", nom.c_str(), ip.c_str());
  if (nom.isEmpty() || ip.isEmpty()) return -2;
  for (auto& ctrl : mvsControleurs) {
      String sCtrl = ctrl.getNom();
      String sIp = ctrl.getIP();
      if (sCtrl == nom && sIp == ip) {
        if (attenteMax > 0) ctrl.setAttenteMax(attenteMax);
        ctrl.touche();
        return -1;
      }
  }
  mvsControleurs.emplace_back(nom, ip);
  mvsControleurs.back().setAttenteMax(attenteMax);
  ecran.drawMainInterface();
  return 0;
}
int ajouterEsclave(const String& nom, const String& ip) {
    mvsEsclaves.emplace_back(nom, ip);
    return 0;
}
// Retour
// -1 : non connecté. Ne devrait jamais arriver
// >= 0 : N° de la connexion WiFi ayant réussi à se connecter au réseau
int connecte_wifi() {
  int i = 0;
  for(i=0; i< MAX_WIFI_NETS; i++) {
    if (mWifi[i].active) {
      mWifi[i].begin();
      if (WiFi.status() == WL_CONNECTED) {
        config.setWifi(&mWifi[i]);
        return i;
      }
    }
  }
  return -1;
}
void printControleurs();
void printEsclaves();

void print();

extern void setup_chaudiere();
extern void setup_ds18b20();
extern void setup_projecteur();
extern void setup_guirlande();
extern void setup_lumiereCave();
extern void setup_chauffageRdc();
extern void setup_chauffageSb();

extern void setup_ThCave();
extern void setup_ThNomade();
extern void setup_ThSdb();
extern void setup_ThCh1er();
extern void setup_ThRemise();
extern void setup_ThChRdc();
extern void setup_homeassistant();

extern void loop_ds18b20();
extern void loop_ThCave();
extern void loop_ThNomade();
extern void loop_ThSdb();
extern void loop_ThCh1er();
extern void loop_ThRemise();
extern void loop_ThChRdc();

extern void loop_homeassistant();
extern void loop_chauffageSb();


//#define NOM_EQUIPEMENT  "CYD HA"
//-------------------------------------------------------------------------------------------
//      SETUP
//-------------------------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  gOta.debutDemarrage();   // Nouveau firmware à l'essai : retour au précédent sans connexion MQTT à temps
  unsigned long start = millis();
  while(!Serial && millis() - start < 3000); // Attend max 3 secondes
  Serial.printf("\n=== %s %s ===\n", NOM_EQUIPEMENT, versionComplete().c_str());

  mvsControleurs.clear();
  mvsEsclaves.clear();
  
  #ifdef __LOCAL_MODE__
  Serial.println("Initialisation CC1101...");
  mCC1101.setup();
  #endif
  setup_chaudiere();
  setup_ds18b20();
  setup_projecteur();
  setup_guirlande();
  setup_lumiereCave();
  setup_chauffageRdc();
  setup_chauffageSb();
  
  #ifdef __LOCAL_MODE__

  mGeneralRCSwitch.setup();

  #else // Chaudière, thermomètre principal et équipements 433 MHz
  #endif
  setup_ThCh1er();
  setup_ThSdb();
  setup_ThCave();
  setup_ThNomade();
  setup_ThRemise();
  setup_ThChRdc();
  setup_homeassistant();
  
  config.setup("cfg_", &mvsControleurs, &mvsEsclaves);
  config.setonEquipementCallback([](const String& nom, const String& ip) -> int {
      return ajouterControleur(nom, ip);
  });

  //#ifndef __LOCAL_MODE__
  config.setMqttPublishCallback([](const char* topic, const char* payload) -> int {
      return mqtt.publish(topic, payload);
  });
  //#endif

  #ifdef __LOCAL_MODE__
  // Contrôleur principal seul : capteur en retard / revenu (délai d'alerte annoncé par le nœud, voir RemoteCapteurBase.h),
  // publié retenu sur home/alerte/<nom> (Home Assistant : affichage et mail ; retenu pour retrouver l'état après un
  // redémarrage de HA) :
  //   « RETARD <date> <heure> » : date et heure du DERNIER MESSAGE reçu du capteur (ou du démarrage du CYD)
  //   « OK <date> <heure> »     : date et heure du retour
  CRemoteCapteurBase::onAlerte = [](const String& nom, bool enRetard, unsigned long silenceS) {
      String sTopic = String(TOPIC_ALERTE_CAPTEUR) + nom;
      String sHorodatage = mDateTime.getDate() + " " + mDateTime.getTime();
      struct tm tmDernier;
      time_t tDernier = time(nullptr) - (time_t)silenceS;
      if (enRetard && localtime_r(&tDernier, &tmDernier) != nullptr && tmDernier.tm_year > 120) { // Heure réglée (> 2020)
        char sBuf[24];
        strftime(sBuf, sizeof(sBuf), "%d/%m/%Y %H:%M:%S", &tmDernier);
        sHorodatage = sBuf;
      }
      String sMsg = String(enRetard ? "RETARD " : "OK ") + sHorodatage;
      mqtt.publish(sTopic.c_str(), sMsg.c_str(), true);
      DBGLN(DBG_CAPTEURS, "Alerte capteur : " + sTopic + " " + sMsg);
  };
  #endif

  #ifdef __CYD__
  ecran.setup("ecr", &mvsControleurs, &mvsEsclaves);

  ecran.drawMainInterface();
  // Capteur en retard / revenu : WDG dans son champ, bandeau orange si tout le nœud est muet (voir MyEcran.cpp)
  CRemoteCapteurBase::onChangementRetard = []() { ecran.updateAppareilsDeMesure(); };
  #endif
 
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
  for(int i=0; i< MAX_WIFI_NETS; i++) {
    String prefix = String("wifi")  + String("_") + String(i) + String("_");
    mWifi[i].setup(prefix.c_str());
  }
  #endif

  mqtt.setup("mqtt_");

  // Décommenter en mode Debug
  print(); // Affiche toute la config
  
  ecran.updateStatus("Initialisation WiFi...");
  int i = connecte_wifi();
  if (i == -1) { // Ne devrait jamais arriver car on boucle dans connecte_wifi() jusqu'à trouver une connexion, mais on gère le cas au cas où
    String sError = "ERREUR : Impossible de se connecter à un réseau WiFi. Vérifiez la configuration.";
    Serial.println(sError);
    ecran.updateStatus(sError);
    delay(30000);   // Laisse le message lisible et évite de harceler la box
    ESP.restart();  // On redémarre pour retenter la connexion
  }
  config.setWifi(&mWifi[i]);
  ecran.updateTitleWithIP(WiFi.localIP().toString());
  ecran.updateStatus("...WiFi OK");
  // On enregistre l'IP, sous le nom réglé sur la page Web (NVS ; NOM_EQUIPEMENT n'est que la valeur par défaut)
  ajouterControleur(config.nomEquipement, WiFi.localIP().toString());
  
  printControleurs();
  printEsclaves();
  // Configurer et synchroniser l'heure
  //Serial.println("\nSynchronisation de l'heure...");
  ecran.updateStatus("Synchronisation de l'heure...");
  mDateTime.setup();
  gLogger.setTimeCallback(getLogTime);

  // Afficher la date et l'heure
  Serial.println("\n========== DATE ET HEURE ==========");
  Serial.print("DateTime: "); Serial.println(mDateTime.getDateTime());
  Serial.print("Date seule: "); Serial.println(mDateTime.getDate());
  Serial.print("Heure seule: "); Serial.println(mDateTime.getTime());
  Serial.print("Format ISO: "); Serial.println(mDateTime.getDateTimeISO());
  Serial.println("===================================\n");

  config.mDateTime = &mDateTime;
  ecran.updateDateHeure();
  ecran.updateStatus("...Synchronisation de l'heure OK");
  
  

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Initialisation Serveur Web...");
    webServer.setup();
    Serial.println("...Serveur Web OK");
    // Mise à jour à distance : PlatformIO (profil cyd-principal-ota) et page /update. Étapes publiées, retenues, sur
    // home/ota/<topic de config du CYD> : configuration (principal), configaux, configaux2 (repère déjà utilisé par HA)
    String sTopicOta = config.topic_config_state;                       // home/configuration/state
    sTopicOta = sTopicOta.substring(sTopicOta.indexOf('/') + 1);
    sTopicOta = sTopicOta.substring(0, sTopicOta.indexOf('/'));         // configuration
    gOta.begin(sTopicOta, OTA_MOT_DE_PASSE, String(VERSION),
               [](const char* topic, const char* msg) { mqtt.publish(topic, msg, true); },
               []() { return mDateTime.getDate() + " " + mDateTime.getTime(); });
    gOta.ajoutePagesWeb(webServer.serveur());
    // Export et import de la configuration : page /config, même mot de passe que /update
    gSauvegarde.begin(NVS_NAME_SPACE, OTA_MOT_DE_PASSE, String(VERSION),
                      []() { return config.nomEquipement; },
                      []() { return mDateTime.getDate() + " " + mDateTime.getTime(); },
                      MyWebServer::estCleObsolete);
    gSauvegarde.ajoutePagesWeb(webServer.serveur());
  }
  
  #if defined(DISABLE_EFFECTEUR_CHAUDIERE) || defined(DISABLE_EFFECTEUR_RC_SWITCH)
  #ifndef __LOCAL_MODE__
  String sWarning = "WARNING : DISABLE_EFFECTEUR défini sans __LOCAL_MODE__";
  Serial.println(sWarning);
  ecran.updateStatus(sWarning);
  #endif
  #endif

  ecran.updateStatus("Initialisation MQTT...");
  #ifdef FORCE_CONNEXION_WIFI
  mqtt.begin(FORCE_MQTT_SERVER, FORCE_MQTT_PORT, FORCE_MQTT_USER, FORCE_MQTT_PWD);
  #else
  mqtt.begin();
  #endif
  mqtt.reconnect(); // KJ
  gOta.confirme();   // MQTT connecté : nouveau firmware validé (OK), ou retour arrière signalé (RETOUR)
  gLogger.setPublishCallback(mqttLogPublish);
  ecran.updateStatus("...MQTT OK !");

  #ifndef __LOCAL_MODE__
  // Nécessite wifi et mqtt
  config.traiteReveil();
  #endif

  // Au démarrage du Maître, on envoie les états des appareils 
  // pour synchroniser les autres CYD
  ecran.updateStatus("Initialisation Interface...");

  #ifdef __LOCAL_MODE__
  config.chaudiere->remonteStatusParMqtt();
  config.projecteur->remonteStatusParMqtt();
  config.guirlande->remonteStatusParMqtt();
  config.lumiereCave->remonteStatusParMqtt();
  config.chauffageRdc->remonteStatusParMqtt();
  config.chauffageSb->remonteStatusParMqtt();
  #else
  // Si on n'est pas en __LOCAL_MODE__, on signale que nous venons 
  // d'accéder au réseau pour recevoir l'état des appareils
  String signalementMsg = "DEVICE CYD "+ String(config.nomEquipement) + " ";
  signalementMsg += String(mDateTime.getDate()) + " " + String(mDateTime.getTime()) + " 0 " + WiFi.localIP().toString()+ "\n";
  mqtt.publish(config.topic_config_maitre_command.c_str(), signalementMsg.c_str(), false);
  #endif
  ecran.remonteStatusParMqtt();
  // Version du firmware (« <nom> VERSION 3.5 31/10/2026 14:05 ») : au démarrage et en réponse à STATUS
  mqtt.publish(config.topic_config_state.c_str(), (config.nomEquipement + " VERSION " + versionComplete()).c_str(), false);
  ecran.updateStatus("...Pret");
  //ecran.allumerEcran();
}


//-------------------------------------------------------------------------------------------
//      LOOP
//-------------------------------------------------------------------------------------------
void loop() {
  // Avant toute chose, on vérifie la connexion WiFi. Si elle est perdue, on tente de se reconnecter. Tant que la connexion n'est pas rétablie, on ne fait rien d'autre.
  if (WiFi.status() != WL_CONNECTED) {
    ecran.updateStatus("Connexion WiFi perdue. Reconnexion...");
    int i = connecte_wifi();
    if (i == -1) { // Ne devrait jamais arriver car on boucle dans connecte_wifi() jusqu'à trouver une connexion, mais on gère le cas au cas où
      String sError = "ERREUR : Impossible de se reconnecter à un réseau WiFi. Vérifiez la configuration.";
      DBGLN(DBG_CONFIG, sError);
      ecran.updateStatus(sError);
      delay(30000);   // Laisse le message lisible et évite de harceler la box
      ESP.restart();  // On redémarre pour retenter la connexion
    }
    config.setWifi(&mWifi[i]);
    ecran.updateTitleWithIP(WiFi.localIP().toString());
    ecran.updateStatus("...Reconnexion WiFi réussie !");
    // Au réveil, on envoie les états des appareils pour synchroniser les autres CYD
    /*#ifdef __LOCAL_MODE__
    config.chaudiere->remonteStatusParMqtt();
    config.projecteur->remonteStatusParMqtt();
    config.guirlande->remonteStatusParMqtt();
    config.chauffageSb->remonteStatusParMqtt();     
    #endif*/
  } // if (WiFi.status() != WL_CONNECTED) {

  int retCfg = config.loop();
  if (retCfg == -10) {
    // Watchdog Alive Time : il est temps d'envoyer un Watchdog
    // "<nom du CYD> ALIVEWDOG <date> <heure> <IP>" : le CYD principal retrouve ou ajoute ce CYD dans sa liste (série 5)
    String s = config.nomEquipement + " ALIVEWDOG " + String(mDateTime.getDateTime());
    //Serial.println(s);
    // CYD auxiliaire : sur le topic d'état du maître (son propre préfixe, ex. configaux2/, n'est pas écouté par le maître)
    #ifdef __LOCAL_MODE__
    const String& topicAlive = config.topic_config_state;
    #else
    const String& topicAlive = config.topic_config_maitre_state;
    #endif
    int retAlive = mqtt.publishWithIP(topicAlive.c_str(), s.c_str());
    // ret : 0 publié, -1 MQTT inactif, -2 échec de publication, -3 MQTT non connecté
    DBG(DBG_CONFIG, "ALIVEWDOG sur %s : \"%s\" -> %d\n", topicAlive.c_str(), s.c_str(), retAlive);
  }

  // Capteurs et CYD auxiliaires muets depuis trop longtemps : retirés de la liste des contrôleurs (série 5)
  static unsigned long ulDernierePurgeControleurs = 0;
  if (millis() - ulDernierePurgeControleurs >= 10000UL) {
    ulDernierePurgeControleurs = millis();
    if (config.purgeControleurs() > 0) ecran.drawMainInterface(); // Comme ajouterControleur()
  }

  #ifdef __CYD__
  ecran.loop();
  #endif
  mqtt.loop();  // Toujours actif, même écran éteint
  webServer.loop(); // Toujours actif, même écran éteint
  gOta.loop();      // Mise à jour par PlatformIO (ArduinoOTA)
  

  #ifdef __LOCAL_MODE__
  int retRCS = mGeneralRCSwitch.loop(); // On écoute sur la fréquence RCSwitch
  chaudiere.loop();
  // Appareils 433 MHz : vérification par leur nœud de présence (PrGuirlande...), sans effet si aucun n'est associé
  config.projecteur->loop();
  config.guirlande->loop();
  config.lumiereCave->loop();
  config.chauffageRdc->loop();
  #else // Chaudière, thermomètre principal et équipements 433 MHz
  #endif

  loop_ds18b20();
  loop_ThCave();
  loop_ThNomade();
  loop_ThCh1er();
  loop_ThSdb();
  loop_ThRemise();
  loop_ThChRdc();
  loop_homeassistant();
  loop_chauffageSb();
  // Chien de garde de tous les capteurs distants (passage en retard : voir RemoteCapteurBase.h), une fois par seconde
  static unsigned long ulDerniereVerifCapteurs = 0;
  if (millis() - ulDerniereVerifCapteurs >= 1000UL) {
    ulDerniereVerifCapteurs = millis();
    CRemoteCapteurBase::verifieTous();
  }

  #ifdef __CYD__  
  int btnNum = ecran.getPressedButton();

  if (btnNum > -1) {
    // Gestion des boutons
    if (btnNum == BTN_PROJECTEUR_ACTIVE) { // Bouton Activation Projecteur appuyé
      #ifdef __LOCAL_MODE__
      projecteur.activeEquipement();
      #ifdef __CYD__
      ecran.activeProjecteur(projecteur.active);
      #endif
      #else // Equipement distant
      mRemoteProjecteur.activeEquipement();
      #endif // __LOCAL_MODE__
    }
    else if (btnNum == BTN_GUIRLANDE_ACTIVE) { // Bouton Activation Guirlande appuyé
      #ifdef __LOCAL_MODE__
      guirlande.activeEquipement();
      #ifdef __CYD__
      ecran.activeGuirlande(guirlande.active);
      #endif
      #else // Equipement distant
      mRemoteGuirlande.activeEquipement();
      #ifdef __CYD__
      ecran.activeGuirlande(mRemoteGuirlande.active);
      #endif
      #endif // __LOCAL_MODE__
    }
    else if (btnNum == BTN_LUMIERE_CAVE_ACTIVE) { // Bouton Activation lumière cave appuyé
      #ifdef __LOCAL_MODE__
      lumiereCave.activeEquipement();
      #ifdef __CYD__
      ecran.activeLumiereCave(lumiereCave.active);
      #endif
      #else // Equipement distant
      mRemoteLumiereCave.activeEquipement();
      #ifdef __CYD__
      ecran.activeLumiereCave(mRemoteLumiereCave.active);
      #endif
      #endif // __LOCAL_MODE__
    }
    else if (btnNum == BTN_CHAUFFAGE_RDC_ACTIVE) { // Bouton Activation chauffage RdC appuyé
      #ifdef __LOCAL_MODE__
      chauffageRdc.activeEquipement();
      #ifdef __CYD__
      ecran.activeChauffageRdc(chauffageRdc.active);
      #endif
      #else // Equipement distant
      mRemoteChauffageRdc.activeEquipement();
      #ifdef __CYD__
      ecran.activeChauffageRdc(mRemoteChauffageRdc.active);
      #endif
      #endif // __LOCAL_MODE__
    }
    else if (btnNum == BTN_CHAUFFAGE_ON_ACTIVE) { // Bouton Activation chauffage appuyé
      #ifdef __LOCAL_MODE__
      chauffageSb.activeEquipement();
      #ifdef __CYD__
      ecran.activeChauffageSb(chauffageSb.active);
      #endif
      #else // Equipement distant
      mRemoteChauffage.activeEquipement();
      #endif // __LOCAL_MODE__
     }
    else if (btnNum == BTN_CHAUDIERE_ON_ACTIVE) { // Bouton Activation chaudière appuyé
      #ifdef __LOCAL_MODE__
      chaudiere.activeEquipement();
      #else // Equipement distant
      mRemoteChaudiere.activeEquipement();
      #endif //__LOCAL_MODE__
      ecran.drawMainInterface();
    }
    else if (btnNum == BTN_CHAUDIERE_OFF_ACTIVE) { // Bouton Activation chaudière appuyé
      #ifdef __LOCAL_MODE__
      chaudiere.activeEquipement();
      #else // Equipement distant
      mRemoteChaudiere.activeEquipement();
      #endif //__LOCAL_MODE__
      ecran.drawMainInterface();
    }
    else if (btnNum == BTN_SERIE) { // Bouton Activation Serie appuyé
      ecran.serieAffichagePlusUn();
    }
    else if (btnNum == BTN_CHAUDIERE_ON) { // Bouton ON appuyé
      #ifdef __LOCAL_MODE__
      int retChLoc = chaudiere.allumer();
      #else // Equipement distant
      int retChDis = mRemoteChaudiere.allumer();
      #endif
    }
    else if (btnNum == BTN_CHAUDIERE_OFF) { // Bouton OFF appuyé
      #ifdef __LOCAL_MODE__
      int retChLocExt = chaudiere.eteindre();
      #else // Equipement distant
      int retChDisExt = mRemoteChaudiere.eteindre();
      #endif
    }
    else if (btnNum == BTN_PROJECTEUR_TOGGLE) { // Bouton Projecteur TOGGLE appuyé
      #ifdef __LOCAL_MODE__
      int ret = projecteur.envoiOnOff();
      #else // Equipement distant
      mRemoteProjecteur.envoiOnOff();
      #endif
    }
    else if (btnNum == BTN_GUIRLANDE_TOGGLE) { // Bouton Guirlande TOGGLE appuyé
      #ifdef __LOCAL_MODE__
      int ret = guirlande.envoiOnOff();
      #else // Equipement distant
      mRemoteGuirlande.envoiOnOff();
      #endif
    }
    else if (btnNum == BTN_LUMIERE_CAVE_TOGGLE) { // Bouton Cave appuyé
      #ifdef __LOCAL_MODE__
      int ret = lumiereCave.envoiOnOff();
      #else // Equipement distant
      mRemoteLumiereCave.envoiOnOff();
      #endif
    }
    else if (btnNum == BTN_CHAUFFAGE_RDC_TOGGLE) { // Bouton Ch.RdC appuyé
      #ifdef __LOCAL_MODE__
      int ret = chauffageRdc.envoiOnOff();
      #else // Equipement distant
      mRemoteChauffageRdc.envoiOnOff();
      #endif
    }
    else if (btnNum == BTN_CHAUFFAGE_ON) { // Bouton SB appuyé : marche ou arrêt selon l'état
      #ifdef __LOCAL_MODE__
      int ret = chauffageSb.envoiOnOff();
      #else // Equipement distant
      mRemoteChauffage.envoiOnOff();
      #endif
    }

  } // if (btnNum > -1)
  else {
  }
  #endif




  delay(10);
}

void printControleurs() {
    DBG(DBG_CONFIG, "\n=== Contrôleurs connus : %d ===\n", mvsControleurs.size());
    for (const auto& ctrl : mvsControleurs) {
        DBG(DBG_CONFIG, " - ");
        DBG(DBG_CONFIG, "%s", ctrl.getNom().c_str());
        DBG(DBG_CONFIG, " → ");
        DBG(DBG_CONFIG, "%s\n", ctrl.getIP().c_str());
    }
}

void printEsclaves() {
    DBG(DBG_CONFIG, "\n=== Esclaves connus : %d ===\n", mvsControleurs.size());
    for (const auto& ctrl : mvsEsclaves) {
        DBG(DBG_CONFIG, " - ");
        DBG(DBG_CONFIG, "%s", ctrl.getNom().c_str());
        DBG(DBG_CONFIG, " → ");
        DBG(DBG_CONFIG, "%s\n", ctrl.getIP().c_str());
    }
}


void print() {
  DBG(DBG_CONFIG, "\n=== CONFIGURATION CHARGÉE DEPUIS NVS ===\n");

  config.print();
  DBG(DBG_CONFIG, "\n");

  DBG(DBG_CONFIG, "[WiFi]\n");
  for (int i=0; i< MAX_WIFI_NETS; i++) {
    mWifi[i].print();
    DBG(DBG_CONFIG, "\n");
  }
  mqtt.print();
  DBG(DBG_CONFIG, "\n");

  #ifdef __CYD__
  ecran.print();
  DBG(DBG_CONFIG, "\n");
  #endif

  #ifdef __LOCAL_MODE__
  chaudiere.print();
  DBG(DBG_CONFIG, "\n");

  DBG(DBG_CONFIG, "[Appareils 433 MHz]\n");
  DBG(DBG_CONFIG, "   Appareil 1\n");
  projecteur.print();

  DBG(DBG_CONFIG, "   Appareil 2\n");
  guirlande.print();

  DBG(DBG_CONFIG, "   Appareil 2 bis (lumière cave)\n");
  lumiereCave.print();

  DBG(DBG_CONFIG, "   Appareil 2 ter (chauffage RdC)\n");
  chauffageRdc.print();

  DBG(DBG_CONFIG, "   Appareil 3\n");
  chauffageSb.print();

  #ifdef __LOCAL_DS18B20__
  DBG(DBG_CONFIG, "[DS18B20]\n");
  ds18b20.print();
  #elif defined(__LOCAL_DHT20__)
  DBG(DBG_CONFIG, "[DHT20]\n");
  dht20.print();
  #endif
  #else // Chaudière, thermomètre principal et équipements 433 MHz
  mRemoteChaudiere.print();
  DBG(DBG_CONFIG, "\n");

  DBG(DBG_CONFIG, "[Appareils 433 MHz]\n");
  DBG(DBG_CONFIG, "   Appareil 1\n");
  mRemoteProjecteur.print();

  DBG(DBG_CONFIG, "   Appareil 2\n");
  mRemoteGuirlande.print();

  DBG(DBG_CONFIG, "   Appareil 2 bis (lumière cave)\n");
  mRemoteLumiereCave.print();

  DBG(DBG_CONFIG, "   Appareil 2 ter (chauffage RdC)\n");
  mRemoteChauffageRdc.print();

  DBG(DBG_CONFIG, "   Appareil 3\n");
  mRemoteChauffage.print();

  DBG(DBG_CONFIG, "[DS18B20]\n");
  mRemoteThMain.print();

  #endif // __LOCAL_MODE__


  DBG(DBG_CONFIG, "[Remote]\n");

  mRemoteThCh1er.print();
  mRemoteBatThCh1er.print();

  mRemoteThSdb.print();
  mRemoteBatSdb.print();

  mRemoteThCave.print();
  mRemoteTor.print();
  mRemoteBatCave.print();
  mRemoteJnCave.print();

  mRemoteThNomade.print();
  mRemoteTorNomade.print();
  mRemoteBatNomade.print();

  mRemoteTorChauffageSb.print();

  mRemoteThRemise.print();
  mRemoteBatRemise.print();

  mRemoteThChRdc.print();
  mRemoteBatChRdc.print();

  printControleurs();
  printEsclaves();



  DBG(DBG_CONFIG, "============================================\n\n");
}