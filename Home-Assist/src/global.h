#ifndef __GLOBAL_H__
#define __GLOBAL_H__

//------------------------------------------------------------------------------
// Journal web (http://<IP>/logs) : Serial est redirigé vers gSerialJournal, qui écrit
// sur le port série ET dans le journal (voir MyJournal.h, même fichier que Capteur et Relais-Lora).
// Arduino.h doit être inclus avant le #define (il déclare le vrai Serial).
// Les fichiers qui n'incluent pas global.h écrivent seulement sur le port série.
//------------------------------------------------------------------------------
#include <Arduino.h>
#include "MyJournal.h"
#ifdef Serial
#undef Serial
#endif
#define Serial gSerialJournal

//----------------------------------------------------------------------------
// Contrôleur principal (__LOCAL_MODE__) : le CC1101 et le capteur de température
// doivent être présents. CYD auxiliaire : tout est à distance.
// Choisi par le profil de compilation de platformio.ini :
//   cyd-principal, principal-sans-cyd -> __LOCAL_MODE__ ; cyd-aux (-DCYD_AUXILIAIRE) -> auxiliaire.
//----------------------------------------------------------------------------
#ifndef CYD_AUXILIAIRE
#define __LOCAL_MODE__
//----------------------------------------------------------------------------
// Switch pour le DS18B20 local. Voir plus loin la Pin
// Ne l'activer qu'en mode __LOCAL_MODE__
// Si la ligne est commentée en mode __LOCAL_MODE__, le thermomètre local
// est un DHT20 (I2C). Voir plus loin les pins SDA/SCL.
//----------------------------------------------------------------------------
// principal-sans-cyd (nouvelle carte, 24/12/2026) : DHT20 sur J3 (SDA 5, SCL 26).
//----------------------------------------------------------------------------
#ifndef SANS_CYD
#define __LOCAL_DS18B20__
#endif
#endif
//----------------------------------------------------------------------------
// Module à écran CYD : tous les profils sauf principal-sans-cyd (-DSANS_CYD).
//----------------------------------------------------------------------------
#ifndef SANS_CYD
#define __CYD__
#endif
#if defined(SANS_CYD) && defined(CYD_AUXILIAIRE)
#error "Un CYD auxiliaire a forcement un ecran : SANS_CYD et CYD_AUXILIAIRE sont incompatibles"
#endif
//----------------------------------------------------------------------------
// Si ce commutateur n'est pas commenté, il n'y a pas d'émission RF mais 
// tout le processus de commande est exécuté.
// Ce commutateur ne devrait pas être actif si __LOCAL_MODE__ ne l'est pas.
//
// Modif : un commutateur active les émissions pour la chaudière, l'autre pour les RCSwitch. 
// Cela permet de n'avoir que la chaudière ou que les RCS désactivés, selon les besoins.
//----------------------------------------------------------------------------
//#define DISABLE_EFFECTEUR_CHAUDIERE
//#define DISABLE_EFFECTEUR_RC_SWITCH
//----------------------------------------------------------------------------
// ESSAI_SANS_MQTT : aucune connexion MQTT (voir CMqtt::reconnect()), pour essayer la platine sans CYD pendant que le
// CYD principal est en service. Défini par le profil principal-sans-cyd-essai seulement, jamais ici.
//----------------------------------------------------------------------------
#if defined(ESSAI_SANS_MQTT) && !defined(SANS_CYD)
#error "ESSAI_SANS_MQTT est reserve au profil principal-sans-cyd-essai"
#endif

//----------------------------------------------------------------------------
// En mode __LOCAL_MODE__, si le DS18B20 n'est pas utilisé, le DHT20 est utilisé.
//----------------------------------------------------------------------------
#if defined(__LOCAL_MODE__) && !defined(__LOCAL_DS18B20__)
#define __LOCAL_DHT20__
#endif

//----------------------------------------------------------------------------
// En cas de perte de la configuration, décommenter la ligne suivante
// Les identifiants Wi-Fi / MQTT sont dans secret.h (exclu de Git).
//
// Une fois le Wifi connecté, connectez-vous par Web et reparamétrez les champs.
//----------------------------------------------------------------------------
//#define FORCE_CONNEXION_WIFI

#ifdef FORCE_CONNEXION_WIFI
// Identifiants dans secret.h (exclu de Git) ; modèle : secret.exemple.h
#if __has_include("secret.h")
  #include "secret.h"
#else
  #include "secret.exemple.h"
#endif
#endif

// Pins écran
#define XPT2046_IRQ 36
#define XPT2046_MOSI 32
#define XPT2046_MISO 39
#define XPT2046_CLK 25
#define XPT2046_CS 33

#define TFT_BL 21   // CYD seulement : sans CYD, GPIO 21 = CC1101_CS (ne jamais l'écrire, voir MyEcran)

#define LED_RED 4
#define LED_GREEN 16
#define LED_BLUE 17


#define LED_ON LOW
#define LED_OFF HIGH

#ifdef __LOCAL_MODE__

#define CC1101_GDO0 22
#ifdef __CYD__
#define CC1101_CS 27
#else
#define CC1101_CS 21   // Nouvelle carte sans CYD ; sur le CYD, GPIO 21 = rétroéclairage (TFT_BL)
#endif
#define CC1101_MOSI 23
#define CC1101_MISO 19
#define CC1101_SCK 18


// Thermomètre local : DS18B20 ou DHT20
#ifdef __LOCAL_DS18B20__
#define DEFAULT_DS18B20_PIN 5
#else
#define DEFAULT_DHT20_SDA_PIN 5
#define DEFAULT_DHT20_SCL_PIN 26
#endif

#define FREQUENCE 434.038

#endif // __LOCAL_MODE__




// Espace de nom pour l'enregistrement NVS
#define NVS_NAME_SPACE "ad200"

// Constantes pour la gestion des communications RF
// Identifiants capteurs
#define ID_NONE                 0
#define ID_CAPTEUR_TH_CAVE      1
#define ID_CAPTEUR_TH_SDB       2
#define ID_CAPTEUR_TH_CH_1ER    3
#define ID_CAPTEUR_TH_RDC       4
// Types de mesures
#define MESURE_TEMPERATURE  0
#define MESURE_HUMIDITE  1
#define MESURE_TENSIOIN  2


// Confirmation des trames des flotteurs (contrôleur principal, __LOCAL_MODE__) : « <nom> ACK » sur ce topic
#define TOPIC_CONFIRMATION_FLOTTEUR "home/thermometre/command"

// Capteur en retard / revenu (contrôleur principal, __LOCAL_MODE__) : publié retenu sur ce topic suivi du nom du capteur,
// « RETARD <date> <heure> » ou « OK <date> <heure> » (voir RemoteCapteurBase.h)
#define TOPIC_ALERTE_CAPTEUR "home/alerte/"
// Thermomètre local du contrôleur principal (ThCYD, DS18B20 ou DHT20) : en panne après ce nombre de lectures ratées
// d'affilée → WDG à l'écran et « RETARD » sur TOPIC_ALERTE_CAPTEUR (main_ds18b20.cpp) ; revenu à la 1re lecture réussie
#define LOCAL_THERMO_ECHECS_PANNE 3

// Délai d'alerte d'un capteur de nœud dont aucune annonce (« alerte:<s> ») n'a jamais été reçue (capteur ajouté,
// mémoire NVS vierge) : remplace le champ « Intervalle Watchdog » retiré de la page (CRemoteCapteurBase)
#define DELAI_ALERTE_DEFAUT_S 3600UL

// Version du logiciel
#define VERSION "4.9"
// Page Web (4.6) : signe ajouté au libellé des réglages qui ne s'appliquent pas à chaud. À tenir en accord avec
// empreintesReglages (MyWebServer.cpp), qui décide réellement du redémarrage ou de la reconnexion MQTT
#define MARQUE_REDEMARRAGE "<span class=\"mq-r\" title=\"Modification appliquée après un redémarrage\"> ↻</span>"
#define MARQUE_MQTT "<span class=\"mq-m\" title=\"Modification appliquée par une reconnexion MQTT, sans redémarrage\"> ⇄</span>"
#define LEGENDE_MARQUES "<span class=\"mq-r\">↻</span> redémarrage · <span class=\"mq-m\">⇄</span> reconnexion MQTT · sans signe : immédiat"
// Mode maintenance des appareils 433 MHz à nœud (Home-Assist 4.4, voir CRCDevice) : ordre retenu de Home Assistant
// « ON » / « OFF » (4.7 : plus d'heure de fin) sur le topic de maintenance du nœud ; état publié, retenu, par le
// CYD principal sur <topic>/etat. Guirlande : topic déduit du nœud de présence (home/conf<nœud>/maintenance).
#define TOPIC_MAINTENANCE_CHAUFFAGE_SB "home/confnoeud/maintenance"   // NoeudChauffageSdb (topics home/confnoeud/...)
// 4.7 : ordre « ON » / « OFF » sans heure de fin (« ON AAAA-MM-JJ HH:MM » des versions précédentes accepté, heure
// ignorée) : la maintenance dure jusqu'à l'OFF demandé par l'utilisateur (HA ne le publie que nœud visible)
// Commande MESURES aux thermomètres après le démarrage (CMqtt::prepareMesures) : attente des messages retenus de leurs
// topics de commande avant l'envoi (une commande de HA en attente n'est pas écrasée)
#define MESURES_ATTENTE_RETENUS_MS 3000UL
// Étiquette du firmware (MyOta.cpp) : la page /update refuse un fichier qui n'a pas celle du profil de l'appareil
// (un firmware de CYD auxiliaire ne peut pas remplacer celui du principal, et inversement)
#if defined(CYD_AUXILIAIRE)
#define ETIQUETTE_FIRMWARE "CYD-auxiliaire"
#elif defined(SANS_CYD)
#define ETIQUETTE_FIRMWARE "Principal-sans-CYD"
#else
#define ETIQUETTE_FIRMWARE "CYD-principal"
#endif


//----------------------------------------------------------------------------
// Système de debug par catégories (bitmask cumulatif)
// Usage dans main.cpp : gDebugFlags = DBG_MQTT | DBG_CAPTEURS;
// Modifiable en direct par les cases de la page /logs (non sauvegardé : valeur de main.cpp au redémarrage).
// Une trace DBG va sur Serial (donc dans le journal web) et est publiée sur MQTT home/log (MyLogger).
//----------------------------------------------------------------------------
#include <Arduino.h>
#include "MyLogger.h"

constexpr uint32_t DBG_NONE        = 0;
constexpr uint32_t DBG_MQTT        = 1 << 0;
constexpr uint32_t DBG_CAPTEURS    = 1 << 1;
constexpr uint32_t DBG_ACTIONNEURS = 1 << 2;
constexpr uint32_t DBG_CHAUDIERE   = 1 << 3;
constexpr uint32_t DBG_CONFIG      = 1 << 4;
constexpr uint32_t DBG_RESEAU      = 1 << 5;
constexpr uint32_t DBG_ECRAN       = 1 << 6;
constexpr uint32_t DBG_NOEUD       = 1 << 7; // Noeud chauffage SdB : séquence ON/OFF, présence
constexpr uint32_t DBG_ALL         = 0xFFFFFFFF;

extern uint32_t gDebugFlags;

// Macro principale (style printf)
#define DBG(cat, ...)   do { if (gDebugFlags & (cat)) { Serial.printf(__VA_ARGS__); gLogger.addf(__VA_ARGS__); } } while(0)
// Macro pour Serial.println(str) — ajoute \n automatiquement
#define DBGLN(cat, msg) do { if (gDebugFlags & (cat)) { Serial.println(msg); gLogger.add(String(msg).c_str()); } } while(0)

//----------------------------------------------------------------------------
// Sans CYD : pas d'écran. Rien ne doit être envoyé à un écran absent, jamais initialisé (ecran.* est appelé partout) :
// TFT_eSPI est remplacé par un « écran absent » dont les fonctions de dessin ne font rien.
//----------------------------------------------------------------------------
#ifdef SANS_CYD
#include <TFT_eSPI.h>   // Couleurs TFT_xxx
class CTftAbsent {
public:
  template <typename... A> void init(A&&...) {}
  template <typename... A> void setRotation(A&&...) {}
  template <typename... A> void fillScreen(A&&...) {}
  template <typename... A> void fillRect(A&&...) {}
  template <typename... A> void drawRect(A&&...) {}
  template <typename... A> void fillRoundRect(A&&...) {}
  template <typename... A> void drawRoundRect(A&&...) {}
  template <typename... A> void fillCircle(A&&...) {}
  template <typename... A> void setTextColor(A&&...) {}
  template <typename... A> int16_t drawString(A&&...) { return 0; }
  template <typename... A> int16_t drawCentreString(A&&...) { return 0; }
  template <typename... A> int16_t textWidth(A&&...) { return 0; }
  template <typename... A> int16_t fontHeight(A&&...) { return 0; }
};
#define TFT_eSPI CTftAbsent
#endif

#endif // __GLOBAL_H__
