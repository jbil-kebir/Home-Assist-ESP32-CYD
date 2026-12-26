#include <Arduino.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <vector>
#include <WiFi.h>
#include <PubSubClient.h>
#include "global.h"
#include "MyConfig.h"
#include "MyWifi.h"
#include "MyEcran.h"
#include "MyMqtt.h"
#include "ParsedMqttMessage.h"
#include "MyVersion.h"

#ifdef __LOCAL_MODE__
// Appareil 433 MHz du principal dont le nœud de présence (PrGuirlande...) publie sur ce topic (nullptr : aucun)
static CRCDevice* appareilDuNoeudDePresence(CConfig& cfg, const String& topic) {
  CRCDevice* appareils[] = {cfg.projecteur, cfg.guirlande, cfg.lumiereCave, cfg.chauffageRdc};
  for (CRCDevice* a : appareils)
    if (a != nullptr && a->mPresence.estConfiguree() && topic == a->mPresence.mqttSubTopicState) return a;
  return nullptr;
}
#endif

// Trame d'un capteur du nœud autre que le thermomètre (batterie, flotteur, jour / nuit, couleur) : le nœud est éveillé
// (bandeau vert derrière le nom du thermomètre). CRemoteThermo ou CRemoteDHT20 ; nullptr : rien
template <typename T>
static void noteEveilNoeud(T* thermo, const String& payload) {
  if (thermo != nullptr) thermo->noteEveil(payload);
}

void CMqtt::setup(const String pref) {
  mPrefixNVS = pref;
  loadFromNVS();
  //Serial.printf("void CMqtt::setup() - mConfig.mRemoteThCh1er->mqttSubTopicState : %s\n", mConfig.mRemoteThCh1er->mqttSubTopicState.c_str());
}

void CMqtt::begin(String sserv/*=""*/, uint16_t uiport/*=0*/, String user/*=""*/, String passwd/*=""*/) {

  if (!sserv.isEmpty() && uiport != 0 && !user.isEmpty() && !passwd.isEmpty()) {
    mqtt_server = sserv;
    mqtt_port = uiport;
    mqtt_user = user;
    mqtt_password = passwd;
  }
  client.setServer(mqtt_server.c_str(), mqtt_port);
  client.setCallback([this](char* t, byte* p, unsigned int l) { this->callback(t, p, l); });

  reconnect();
}

void CMqtt::reconnect() {
  #ifdef ESSAI_SANS_MQTT   // Profil principal-sans-cyd-essai : seul point de connexion, publications ignorées ensuite
  static bool sbAnnonce = false;
  if (!sbAnnonce) Serial.println("ESSAI : MQTT coupé (profil principal-sans-cyd-essai)");
  sbAnnonce = true;
  return;
  #endif
  while (!client.connected()) {
    DBG(DBG_MQTT, "Connexion MQTT...");
    String clientId = "CYD_AD200_" + String(random(0xffff), HEX);
    #ifdef __LOCAL_MODE__
    String topicStatus = mConfig.chaudiere->mqttSubTopicStatus;
    #else
    String topicStatus = mConfig.topic_config_state;//"home/configuration/state";
    #endif
    String sOut = mConfig.nomEquipement + " - Reconnect le " + mConfig.mDateTime->getDate() + " à " + mConfig.mDateTime->getTime();
    if (client.connect(clientId.c_str(), mqtt_user.c_str(), mqtt_password.c_str(),
                        topicStatus.c_str(), 0, false, sOut.c_str())) {
      DBGLN(DBG_MQTT, sOut);

// Nettoyage retained chaudière (à faire une seule fois, puis commenter)
/*client.publish("home/chaudiere/command", "", true);
client.publish("home/chaudiere/state",   "", true);
client.publish("home/chaudiere/status",  "", true);*/

      #ifdef __LOCAL_MODE__
      // === ABONNEMENTS FORCÉS À CHAQUE CONNEXION ===
      DBG(DBG_MQTT, "Abonnement à ad200/command\n");
      client.subscribe(mConfig.chaudiere->mqttSubTopicCommand.c_str());

      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.projecteur->mqttSubTopicCommand);
      client.subscribe(mConfig.projecteur->mqttSubTopicCommand.c_str());

      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.guirlande->mqttSubTopicCommand);
      client.subscribe(mConfig.guirlande->mqttSubTopicCommand.c_str());

      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.lumiereCave->mqttSubTopicCommand);
      client.subscribe(mConfig.lumiereCave->mqttSubTopicCommand.c_str());

      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.chauffageRdc->mqttSubTopicCommand);
      client.subscribe(mConfig.chauffageRdc->mqttSubTopicCommand.c_str());

      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.chauffageSb->mqttSubTopicCommand);
      client.subscribe(mConfig.chauffageSb->mqttSubTopicCommand.c_str());

      // Nœuds de présence sur le réseau électrique associés aux appareils 433 MHz (PRESENT, ALIVE, testament...)
      {
        CRCDevice* appareils[] = {mConfig.projecteur, mConfig.guirlande, mConfig.lumiereCave, mConfig.chauffageRdc};
        for (CRCDevice* a : appareils)
          if (a != nullptr && a->mPresence.estConfiguree()) {
            DBGLN(DBG_MQTT, "Abonnement à " + a->mPresence.mqttSubTopicState);
            client.subscribe(a->mPresence.mqttSubTopicState.c_str());
          }
      }
      // Mode maintenance (Home-Assist 4.4) : ordres retenus de Home Assistant (guirlande, chauffage SdB)
      {
        CRCDevice* appareils[] = {mConfig.guirlande, mConfig.chauffageSb};
        for (CRCDevice* a : appareils)
          if (a != nullptr && a->msTopicMaintenance.length() > 0) {
            DBGLN(DBG_MQTT, "Abonnement à " + a->msTopicMaintenance);
            client.subscribe(a->msTopicMaintenance.c_str());
          }
      }

      // Publication des états retained
      //client.publish(mConfig.chaudiere->mqttSubTopicStatus.c_str(), "online", false);
      //publishState(currentState);
      #else
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteChaudiere->mqttSubTopicCommand);
      client.subscribe(mConfig.mRemoteChaudiere->mqttSubTopicCommand.c_str());
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteProjecteur->mqttSubTopicCommand);
      client.subscribe(mConfig.mRemoteProjecteur->mqttSubTopicCommand.c_str());
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteGuirlande->mqttSubTopicCommand);
      client.subscribe(mConfig.mRemoteGuirlande->mqttSubTopicCommand.c_str());
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteLumiereCave->mqttSubTopicCommand);
      client.subscribe(mConfig.mRemoteLumiereCave->mqttSubTopicCommand.c_str());
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteChauffageRdc->mqttSubTopicCommand);
      client.subscribe(mConfig.mRemoteChauffageRdc->mqttSubTopicCommand.c_str());
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteChauffage->mqttSubTopicCommand);
      client.subscribe(mConfig.mRemoteChauffage->mqttSubTopicCommand.c_str());
      #endif
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.topic_config_command);
      client.subscribe(mConfig.topic_config_command.c_str()); //, 1);
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.topic_config_state);
      client.subscribe(mConfig.topic_config_state.c_str()); //, 1);
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteThCh1er->mqttSubTopicState);
      client.subscribe(mConfig.mRemoteThCh1er->mqttSubTopicState.c_str());
      DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteTorChauffageSb->mqttSubTopicState);
      client.subscribe(mConfig.mRemoteTorChauffageSb->mqttSubTopicState.c_str());
      #ifndef __LOCAL_MODE__
      // Copies des dernières valeurs republiées par le principal au démarrage d'un auxiliaire (« DEVICE CYD ») :
      // auxiliaires seulement (voir CRemoteCapteurBase::topicCopie())
      DBGLN(DBG_MQTT, "Abonnement à " + CRemoteCapteurBase::topicCopie(mConfig.mRemoteThCh1er->mqttSubTopicState));
      client.subscribe(CRemoteCapteurBase::topicCopie(mConfig.mRemoteThCh1er->mqttSubTopicState).c_str());
      client.subscribe(CRemoteCapteurBase::topicCopie(mConfig.mRemoteTorChauffageSb->mqttSubTopicState).c_str());
      #endif
      if (mConfig.mRemoteNewNas) {
        DBGLN(DBG_MQTT, "Abonnement à " + mConfig.mRemoteNewNas->mqttSubTopicState);
        client.subscribe(mConfig.mRemoteNewNas->mqttSubTopicState.c_str());
      }
      #ifdef __LOCAL_MODE__
      if (!mbMesuresFaites && mulDebutMesures == 0) prepareMesures();
      #endif
    } else {
      DBG(DBG_MQTT, "échec, rc=");
      DBGLN(DBG_MQTT, client.state());
      delay(5000);
    }
  }
}

// Réglages MQTT modifiés sur la page Web (Home-Assist 4.6) : déconnexion, nouveau broker ; loop() se reconnecte et
// refait tous les abonnements (topics des nœuds de présence et de maintenance compris)
void CMqtt::reconnecteNouveauxReglages() {
  client.disconnect();
  client.setServer(mqtt_server.c_str(), mqtt_port);
}

  void CMqtt::loop() {
    if (!client.connected()) reconnect();
    client.loop();
    if (mulDebutMesures != 0 && !mbMesuresFaites && millis() - mulDebutMesures >= MESURES_ATTENTE_RETENUS_MS) envoieMesures();
  }

//----------------------------------------------------------------------------------
// Commande MESURES (4.7, conception du 16/11/2026) : après un démarrage du CYD principal, chaque capteur reste KO
// jusqu'à sa prochaine trame (jusqu'à 1 h). Le principal demande donc, une fois, à chaque thermomètre actif de renvoyer
// ses mesures : « MESURES », RETENU sur home/conf<nœud>/command (lu au réveil ; Wi-Fi : effacé par HA à l'accusé ;
// LoRa : file du relais, qui l'efface à l'accusé). Un message retenu déjà présent (commande de HA en attente) n'est pas
// écrasé : abonnement aux topics, attente MESURES_ATTENTE_RETENUS_MS des retenus, puis envoi aux seuls topics vides.
//----------------------------------------------------------------------------------
void CMqtt::prepareMesures() {
  #ifdef __LOCAL_MODE__
  CEquipementBase* thermos[] = {mConfig.mRemoteThCh1er, mConfig.mRemoteThSdb, mConfig.mRemoteThChRdc,
                                mConfig.mRemoteThRemise, mConfig.mRemoteThCave, mConfig.mRemoteThNomade};
  mvTopicsMesures.clear();
  mvCommandeEnAttente.clear();
  for (CEquipementBase* t : thermos) {
    if (t == nullptr || !t->active) continue;
    String sNom = t->nomEquipement; sNom.toLowerCase();
    String sTopic = mConfig.domotique_prefix + "conf" + sNom + "/command";
    mvTopicsMesures.push_back(sTopic);
    mvCommandeEnAttente.push_back(false);
    client.subscribe(sTopic.c_str());
  }
  mulDebutMesures = millis();
  if (mulDebutMesures == 0) mulDebutMesures = 1;
  #endif
}

void CMqtt::envoieMesures() {
  mbMesuresFaites = true;
  for (size_t i = 0; i < mvTopicsMesures.size(); i++) {
    client.unsubscribe(mvTopicsMesures[i].c_str());
    if (mvCommandeEnAttente[i]) {
      DBGLN(DBG_MQTT, "MESURES non envoyé : commande en attente sur " + mvTopicsMesures[i]);
      continue;
    }
    publish(mvTopicsMesures[i].c_str(), "MESURES", true);
    DBGLN(DBG_MQTT, "MESURES envoyé (retenu) sur " + mvTopicsMesures[i]);
  }
}

  int CMqtt::publishState(bool state) {
    if (!active) return -1;
    currentState = state;
    #ifdef __LOCAL_MODE__
    String topic = mConfig.chaudiere->mqttSubTopicState;
    #else
    String topic = "";
    #endif
    //client.publish(topic.c_str(), state ? "ON" : "OFF", false); KJ
    return 0;
  }

int CMqtt::publish(const char* topic, const char* payload, bool retained) {
  if (!active) return -1;
  String s = String(payload);// + String(" ") + WiFi.localIP().toString();
  if (client.connected()) {
    client.publish(topic, s.c_str(), retained);
    DBG(DBG_MQTT, "MQTT publié (retained=%d) sur %s : %s\n", retained, topic, payload);
  }
  else {
    DBG(DBG_MQTT, "MQTT non connecté — publication ignorée\n");
  }
  return 0;
}
// Garde aussi la version sans retained (pour compatibilité)
int CMqtt::publish(const char* topic, const char* payload) {
  if (!active) return -1;
  publish(topic, payload, false);
  return 0;
}

// Retour :
// 0 : publié
// -1 : MQTT inactif
// -2 : échec de la publication (ex. message plus long que le tampon de PubSubClient)
// -3 : MQTT non connecté
int CMqtt::publishWithIP(const char* topic, const char* payload, bool retained) {
  if (!active) return -1;
  String s = payload + String(" ") + WiFi.localIP().toString();
  if (client.connected()) {
    if (!client.publish(topic, s.c_str(), retained)) {
      DBG(DBG_MQTT, "MQTT — échec de publication sur %s : %s\n", topic, s.c_str());
      return -2;
    }
    DBG(DBG_MQTT, "MQTT publié (retained=%d) sur %s : %s\n", retained, topic, payload);
  }
  else {
    DBG(DBG_MQTT, "MQTT non connecté — publication ignorée\n");
    return -3;
  }
  return 0;
}


// Garde aussi la version sans retained (pour compatibilité)
int CMqtt::publishWithIP(const char* topic, const char* payload) {
  return publishWithIP(topic, payload, false);
}
/*void CMqtt::setonEquipementCallback(std::function<int(const String& nom, const String& ip)> onEqu) {
  onEquipement = onEqu;
}*/
void CMqtt::callback(char* topic, byte* payload, unsigned int length) {
  if (!active) return;
  String topicStr = String(topic); // Copie avant tout DBG qui pourrait corrompre le buffer PubSubClient
  String message, messageOrg;
  for (unsigned int i = 0; i < length; i++) message += (char)payload[i];
  message.trim();
  messageOrg = message;
  message.toUpperCase();

  DBG(DBG_MQTT, "void CMqtt::callback() - reçu : %s :  %s\n", topicStr.c_str(), message.c_str());

  // 4.7 : retenus des topics de commande des thermomètres, lus avant l'envoi de MESURES (voir prepareMesures())
  if (!mbMesuresFaites) {
    for (size_t i = 0; i < mvTopicsMesures.size(); i++) {
      if (topicStr != mvTopicsMesures[i]) continue;
      // Testament « <nom> offline » d'un ancien firmware : pas une commande (comme le relais)
      if (message.length() > 0 && !message.endsWith(" OFFLINE") && message != "MESURES") mvCommandeEnAttente[i] = true;
      return;
    }
  }

  // Copie republiée par le principal (auxiliaires seulement) : traitée comme une trame du topic d'état
  // correspondant, mais sans effet sur le bandeau d'éveil (CRemoteThermo / CRemoteDHT20::noteEveil())
  CRemoteCapteurBase::sbTrameCopie = false;
  #ifndef __LOCAL_MODE__
  if (topicStr == CRemoteCapteurBase::topicCopie(mConfig.mRemoteThCh1er->mqttSubTopicState)) {
    topicStr = mConfig.mRemoteThCh1er->mqttSubTopicState;
    CRemoteCapteurBase::sbTrameCopie = true;
  }
  else if (topicStr == CRemoteCapteurBase::topicCopie(mConfig.mRemoteTorChauffageSb->mqttSubTopicState)) {
    topicStr = mConfig.mRemoteTorChauffageSb->mqttSubTopicState;
    CRemoteCapteurBase::sbTrameCopie = true;
  }
  #endif

  #ifdef __LOCAL_MODE__
  if (topicStr == mConfig.chaudiere->mqttSubTopicCommand) {
    DBGLN(DBG_MQTT, "CMqtt::callback() - Chaudière - Topic : " + topicStr + " - Msg : " + message);
    mConfig.chaudiere->handleMqttCommand(messageOrg);
  } // Projecteur
  else if (topicStr == mConfig.projecteur->mqttSubTopicCommand) {
    //Serial.println("CMqtt::callback() - Projecteur - Topic : " + topicStr + " - Msg : " + message);
    mConfig.projecteur->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.guirlande->mqttSubTopicCommand) {
    //Serial.println("CMqtt::callback() - Guirlande - Topic : " + topicStr + " - Msg : " + message);
    mConfig.guirlande->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.lumiereCave->mqttSubTopicCommand) {
    mConfig.lumiereCave->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.chauffageRdc->mqttSubTopicCommand) {
    mConfig.chauffageRdc->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.chauffageSb->mqttSubTopicCommand) {
    //Serial.println("CMqtt::callback() - Chauffage - Topic : " + topicStr + " - Msg : " + message);

    mConfig.chauffageSb->handleMqttCommand(messageOrg);
  }
  else if (mConfig.guirlande != nullptr && mConfig.guirlande->msTopicMaintenance.length() > 0
           && topicStr == mConfig.guirlande->msTopicMaintenance) {
    mConfig.guirlande->handleMaintenance(messageOrg);   // Mode maintenance (Home-Assist 4.4)
  }
  else if (mConfig.chauffageSb != nullptr && mConfig.chauffageSb->msTopicMaintenance.length() > 0
           && topicStr == mConfig.chauffageSb->msTopicMaintenance) {
    mConfig.chauffageSb->handleMaintenance(messageOrg);
  }
  else if (CRCDevice* a = appareilDuNoeudDePresence(mConfig, topicStr)) {
    // Nœud de présence (PrGuirlande...) : état réel de l'appareil 433 MHz
    a->mPresence.handleMqttState(messageOrg);
  }

  #else // Mettre ici les tests pour équipements remote
  if (topicStr == mConfig.mRemoteChaudiere->mqttSubTopicCommand) {
    mConfig.mRemoteChaudiere->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.mRemoteProjecteur->mqttSubTopicCommand) {
    mConfig.mRemoteProjecteur->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.mRemoteGuirlande->mqttSubTopicCommand) {
    mConfig.mRemoteGuirlande->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.mRemoteLumiereCave->mqttSubTopicCommand) {
    mConfig.mRemoteLumiereCave->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.mRemoteChauffageRdc->mqttSubTopicCommand) {
    mConfig.mRemoteChauffageRdc->handleMqttCommand(messageOrg);
  }
  else if (topicStr == mConfig.mRemoteChauffage->mqttSubTopicCommand) {
    mConfig.mRemoteChauffage->handleMqttCommand(messageOrg);
  }
  /*else if (String(topic) == mConfig.mRemoteThCh1er->mqttSubTopicState) {  // Tous les thermomètres utilisent le même canal que mRemoteThCh1er->mqttSubTopicState...
    if (message.startsWith("THCYD")) {                                  // On les différencie par le nom. A améliorer ?
      mConfig.mRemoteThMain->handleMqttState(message);
    }
    
  }*/ 
  #endif
  else if (topicStr == mConfig.mRemoteThCh1er->mqttSubTopicState) {  // Tous les thermomètres utilisent le même canal que mRemoteThCh1er->mqttSubTopicState... ()"home/thermometre/state")
    #ifdef __LOCAL_MODE__
    // Contrôleur principal seul : confirme chaque trame d'un flotteur (« <nom> OnOff ... ») au nœud, qui l'attend
    // avant son deep sleep (case « Confirmation par le contrôleur » du Capteur) ; Relais-Lora la transmet par LoRa
    if (message.startsWith("FLOTTEUR") && message.indexOf(" ONOFF ") > 0) {
      String sAck = messageOrg.substring(0, messageOrg.indexOf(' ')) + " ACK";
      client.publish(TOPIC_CONFIRMATION_FLOTTEUR, sAck.c_str(), false);
      DBGLN(DBG_MQTT, "CMqtt::callback() - Confirmation du flotteur : " + sAck);
    }
    #endif
    if (message.startsWith("THCYD")) {                                              // On les différencie par le nom. A améliorer ?
      #ifdef __LOCAL_MODE__
      // On est en local. Le thermomètre correspondant dialogue directement avec i'interface
      #else
      mConfig.mRemoteThMain->handleMqttState(messageOrg);
      #endif
    }

    else if (message.startsWith("THSDB")) {
      mConfig.mRemoteThSdb->handleMqttState(messageOrg);
    }
    else if (message.startsWith("COULSDB")) {
      noteEveilNoeud(mConfig.mRemoteThSdb, messageOrg);
      mConfig.mRemoteCoulSdb->handleMqttState(messageOrg);
    }
    else if (message.startsWith("BATSDB")) {
      noteEveilNoeud(mConfig.mRemoteThSdb, messageOrg);
      mConfig.mRemoteBatSdb->handleMqttState(messageOrg);
    }
    else if (message.startsWith("THCH1ER")) {
      mConfig.mRemoteThCh1er->handleMqttState(messageOrg);
    }
    else if (message.startsWith("BATCH1ER")) {
      noteEveilNoeud(mConfig.mRemoteThCh1er, messageOrg);
      mConfig.mRemoteBatThCh1er->handleMqttState(messageOrg);
    }
    else if (message.startsWith("THCAVE")) {
      mConfig.mRemoteThCave->handleMqttState(messageOrg);
    }
    else if (message.startsWith("FLOTTEURREMISE")) {
      noteEveilNoeud(mConfig.mRemoteThRemise, messageOrg);
      mConfig.mRemoteTor->handleMqttState(messageOrg);
    }
    else if (message.startsWith("BATCAVE")) {
      noteEveilNoeud(mConfig.mRemoteThCave, messageOrg);
      mConfig.mRemoteBatCave->handleMqttState(messageOrg);
    }
    else if (message.startsWith("JNCAVE")) {
      noteEveilNoeud(mConfig.mRemoteThCave, messageOrg);
      if (mConfig.mRemoteJnCave != nullptr) mConfig.mRemoteJnCave->handleMqttState(messageOrg);
    }
    else if (message.startsWith("THNOMADE")) {
      mConfig.mRemoteThNomade->handleMqttState(messageOrg);
    }
    else if (message.startsWith("FLOTTEURNOMADE")) {
      noteEveilNoeud(mConfig.mRemoteThNomade, messageOrg);
      mConfig.mRemoteTorNomade->handleMqttState(messageOrg);
    }
    else if (message.startsWith("BATNOMADE")) {
      noteEveilNoeud(mConfig.mRemoteThNomade, messageOrg);
      mConfig.mRemoteBatNomade->handleMqttState(messageOrg);
    }
    else if (message.startsWith("THREMISE")) {
      mConfig.mRemoteThRemise->handleMqttState(messageOrg);
    }
    else if (message.startsWith("BATREMISE")) {
      noteEveilNoeud(mConfig.mRemoteThRemise, messageOrg);
      mConfig.mRemoteBatRemise->handleMqttState(messageOrg);
    }
    else if (message.startsWith("THCHRDC")) {
      mConfig.mRemoteThChRdc->handleMqttState(messageOrg);
    }
    else if (message.startsWith("BATCHRDC")) {
      noteEveilNoeud(mConfig.mRemoteThChRdc, messageOrg);
      mConfig.mRemoteBatChRdc->handleMqttState(messageOrg);
    }
    else {
      DBG(DBG_MQTT, "CMqtt::callback() message non traité ***%s*** : \n", message.c_str());
    }

  }
  else if (topicStr == mConfig.mRemoteTorChauffageSb->mqttSubTopicState) { // Messages des noeuds ("home/noeud/state")
    if (message.startsWith("NOEUDCHAUFFAGESB")) {
      mConfig.mRemoteTorChauffageSb->handleMqttState(messageOrg);
    }
    else {
      DBG(DBG_MQTT, "CMqtt::callback() noeud message non traité ***%s*** : \n", message.c_str());
    }
  }
  else if (mConfig.mRemoteNewNas && topicStr == mConfig.mRemoteNewNas->mqttSubTopicState) { // Messages provenant de Home Assistant (via MQTT)
    if (message.startsWith("NEWNAS")) {
      mConfig.mRemoteNewNas->handleMqttState(messageOrg);
    }
    else if (message.startsWith("BIGNAS")) {
      mConfig.mRemoteBigNas->handleMqttState(messageOrg);
    }
    else {
      DBG(DBG_MQTT, "CMqtt::callback() homeassistant message non traité ***%s*** : \n", message.c_str());
    }
  }
  // Traitement des commandes de configuration
  else if (topicStr == mConfig.topic_config_command) {
    message.trim();  // Supprime espaces début/fin
    message.toUpperCase();
    //mConfig.handleMqttCommand(message);

    DBGLN(DBG_MQTT, "Commande configuration reçue : " + message);
  if (message == "STATUS") {
      String statusMsg = "=== ÉTAT Home Assisstant "+ String(mConfig.nomEquipement) +" ===\n";
      statusMsg += String(mConfig.mDateTime->getDate()) + " " + String(mConfig.mDateTime->getTime()) + "\n";
      #ifdef __LOCAL_MODE__
      statusMsg += "Chaudière     : " + String(mConfig.chaudiere->active ? "ACTIVE" : "INACTIVE") + " - "  + mConfig.chaudiere->etatStr + "\n";
      statusMsg += "Keep-alive    : " + String(mConfig.chaudiere->enableKeepAlive ? "ACTIVÉ" : "DÉSACtivé") + "\n";
      statusMsg += "Projecteur    : " + String(mConfig.projecteur->active ? "ACTIF" : "INACTIF") + " - " + mConfig.projecteur->etatStr + "\n";
      statusMsg += "Guirlande     : " + String(mConfig.guirlande->active ? "ACTIVE" : "INACTIVE") + " - " + mConfig.guirlande->etatStr + "\n";
      statusMsg += "Lumière cave  : " + String(mConfig.lumiereCave->active ? "ACTIVE" : "INACTIVE") + " - " + mConfig.lumiereCave->etatStr + "\n";
      statusMsg += "Chauffage RdC : " + String(mConfig.chauffageRdc->active ? "ACTIF" : "INACTIF") + " - " + mConfig.chauffageRdc->etatStr + "\n";
      statusMsg += "Salle de bain : " + String(mConfig.chauffageSb->active ? "ACTIF" : "INACTIF") + " - " + mConfig.chauffageSb->etatStr + "\n";
      #else // Chaudière, thermomètre principal et équipements 433 MHz
      statusMsg += "Chaudière     : " + String(mConfig.mRemoteChaudiere->active ? "ACTIVE" : "INACTIVE") + " - "  + mConfig.mRemoteChaudiere->etatStr + "\n";
      //statusMsg += "Keep-alive    : " + String(mConfig.mRemoteChaudiere->enableKeepAlive ? "ACTIVÉ" : "DÉSACtivé") + "\n";
      statusMsg += "Projecteur    : " + String(mConfig.mRemoteProjecteur->active ? "ACTIF" : "INACTIF") + " - " + mConfig.mRemoteProjecteur->etatStr + "\n";
      statusMsg += "Guirlande     : " + String(mConfig.mRemoteGuirlande->active ? "ACTIVE" : "INACTIVE") + " - " + mConfig.mRemoteGuirlande->etatStr + "\n";
      statusMsg += "Lumière cave  : " + String(mConfig.mRemoteLumiereCave->active ? "ACTIVE" : "INACTIVE") + " - " + mConfig.mRemoteLumiereCave->etatStr + "\n";
      statusMsg += "Chauffage RdC : " + String(mConfig.mRemoteChauffageRdc->active ? "ACTIF" : "INACTIF") + " - " + mConfig.mRemoteChauffageRdc->etatStr + "\n";
      statusMsg += "Salle de bain : " + String(mConfig.mRemoteChauffage->active ? "ACTIF" : "INACTIF") + " - " + mConfig.mRemoteChauffage->etatStr + "\n";
      #endif
      String statusMsgBis = "=== ÉTAT Home Assisstant "+ String(mConfig.nomEquipement) +" (Suite) ===\n";
      #ifdef __CYD__
      statusMsg += "Veille écran  : " + String(mEcran.sleep_timeout > 0 ? String(mEcran.sleep_timeout) + "s" : "Désactivée") + "\n";
      #endif
      statusMsg += "Version : " + versionComplete() + "\n";
      statusMsg += "IP     : " + WiFi.localIP().toString() + "\n";
      statusMsg += "Uptime : " + String(millis() / 1000) + "s";

      std::vector<CIPModule> *mvsControleurs = mConfig.mvsControleurs;
      if (mvsControleurs != nullptr) {
        statusMsg += "\n=== Contrôleurs et capteurs connus ===\n";
        for (const auto& ctrl : *mvsControleurs) {
            String sCtrl = ctrl.getNom();
            String sIp = ctrl.getIP();
            statusMsg += sCtrl + " ==> " + sIp + "\n";
        }
      }


      publish(mConfig.topic_config_state.c_str(), statusMsg.c_str(), false);
      DBGLN(DBG_MQTT, "STATUS publié sur " + mConfig.topic_config_state + " :");
      DBGLN(DBG_MQTT, statusMsg);
      DBG(DBG_MQTT, "Taille : %d\n", statusMsg.length());
      // Version du firmware, trame à part (lue par HA : sensor.cyd_version)
      publish(mConfig.topic_config_state.c_str(), (mConfig.nomEquipement + " VERSION " + versionComplete()).c_str(), false);

    }
    else if (message == "ETATS") {
      // 4.7 : états des appareils republiés (ENABLER / DISABLER, ONR / OFFR, maintenance), demandés par HA à son
      // démarrage : ces réponses ne sont pas retenues, et ses interrupteurs restaient « unknown » jusqu'au prochain
      // démarrage du CYD (le bouton envoyait alors OFF au lieu de ON)
      #ifdef __LOCAL_MODE__
      mConfig.chaudiere->remonteStatusParMqtt();
      mConfig.projecteur->remonteStatusParMqtt();
      mConfig.guirlande->remonteStatusParMqtt();
      mConfig.lumiereCave->remonteStatusParMqtt();
      mConfig.chauffageRdc->remonteStatusParMqtt();
      mConfig.chauffageSb->remonteStatusParMqtt();
      #endif
    }
    else if (message.startsWith("VEILLE ")) {
      #ifdef __CYD__
      int32_t veilleTimeout = (int32_t)message.substring(6).toDouble();
      mEcran.setSleepTimeout(veilleTimeout);
      #endif
    }
    else if (message == "ECRAN SLEEP") {
      #ifdef __CYD__
      mEcran.forceSleep();  
      #endif
    }
    else if (message == "ECRAN WAKE") {
      #ifdef __CYD__
      mEcran.forceWake();
      #endif
    }
    else if (message.startsWith("ECRAN SERIE ")) {
      #ifdef __CYD__
      int serie = message.substring(12).toInt();
      mEcran.setSerieAffichageEnCours(serie);
      #endif
    }
    else if (message.startsWith("ECRAN ")) {
      #ifdef __CYD__
      int rotation = message.substring(6).toInt();
      mEcran.setOrientationEcran(rotation);
      #endif
    }
    else if (message.startsWith("ALIVE ")) {
      int32_t watchdogPeriodEnMin = (int32_t)message.substring(6).toDouble();
      mConfig.setWatchDogAlivePeriod(watchdogPeriodEnMin);
      String s = "Watchdog Alive period : " + String(watchdogPeriodEnMin) + " min";
      DBG(DBG_MQTT, "CMqtt::callback() - %s\n", s.c_str());
      mEcran.updateStatus(s);
    }
    else if (message.startsWith("DEVICE ")) { // Un nouveau module (CYD) vient d'apparaître sur le réseau, si on est en __LOCAL_MODE__, on lui envoie les états des appareils
      #ifdef __LOCAL_MODE__
      mConfig.chaudiere->remonteStatusParMqtt();
      mConfig.projecteur->remonteStatusParMqtt();
      mConfig.guirlande->remonteStatusParMqtt();
      mConfig.lumiereCave->remonteStatusParMqtt();
      mConfig.chauffageRdc->remonteStatusParMqtt();
      mConfig.chauffageSb->remonteStatusParMqtt();

      #ifdef __LOCAL_DS18B20__
      mConfig.ds18b20->remonteStatusParMqtt();
      #elif defined(__LOCAL_DHT20__)
      mConfig.dht20->remonteStatusParMqtt();
      #endif

      mConfig.mRemoteThCh1er->remonteStatusParMqtt();
      mConfig.mRemoteBatThCh1er->remonteStatusParMqtt();

      mConfig.mRemoteThCave->remonteStatusParMqtt();
      mConfig.mRemoteBatCave->remonteStatusParMqtt();
      if (mConfig.mRemoteJnCave != nullptr) mConfig.mRemoteJnCave->remonteStatusParMqtt();

      mConfig.mRemoteThSdb->remonteStatusParMqtt();
      mConfig.mRemoteCoulSdb->remonteStatusParMqtt();
      mConfig.mRemoteBatSdb->remonteStatusParMqtt();

      mConfig.mRemoteThRemise->remonteStatusParMqtt();
      mConfig.mRemoteBatRemise->remonteStatusParMqtt();
      mConfig.mRemoteThChRdc->remonteStatusParMqtt();
      mConfig.mRemoteBatChRdc->remonteStatusParMqtt();
      mConfig.mRemoteTor->remonteStatusParMqtt();

      mConfig.mRemoteThNomade->remonteStatusParMqtt();
      mConfig.mRemoteTorNomade->remonteStatusParMqtt();
      mConfig.mRemoteBatNomade->remonteStatusParMqtt();

      mConfig.mRemoteTorChauffageSb->remonteStatusParMqtt();

      mConfig.mRemoteNewNas->remonteStatusParMqtt();
      mConfig.mRemoteBigNas->remonteStatusParMqtt();

      if (message.startsWith("DEVICE CYD ")) {
        // CYD auxiliaire : "DEVICE CYD <nom> <date> <heure> 0 <IP>". Le nom (qui peut contenir des espaces)
        // est rangé dans la liste tel quel, comme pour ses ALIVEWDOG (voir CConfig::purgeControleurs()).
        ParsedMqttMessage msg;
        msg.parse(messageOrg);
        String nom;
        int nbMots = msg.mvsMesure.size();
        if (nbMots > 0 && msg.mvsMesure[nbMots - 1] == "0") nbMots--; // "0" final
        for (int i = 1; i < nbMots; i++) nom += (nom.isEmpty() ? "" : " ") + msg.mvsMesure[i]; // mvsMesure[0] = "CYD"
        mConfig.noteContactCydAuxiliaire(nom, msg.msIp);
      }
      else
        mConfig.remonteCYDInfoToEcran(messageOrg); // Application ("DEVICE APP ...")
      #endif
    }
    else if (message.startsWith("NONCONFIGURE ")) { // Puce capteur neuve : "NONCONFIGURE <modèle>-<fin MAC> [<date> <heure>] <IP>"
      mConfig.remonteCYDInfoToEcran(messageOrg); // Liste de la série 5
      ParsedMqttMessage msg;
      msg.parse(messageOrg);
      String sId = (msg.miTailleMesure > 0) ? msg.mvsMesure[0] : String("?");
      String s = "Non configure " + sId + " : " + msg.msIp;
      DBG(DBG_MQTT, "CMqtt::callback() - %s\n", s.c_str());
      #ifdef __CYD__
      mEcran.updateStatus(s);
      #endif
    }
    else if (message == "REBOOT") {
      ESP.restart();
    }
    // Tu pourras ajouter d’autres commandes plus tard
  }
  #ifdef __LOCAL_MODE__
  // Etats de configuration : "<nom du CYD> ALIVEWDOG <date> <heure> <IP>" publié périodiquement par chaque CYD.
  // Le nom peut contenir des espaces : c'est tout ce qui précède " ALIVEWDOG".
  // Ancien format sans nom ("ALIVEWDOG <date> <heure> <IP>", CYD auxiliaire pas encore mis à jour) : contact noté d'après l'IP.
  else if (topicStr == mConfig.topic_config_state) {
    int iAlive = message.indexOf("ALIVEWDOG");
    if (iAlive >= 0) {
      ParsedMqttMessage msg;
      msg.parse(messageOrg);
      String nom = messageOrg.substring(0, iAlive);
      nom.trim();
      mConfig.noteContactCydAuxiliaire(nom, msg.msIp);
    }
  }
  #endif

}

void CMqtt::loadFromNVS() {
  prefs.begin(nvs_namespace, true);
  mqtt_server = prefs.getString((mPrefixNVS + "server").c_str(), default_mqtt_server);
  mqtt_port = prefs.getUShort((mPrefixNVS + "port").c_str(), default_mqtt_port);
  mqtt_user = prefs.getString((mPrefixNVS + "user").c_str(), default_mqtt_user);
  mqtt_password = prefs.getString((mPrefixNVS + "password").c_str(), default_mqtt_password);

  nomEquipement = prefs.getString((mPrefixNVS + "nom").c_str(), "MQTT");
  active = prefs.getBool((mPrefixNVS + "active").c_str(), true);
  prefs.end();
}

void CMqtt::saveToNVS() {
  prefs.begin(nvs_namespace, false);
  prefs.putString((mPrefixNVS + "server").c_str(), mqtt_server);
  prefs.putUShort((mPrefixNVS + "port").c_str(), mqtt_port);
  prefs.putString((mPrefixNVS + "user").c_str(), mqtt_user);
  prefs.putString((mPrefixNVS + "password").c_str(), mqtt_password);

  prefs.putString((mPrefixNVS + "nom").c_str(), nomEquipement);
  prefs.putBool((mPrefixNVS + "active").c_str(), active);
  prefs.end();
}

void CMqtt::loadFromWebServer(WebServer& server) {
  if (server.hasArg("mqtt_server")) mqtt_server = server.arg((mPrefixNVS + "server").c_str());
  if (server.hasArg("mqtt_port")) mqtt_port = server.arg((mPrefixNVS + "port").c_str()).toInt();
  if (server.hasArg("mqtt_user")) mqtt_user = server.arg((mPrefixNVS + "user").c_str());
  if (server.hasArg("mqtt_password")) mqtt_password = server.arg((mPrefixNVS + "password").c_str());

  if (server.hasArg((mPrefixNVS+"nom").c_str())) nomEquipement = server.arg((mPrefixNVS+"nom").c_str());
  if (server.hasArg((mPrefixNVS+"active").c_str())) active = true; else active = false;
}

void CMqtt::print() const {
  DBG(DBG_MQTT, "[MQTT]\n");
  DBG(DBG_MQTT, "  Nom          : %s\n", nomEquipement.c_str());
  DBG(DBG_MQTT, "  Actif        : %s\n", active ? "OUI" : "NON");
  DBG(DBG_MQTT, "  Server       : %s\n", mqtt_server.c_str());
  DBG(DBG_MQTT, "  Port         : %d\n", mqtt_port);
  DBG(DBG_MQTT, "  User         : %s\n", mqtt_user.c_str());
  DBG(DBG_MQTT, "  Password     : %s\n", mqtt_password.c_str());
}

String CMqtt::getHTML() {
  String html = "";
  html =  "<h2>MQTT</h2>"
    "<div class=\"row\">"
      "<div class=\"row\"><div><label>Nom</label><input type=\"text\" name=" + (mPrefixNVS+String("nom")) + " value=\"" + nomEquipement + "\"></div>"
      "<div class=\"checkbox-row\"><label>Actif</label><input type=\"checkbox\" name=" + (mPrefixNVS+"active") + " value=\"1\"" + String(active ? " checked" : "") + "></div></div>"
    "</div>"
    "<div class=\"row\">"
      "<div><label>MQTT Serveur" MARQUE_MQTT "</label><input type=\"text\" name=\"mqtt_server\" value=\"" + mqtt_server + "\"></div>"
      "<div><label>MQTT Port" MARQUE_MQTT "</label><input type=\"number\" name=\"mqtt_port\" value=\"" + String(mqtt_port) + "\"></div>"
    "</div>"
    "<div class=\"row\">"
      "<div><label>MQTT Utilisateur" MARQUE_MQTT "</label><input type=\"text\" name=\"mqtt_user\" value=\"" + mqtt_user + "\"></div>"
      "<div><label>MQTT Mot de passe" MARQUE_MQTT "</label><input type=\"password\" name=\"mqtt_password\" value=\"" + mqtt_password + "\"></div>"
    "</div>";


  return html;
}
