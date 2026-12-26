#ifndef __CSAUVEGARDE_H__
#define __CSAUVEGARDE_H__

#include <Arduino.h>
#include <functional>
#include <string>
#include <vector>
#include <WebServer.h>
#include <nvs.h>

//------------------------------------------------------------------------------
// Sauvegarde de la configuration (24/12/2026) : page /config, protégée par le mot de passe de /update.
// EXPORT : lecture seule de la NVS.
// IMPORT (26/12/2026), en deux temps :
//   1) /config/verifie : fichier contrôlé en entier (complet, bon type de carte, types et valeurs), puis tableau
//      actuel / nouveau. Rien n'est écrit ;
//   2) /config/applique : même contrôle refait, clés écrites puis relues, redémarrage aussitôt (sinon le programme
//      pourrait réécrire ses anciens réglages, encore en mémoire vive).
// Clés de la carte absentes du fichier : gardées. Broches, états en cours, clés obsolètes : jamais importés.
// Module sans dépendance au reste du programme (sauf ETIQUETTE_FIRMWARE et __CYD__, global.h) : copie identique dans
// Home-Assist et Relais-Lora (comme MyOta), toute correction est à reporter dans l'autre. Prévu ensuite pour Capteur.
//
// Fichier JSON produit :
//   { "format":1, "type":"pilotage-config", "appareil":"CYD-principal", "nom":"…", "version":"4.8", "date":"…",
//     "espace":"ad200", "mots_de_passe":false,
//     "cles": { "<clé>":{"t":"u8","v":1}, "<clé>":{"t":"str","v":"…"}, "<clé>":{"t":"blob","v":"<hexadécimal>"} … },
//     "nb_cles":123, "erreurs":[], "fin":true }
// t = type exact de la NVS (float de Preferences = blob de 4 octets, exporté en hexadécimal, sans perte).
// « fin » absent = fichier tronqué ; « erreurs » = clés illisibles.
//------------------------------------------------------------------------------
#define SAUVEGARDE_FORMAT       1
#define SAUVEGARDE_TYPE         "pilotage-config"
#define SAUVEGARDE_UTILISATEUR  "ota"      // Même identifiant que /update (MyOta.cpp)
#define SAUVEGARDE_TAILLE_ENVOI 1000       // Octets accumulés avant l'envoi d'un morceau (tas limité)

// Clés jamais exportées, d'après la fin de leur nom (les clés sont préfixées par module)
#define SAUVEGARDE_FINS_BROCHES "_pin", "_sda", "_scl"                    // liées à la carte
#define SAUVEGARDE_FINS_ETATS   "_st", "boiler_state", "chaud_cmd",       /* état et dernière commande */ \
                                "mnton", "mntav", "mntfin",               /* maintenance des appareils 433 MHz */ \
                                "wkFDS", "dtSom", "dtRev"                 /* sommeil : CYD auxiliaire, relais */
#define SAUVEGARDE_CLES_ETATS   "aff"                                     // nom exact : série affichée en cours
// Mots de passe, d'après leur nom en minuscules (même règle que la page /nvs) : exportés seulement si demandé
#define SAUVEGARDE_MOTS_SECRETS "pass", "pwd"
// Réglages de l'écran (MyEcran) : laissés de côté sur une carte sans écran
#define SAUVEGARDE_CLES_ECRAN   "sleep_timeout", "or_ecran", "aff_max"
// Cartes de même rôle, dont les configurations sont interchangeables (étiquettes ETIQUETTE_FIRMWARE)
#define SAUVEGARDE_INTERCHANGEABLES "CYD-principal", "Principal-sans-CYD"
#define SAUVEGARDE_TAILLE_MAX    32768       // Octets : fichier plus gros refusé
#define SAUVEGARDE_DELAI_APPLICATION_MS 600000UL // Fichier vérifié mais pas appliqué : oublié après ce délai
#define SAUVEGARDE_NVS_RESERVE   126         // Entrées de la page que la NVS garde pour se réorganiser

class CSauvegarde {
public:
  // espace : espace de noms NVS du programme ; nom() et horodatage() : lus au moment de l'export ;
  // estObsolete(clé) : clé qu'aucune version actuelle du programme ne lit (non exportée)
  void begin(const char* espace, const char* motDePasse, const String& version,
             std::function<String()> nom, std::function<String()> horodatage,
             std::function<bool(const String&)> estObsolete);
  void ajoutePagesWeb(WebServer& server);   // /config (page), /config/export, /config/verifie, /config/applique

private:
  enum ETri { TRI_REGLAGE, TRI_SECRET, TRI_BROCHE, TRI_ETAT, TRI_OBSOLETE, TRI_ECRAN };
  struct SCle { String nom; nvs_type_t type; ETri tri; };
  enum ELigne { LIGNE_IDENTIQUE, LIGNE_MODIFIEE, LIGNE_NOUVELLE, LIGNE_IGNOREE };
  struct SLigne {            // Une clé du fichier comparée à celle de la carte (valeurs au format JSON)
    String cle; nvs_type_t type; ETri tri; ELigne etat;
    String actuel, nouveau;
    bool   changeType;       // Présente sur la carte avec un autre type : effacée avant l'écriture
  };
  struct SFichier { String nom, appareil, version, date; bool secrets = false; int nbErreurs = 0; };

  String msEspace, msMotDePasse, msVersion;
  std::function<String()> mNom;
  std::function<String()> mHorodatage;
  std::function<bool(const String&)> mEstObsolete;

  bool autorise(WebServer& server);
  ETri trie(const String& cle) const;
  static const char* raisonTri(ETri tri);   // Pourquoi une clé est laissée de côté
  std::vector<SCle> listeCles() const;      // Clés de l'espace de noms, triées par nom
  void pageConfig(WebServer& server);
  void exporte(WebServer& server);

  // Import
  std::string msFichier;                    // Fichier reçu, gardé entre la vérification et l'application
  String msErreurEnvoi, msJeton;
  bool mbRecu = false;
  unsigned long mulVerifie = 0;
  void oublieFichier();
  void recoit(WebServer& server);
  bool analyse(SFichier& f, std::vector<SLigne>& lignes, String& sErreur) const;
  void verifie(WebServer& server);
  void applique(WebServer& server);
  void refuse(WebServer& server, const String& sRaison);
};

extern CSauvegarde gSauvegarde;

#endif // __CSAUVEGARDE_H__
