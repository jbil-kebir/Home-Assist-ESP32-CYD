#ifndef __MYECRAN_H__
#define __MYECRAN_H__

#include "global.h"
#include <vector>
#include <Preferences.h>
#include <WebServer.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "MyConfig.h"

#include "ecranConstantesPosition.h"
#include "MyBouton.h"
#include "MyBoutonActif.h"
#include "MyBoutonSerie.h"
#include "MyZoneMesure.h"
#include "MyZoneMesureDouble.h"
#include "MyZoneStatus.h"
#include "MyZoneStatusBas.h"
#include "MyZoneDateTime.h"
#include "MyZoneTitle.h"
#include "MyZoneMesureOnOff.h"
#include "MyZoneMesureCouleur.h"
#include "MyZoneAffichageIP.h"
#include "MyIPModule.h"

enum {
  BTN_PROJECTEUR_ACTIVE,
  BTN_PROJECTEUR_TOGGLE,
  BTN_GUIRLANDE_ACTIVE,
  BTN_GUIRLANDE_TOGGLE,
  BTN_CHAUFFAGE_ON_ACTIVE,
  BTN_CHAUFFAGE_ON,
  BTN_LUMIERE_CAVE_ACTIVE,
  BTN_LUMIERE_CAVE_TOGGLE,
  BTN_CHAUFFAGE_RDC_ACTIVE,
  BTN_CHAUFFAGE_RDC_TOGGLE,
  BTN_CHAUDIERE_ON_ACTIVE,
  BTN_CHAUDIERE_ON,
  BTN_CHAUDIERE_OFF_ACTIVE,
  BTN_CHAUDIERE_OFF,
  BTN_SERIE,
  _TOTAL_BTN_
};

class CEcran {
private:
  TFT_eSPI tft;
  XPT2046_Touchscreen touch;
  SPIClass touchSPI;
  CConfig& mConfig;
  CMyBouton   mBtnProjecteur,
              mBtnGuirlande,
              mBtnChauffageON,
              mBtnLumiereCave,   // Série 4
              mBtnChauffageRdc,
              mBtnChaudiereON,
              mBtnChaudiereOFF;

  CMyBoutonActif  mBtnProjecteurActif,
                  mBtnGuirlandeActif,
                  mBtnChauffageONActif,
                  mBtnLumiereCaveActif,   // Série 4
                  mBtnChauffageRdcActif,
                  mBtnChaudiereONActif,
                  mBtnChaudiereOFFActif;

  CMyBoutonSerie mBtnSeries;

  CZoneMesureDouble mZoneMesureOuest;   // ThCh1er (DHT20) : température + humidité + batterie
  CZoneMesure mZoneMesureEst;
  CZoneMesureDouble mZoneMesureCentre;  // ThSdb : température + humidité + batterie

  CZoneMesureDouble mZoneMesureDoubleOuest;
  CZoneMesureDouble mZoneMesureDoubleCentre;
  CZoneMesureDouble mZoneMesureDoubleEst;
  CZoneMesureDouble mZoneMesureDoubleBas;  // Série 4 : ThNomade (emplacement OUEST bas)

  CZoneMesureOnOff  mZoneFlotteur;
  CZoneMesureOnOff  mZoneTorNomade;

  CZoneMesureCouleur  mZoneCouleurSdb;

  CZoneMesureOnOff  mZoneHa1;   // Série 4 : état HA colonne droite ligne 1
  CZoneMesureOnOff  mZoneHa2;   // Série 4 : état HA colonne droite ligne 2

  CZoneStatus mZoneStatus;
  CZoneStatusBas mZoneStatusBas;
  CZoneDateTime mZoneDateTime;
  CZoneTitle  mZoneTitle;
  CZoneAffichageIP  mZoneAffichageIP;

  CMyBoutonBase *mListBoutonsPtr[_TOTAL_BTN_]; // Liste de pointeurs vers les boutons.

  bool mbEcranAllume;
  void setEcranAllume(bool allume); // Rétroéclairage + publication « ECRAN ALLUME / ETEINT » si l'état change
  // S'il y a plus de trois mesures à afficher, ces deux paramètres permettent de choisir la série à afficher
  unsigned char mucNbAffichagesMax = 1;
  unsigned char mucSerieAffichageEnCours = 1;

  unsigned long mulDernierTouch;

  Preferences prefs;
  const char* nvs_namespace = NVS_NAME_SPACE;
  String mPrefixNVS = "ecr_";  // Préfixe par défaut
  std::vector<CIPModule> *mvsControleurs=nullptr; // Liste des controleurs du réseau
  std::vector<CIPModule> *mvsEsclaves=nullptr; // Liste des modules capteurs et effecteurs (cartes ESP32 C3/S3)

public:
  CEcran(CConfig& cfg);
  const int32_t default_sleep_timeout = 300;  // -1 pour désactiver

  // Timeout avant écran de veille
  int32_t sleep_timeout = 300;
  const int8_t default_orientation_ecran = DEFAUT_ORIENTATION_ECRAN;  // Landscape inversé
  unsigned char mucOrientationEcran;

  void setPrefixNVS(const char* pr) {mPrefixNVS = pr;}

  void setup(const String pref, std::vector<CIPModule> *ctrl, std::vector<CIPModule> *escl);
  void loop();
  void drawMainInterface();

  void updateStatus(const String& msg, bool drawInterface=false, bool memorise=false);
  bool isTouched();
//  bool isTouched(int& x, int& y);
  int getPressedButton();

  void updateTitleWithIP(const String& ip);
  void updateAllStates();  // Nouvelle méthode pour afficher les 4 états
  unsigned char setOrientationEcran(unsigned char orientation=DEFAUT_ORIENTATION_ECRAN);
  unsigned char getOrientationEcran();
  void forceSleep();
  void forceWake();
  void desactiveChaudiere(bool bDrawInterface=true);
  void activeChaudiere(bool activ=true, bool bDrawInterface=true);
  void desactiveProjecteur(bool bDrawInterface=true);
  void activeProjecteur(bool activ=true, bool bDrawInterface=true);
  void desactiveGuirlande(bool bDrawInterface=true);
  void activeGuirlande(bool activ=true, bool bDrawInterface=true);
  void desactiveLumiereCave(bool bDrawInterface=true);
  void activeLumiereCave(bool activ=true, bool bDrawInterface=true);
  void desactiveChauffageRdc(bool bDrawInterface=true);
  void activeChauffageRdc(bool activ=true, bool bDrawInterface=true);
  void desactiveChauffageSb(bool bDrawInterface=true);
  void activeChauffageSb(bool activ=true, bool bDrawInterface=true);
  void setEtatPastilleChauffageSb(std::function<int()> f) { mBtnChauffageON.mfEtatPastille = f; } // Présence du C3
  void updatePastilleChauffageSb();
  // Jour / nuit de la cave sur le bouton Cave (série 4) : couleur de la pastille (voir CMyBouton::mfCouleurPastille)
  void setCouleurPastilleLumiereCave(std::function<int()> f) { mBtnLumiereCave.mfCouleurPastille = f; }
  // Même mesure pour la couleur du bouton Cave : jour = vert, nuit = rouge, inconnu = gris clair (voir CMyBouton::mfEtatMesure)
  void setEtatMesureLumiereCave(std::function<int()> f) { mBtnLumiereCave.mfEtatMesure = f; }
  void updatePastilleLumiereCave();
  void updateSleepTimeout(int32_t st);
  //String setLastStatusMessage(String& s);
  //String getLastStatusMessage();
  void print() const;
  void setSerieAffichageEnCours(unsigned char num);
  void serieAffichagePlusUn();

  void saveToNVS();
  void loadFromNVS();
  void setSleepTimeout(int32_t st);
  void loadFromWebServer (WebServer& server);
  String getHTML();

  int drawStatus(const String& msg, bool memorise=false);
 int drawStatus();

  int  remonteEcranSerieParMqtt();
  int  remonteOrientationEcranParMqtt();
  int  remonteVeilleEcranParMqtt();
  int  remonteEtatEcranParMqtt(); // « ECRAN ALLUME » / « ECRAN ETEINT » sur topic_config_state
  int  remonteStatusParMqtt(); // Appelle les 4 méthodes au-dessus

  void updateAppareilsDeMesure();
  void updateThermometreLocal();

  void updateRemoteDevice_DS18B20(const String& nom, float val);
  void updateRemoteBat_DS18B20(const String& nom, int etatBatterie, float val);

  void updateRemoteDevice_ThCh1er(const String& nom, float val);
  void updateRemoteDevice_ThCh1erH(const String& nom, float val);
  void updateRemoteBat_ThCh1er(const String& nom, int etatBatterie, float val);

  void updateRemoteDevice_ThSdb(const String& nom, float val);
  void updateRemoteDevice_ThSdbH(const String& nom, float val);
  void updateRemoteDevice_ThSdbDel(const String& nom, int val);
  void updateRemoteDevice_ChauffageSb(const String& nom, int val);
  void updateRemoteBat_ThSdb(const String& nom, int etatBatterie, float val);

  void updateRemoteDevice_ThCave(const String& nom, float val);
  void updateRemoteDevice_ThCaveH(const String& nom, float val);
  void updateRemoteDevice_ThCaveTor(const String& nom, int val);
  void updateRemoteBat_ThCave(const String& nom, int etatBatterie, float val);
  void updateRemoteJourNuit_ThCave(int eclairement, int etat);

  void updateRemoteDevice_ThNomade(const String& nom, float val);
  void updateRemoteDevice_ThNomadeH(const String& nom, float val);
  void updateRemoteDevice_ThNomadeTor(const String& nom, int val);
  void updateRemoteBat_ThNomade(const String& nom, int etatBatterie, float val);

  void updateRemoteDevice_NewNas(const String& nom, int val);
  void updateRemoteDevice_BigNas(const String& nom, int val);

  void updateSerie4();

  void updateRemoteDevice_ThRemise(const String& nom, float val);
  void updateRemoteDevice_ThRemiseH(const String& nom, float val);
  void updateRemoteBat_ThRemise(const String& nom, int etatBatterie, float val);

  void updateRemoteDevice_ThChRdc(const String& nom, float val);
  void updateRemoteDevice_ThChRdcH(const String& nom, float val);
  void updateRemoteBat_ThChRdc(const String& nom, int etatBatterie, float val);

  void updateDateHeure(const String& date, const String& heure);
  void updateDateHeure();
  void updateControleursEtEsclaves();

  #ifdef __CYD__   // Sans CYD, GPIO 21 = CS du CC1101
  void eteindreEcran() {pinMode(TFT_BL, OUTPUT); digitalWrite(TFT_BL, LOW);}
  void allumerEcran() {pinMode(TFT_BL, OUTPUT); digitalWrite(TFT_BL, HIGH); delay(200);}
  #endif
};

#endif // __MYECRAN_H__