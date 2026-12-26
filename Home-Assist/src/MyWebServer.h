#ifndef MYWEBSERVER_H
#define MYWEBSERVER_H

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
  CEcran& ecran;
  CMqtt&  mqtt;
  CWifi *mWifi = nullptr;

  void handleForceOn();
  void handleForceOff();
  void handleToggleP();
  void handleToggleG();
  void handleChauffageSb();
  void handleRoot();
  void handleSave();
  void handleReboot();   // Bouton « Redémarrer » de la page (Home-Assist 4.6)
  void handleNotFound();
  void handleLogs();
  void handleLogsData();
  void handleLogsClear();
  void handleLogsDbg();   // Cases des catégories DBG de la page /logs
  void handleNvs();       // Occupation de la NVS et liste des clés
  void handleNvsPurge();  // Bouton de /nvs : suppression des clés obsolètes

public:
  MyWebServer(CConfig& cfg, CEcran& ecr, CMqtt& mq, CWifi *wifi) : server(80), config(cfg), ecran(ecr), mqtt(mq), mWifi(wifi)/*, rcSwitch(rc)*/ {}

  void setup();
  void loop();
  static bool estCleObsolete(const String& cle);   // Clé supprimée par le bouton de /nvs (exclue aussi de l'export, CSauvegarde)
  WebServer& serveur() { return server; }   // Pages ajoutées par d'autres modules (MyOta : /update)
};

#endif