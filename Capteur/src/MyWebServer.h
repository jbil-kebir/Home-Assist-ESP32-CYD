#ifndef MYWEBSERVER_H
#define MYWEBSERVER_H

#include "global.h"
#include <WiFi.h>
#include <WebServer.h>
#include "MyWifi.h"  // Ta classe config
#include "MyMqtt.h"  // Ta classe config
#include "MyConfig.h"  // Ta classe config

class CMyRCSwitch;
class CWifi;

class MyWebServer {
private:
  WebServer server;
  CConfig& config;
  // 5.5 : nuls pour un nœud LoRa seul en maintenance (pas de Wi-Fi configurable ni de MQTT) : sections absentes de la page
  #ifndef __DESACTIVE_ENVOI_MQTT__
  CMqtt*  mMqtt = nullptr;
  #endif
  CWifi *mWifi = nullptr;

  void handleRoot();
  void handleSave();
  void handleReboot();   // Bouton « Redémarrer » de la page (Capteur 5.3)
  void handleNotFound();
  void handleLogs();      // Journal (voir MyJournal.h)
  void handleLogsData();
  void handleLogsClear();

public:
  #ifndef __DESACTIVE_ENVOI_MQTT__
  MyWebServer(CConfig& cfg, CMqtt& mq, CWifi *wifi) : server(80), config(cfg), mMqtt(&mq), mWifi(wifi) {}
  #else
  MyWebServer(CConfig& cfg, CWifi *wifi) : server(80), config(cfg), mWifi(wifi) {}
  #endif
  // 5.5 : nœud LoRa seul en maintenance : page de configuration des réglages du nœud et des capteurs (sans Wi-Fi ni MQTT)
  explicit MyWebServer(CConfig& cfg) : server(80), config(cfg) {}
  
  void setup();
  void loop();
  WebServer& serveur() { return server; }   // Pages ajoutées par d'autres modules (MyOta : /update)
};

#endif