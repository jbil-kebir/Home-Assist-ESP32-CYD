#include "CSauvegarde.h"
#include "global.h"
#include <nvs_flash.h>
#include <esp_random.h>
#include <esp_idf_version.h>
#include <ArduinoJson.h>
#include <algorithm>

CSauvegarde gSauvegarde;

static const char* const FINS_BROCHES[] = { SAUVEGARDE_FINS_BROCHES };
static const char* const FINS_ETATS[]   = { SAUVEGARDE_FINS_ETATS };
static const char* const CLES_ETATS[]   = { SAUVEGARDE_CLES_ETATS };
static const char* const MOTS_SECRETS[] = { SAUVEGARDE_MOTS_SECRETS };
static const char* const INTERCHANGEABLES[] = { SAUVEGARDE_INTERCHANGEABLES };
#ifndef __CYD__
static const char* const CLES_ECRAN[]   = { SAUVEGARDE_CLES_ECRAN };
#endif

//------------------------------------------------------------------------------
// Outils
//------------------------------------------------------------------------------
static const char* nomType(nvs_type_t t) {
  switch (t) {
    case NVS_TYPE_U8:  return "u8";   case NVS_TYPE_I8:  return "i8";
    case NVS_TYPE_U16: return "u16";  case NVS_TYPE_I16: return "i16";
    case NVS_TYPE_U32: return "u32";  case NVS_TYPE_I32: return "i32";
    case NVS_TYPE_U64: return "u64";  case NVS_TYPE_I64: return "i64";
    case NVS_TYPE_STR: return "str";  case NVS_TYPE_BLOB: return "blob";
    default: return "?";
  }
}

// Texte entre guillemets, échappé pour JSON (l'UTF-8 passe tel quel)
static String texteJson(const String& s) {
  String r = "\"";
  r.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { r += '\\'; r += c; }
    else if ((uint8_t)c < 0x20) {
      char buf[8];
      snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)(uint8_t)c);
      r += buf;
    }
    else r += c;
  }
  r += '"';
  return r;
}

static String texteHtml(const String& s) {
  String r = s;
  r.replace("&", "&amp;");
  r.replace("<", "&lt;");
  r.replace(">", "&gt;");
  return r;
}

// Partie d'un nom de fichier : lettres, chiffres et tirets seulement
static String texteFichier(const String& s) {
  String r;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    bool bOk = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (bOk) r += c;
    else if (r.length() && !r.endsWith("-")) r += '-';
  }
  while (r.endsWith("-")) r.remove(r.length() - 1);
  return r;
}

// Valeur d'une clé en JSON ; false si elle n'a pas pu être lue
static bool valeurJson(nvs_handle_t h, const char* cle, nvs_type_t type, String& sValeur) {
  switch (type) {
    case NVS_TYPE_U8:  { uint8_t  v; if (nvs_get_u8(h, cle, &v)  != ESP_OK) return false; sValeur = String((unsigned int)v); return true; }
    case NVS_TYPE_I8:  { int8_t   v; if (nvs_get_i8(h, cle, &v)  != ESP_OK) return false; sValeur = String((int)v); return true; }
    case NVS_TYPE_U16: { uint16_t v; if (nvs_get_u16(h, cle, &v) != ESP_OK) return false; sValeur = String((unsigned int)v); return true; }
    case NVS_TYPE_I16: { int16_t  v; if (nvs_get_i16(h, cle, &v) != ESP_OK) return false; sValeur = String((int)v); return true; }
    case NVS_TYPE_U32: { uint32_t v; if (nvs_get_u32(h, cle, &v) != ESP_OK) return false; sValeur = String((unsigned long)v); return true; }
    case NVS_TYPE_I32: { int32_t  v; if (nvs_get_i32(h, cle, &v) != ESP_OK) return false; sValeur = String((long)v); return true; }
    case NVS_TYPE_U64: {
      uint64_t v;
      if (nvs_get_u64(h, cle, &v) != ESP_OK) return false;
      char buf[24];
      snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
      sValeur = buf;
      return true;
    }
    case NVS_TYPE_I64: {
      int64_t v;
      if (nvs_get_i64(h, cle, &v) != ESP_OK) return false;
      char buf[24];
      snprintf(buf, sizeof(buf), "%lld", (long long)v);
      sValeur = buf;
      return true;
    }
    case NVS_TYPE_STR: {
      size_t lg = 0;                                   // zéro final compris
      if (nvs_get_str(h, cle, nullptr, &lg) != ESP_OK) return false;
      std::vector<char> buf(lg + 1, 0);
      if (nvs_get_str(h, cle, buf.data(), &lg) != ESP_OK) return false;
      sValeur = texteJson(String(buf.data()));
      return true;
    }
    case NVS_TYPE_BLOB: {
      size_t lg = 0;
      if (nvs_get_blob(h, cle, nullptr, &lg) != ESP_OK) return false;
      std::vector<uint8_t> buf(lg + 1, 0);
      if (nvs_get_blob(h, cle, buf.data(), &lg) != ESP_OK) return false;
      sValeur = "\"";
      for (size_t i = 0; i < lg; i++) {
        char hex[3];
        snprintf(hex, sizeof(hex), "%02x", (unsigned)buf[i]);
        sValeur += hex;
      }
      sValeur += "\"";
      return true;
    }
    default: return false;
  }
}

static nvs_type_t typeDepuisNom(const String& s) {
  static const nvs_type_t TYPES[] = { NVS_TYPE_U8, NVS_TYPE_I8, NVS_TYPE_U16, NVS_TYPE_I16, NVS_TYPE_U32, NVS_TYPE_I32,
                                      NVS_TYPE_U64, NVS_TYPE_I64, NVS_TYPE_STR, NVS_TYPE_BLOB };
  for (nvs_type_t t : TYPES) if (s == nomType(t)) return t;
  return NVS_TYPE_ANY;
}

static int chiffreHexa(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// Valeur du fichier, remise au format de valeurJson() pour être comparée ; false si elle ne convient pas au type
static bool valeurFichier(JsonVariantConst v, nvs_type_t type, String& sValeur) {
  int64_t iMin = 0, iMax = 0;
  switch (type) {
    case NVS_TYPE_U8:  iMax = UINT8_MAX;  break;
    case NVS_TYPE_U16: iMax = UINT16_MAX; break;
    case NVS_TYPE_U32: iMax = UINT32_MAX; break;
    case NVS_TYPE_I8:  iMin = INT8_MIN;  iMax = INT8_MAX;  break;
    case NVS_TYPE_I16: iMin = INT16_MIN; iMax = INT16_MAX; break;
    case NVS_TYPE_I32: iMin = INT32_MIN; iMax = INT32_MAX; break;
    case NVS_TYPE_I64: iMin = INT64_MIN; iMax = INT64_MAX; break;
    case NVS_TYPE_U64: {
      if (!v.is<uint64_t>()) return false;
      char buf[24];
      snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v.as<uint64_t>());
      sValeur = buf;
      return true;
    }
    case NVS_TYPE_STR:
      if (!v.is<const char*>()) return false;
      if (strlen(v.as<const char*>()) != v.as<JsonString>().size()) return false;   // caractère nul dans le texte
      sValeur = texteJson(String(v.as<const char*>()));
      return true;
    case NVS_TYPE_BLOB: {
      if (!v.is<const char*>()) return false;
      const char* s = v.as<const char*>();
      const size_t lg = strlen(s);
      if (lg == 0 || lg % 2) return false;
      for (size_t i = 0; i < lg; i++) if (chiffreHexa(s[i]) < 0) return false;
      sValeur = "\"" + String(s) + "\"";
      return true;
    }
    default: return false;
  }
  if (!v.is<int64_t>()) return false;
  const int64_t i = v.as<int64_t>();
  if (i < iMin || i > iMax) return false;
  char buf[24];
  snprintf(buf, sizeof(buf), "%lld", (long long)i);
  sValeur = buf;
  return true;
}

// Écriture d'une valeur déjà contrôlée par valeurFichier()
static esp_err_t ecritValeur(nvs_handle_t h, const char* cle, nvs_type_t type, JsonVariantConst v) {
  switch (type) {
    case NVS_TYPE_U8:  return nvs_set_u8(h, cle, (uint8_t)v.as<int64_t>());
    case NVS_TYPE_I8:  return nvs_set_i8(h, cle, (int8_t)v.as<int64_t>());
    case NVS_TYPE_U16: return nvs_set_u16(h, cle, (uint16_t)v.as<int64_t>());
    case NVS_TYPE_I16: return nvs_set_i16(h, cle, (int16_t)v.as<int64_t>());
    case NVS_TYPE_U32: return nvs_set_u32(h, cle, (uint32_t)v.as<int64_t>());
    case NVS_TYPE_I32: return nvs_set_i32(h, cle, (int32_t)v.as<int64_t>());
    case NVS_TYPE_U64: return nvs_set_u64(h, cle, v.as<uint64_t>());
    case NVS_TYPE_I64: return nvs_set_i64(h, cle, v.as<int64_t>());
    case NVS_TYPE_STR: return nvs_set_str(h, cle, v.as<const char*>());
    case NVS_TYPE_BLOB: {
      const char* s = v.as<const char*>();
      std::vector<uint8_t> buf(strlen(s) / 2);
      for (size_t i = 0; i < buf.size(); i++) buf[i] = (uint8_t)(chiffreHexa(s[2 * i]) * 16 + chiffreHexa(s[2 * i + 1]));
      return nvs_set_blob(h, cle, buf.data(), buf.size());
    }
    default: return ESP_ERR_INVALID_ARG;
  }
}

// Place occupée par une clé dans la NVS, en entrées (sValeur au format JSON : jamais plus court que la donnée)
static int nbEntrees(nvs_type_t type, const String& sValeur) {
  if (type == NVS_TYPE_STR)  return 1 + (sValeur.length() + 31) / 32;
  if (type == NVS_TYPE_BLOB) return 2 + (sValeur.length() / 2 + 31) / 32;
  return 1;
}

// Valeur lisible dans le tableau : un blob de 4 octets est un nombre à virgule (Preferences::putFloat)
static String valeurAffichee(nvs_type_t type, const String& sValeur) {
  if (type != NVS_TYPE_BLOB || sValeur.length() != 10) return texteHtml(sValeur);
  uint8_t o[4];
  for (int i = 0; i < 4; i++) o[i] = (uint8_t)(chiffreHexa(sValeur[1 + 2 * i]) * 16 + chiffreHexa(sValeur[2 + 2 * i]));
  float f;
  memcpy(&f, o, sizeof(f));
  return String(f, 3);
}

static bool appareilCompatible(const String& sAppareil) {
  if (sAppareil == ETIQUETTE_FIRMWARE) return true;
  bool bFichier = false, bCarte = false;
  for (const char* s : INTERCHANGEABLES) {
    if (sAppareil == s) bFichier = true;
    if (strcmp(ETIQUETTE_FIRMWARE, s) == 0) bCarte = true;
  }
  return bFichier && bCarte;
}

static String debutPage(const char* titre) {
  String html = F("<!DOCTYPE html><html lang='fr'><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width, initial-scale=1.0'><title>Sauvegarde</title>"
    "<style>body{font-family:Arial,sans-serif;max-width:700px;margin:20px auto;padding:20px;background:#f0f0f0;}"
    "h1{text-align:center;color:#333;}.bloc{background:#fff;border:1px solid #ddd;border-radius:6px;padding:10px 14px;margin:12px 0;overflow-x:auto;}"
    ".btn{padding:10px 22px;font-size:15px;color:white;border:none;border-radius:6px;text-decoration:none;"
    "display:inline-block;background:#6c757d;cursor:pointer;}.vert{background:#28a745;}.rouge{background:#dc3545;}"
    "table{border-collapse:collapse;font-size:13px;}td,th{border:1px solid #ddd;padding:3px 8px;text-align:left;}"
    ".alerte{color:#dc3545;}</style></head><body><h1>");
  html += titre;
  html += F("</h1>");
  return html;
}

//------------------------------------------------------------------------------
// CSauvegarde
//------------------------------------------------------------------------------
void CSauvegarde::begin(const char* espace, const char* motDePasse, const String& version,
                        std::function<String()> nom, std::function<String()> horodatage,
                        std::function<bool(const String&)> estObsolete) {
  msEspace = espace;
  msMotDePasse = motDePasse;
  msVersion = version;
  mNom = nom;
  mHorodatage = horodatage;
  mEstObsolete = estObsolete;
}

void CSauvegarde::ajoutePagesWeb(WebServer& server) {
  server.on("/config",        HTTP_GET, [this, &server]() { pageConfig(server); });
  server.on("/config/export", HTTP_GET, [this, &server]() { exporte(server); });
  server.on("/config/verifie", HTTP_POST, [this, &server]() { verifie(server); }, [this, &server]() { recoit(server); });
  server.on("/config/applique", HTTP_POST, [this, &server]() { applique(server); });
}

bool CSauvegarde::autorise(WebServer& server) {
  if (server.authenticate(SAUVEGARDE_UTILISATEUR, msMotDePasse.c_str())) return true;
  server.requestAuthentication();
  return false;
}

CSauvegarde::ETri CSauvegarde::trie(const String& cle) const {
  if (mEstObsolete && mEstObsolete(cle)) return TRI_OBSOLETE;
  for (const char* s : FINS_BROCHES) if (cle.endsWith(s)) return TRI_BROCHE;
  for (const char* s : FINS_ETATS)   if (cle.endsWith(s)) return TRI_ETAT;
  for (const char* s : CLES_ETATS)   if (cle == s) return TRI_ETAT;
  #ifndef __CYD__
  for (const char* s : CLES_ECRAN)   if (cle == s) return TRI_ECRAN;
  #endif
  String sMin = cle;
  sMin.toLowerCase();
  for (const char* s : MOTS_SECRETS) if (sMin.indexOf(s) >= 0) return TRI_SECRET;
  return TRI_REGLAGE;
}

const char* CSauvegarde::raisonTri(ETri tri) {
  switch (tri) {
    case TRI_BROCHE:   return "broche";
    case TRI_ETAT:     return "état en cours";
    case TRI_OBSOLETE: return "obsolète";
    case TRI_ECRAN:    return "carte sans écran";
    default:           return "";
  }
}

std::vector<CSauvegarde::SCle> CSauvegarde::listeCles() const {
  std::vector<SCle> cles;
  nvs_iterator_t it = NULL;
  // Parcours de la NVS : fonctions différentes selon la plateforme (IDF 5 : Relais-Lora ; IDF 4.4 : Home-Assist, Capteur)
  #if ESP_IDF_VERSION_MAJOR >= 5
  esp_err_t err = nvs_entry_find(NVS_DEFAULT_PART_NAME, msEspace.c_str(), NVS_TYPE_ANY, &it);
  while (err == ESP_OK && it != NULL) {
  #else
  it = nvs_entry_find(NVS_DEFAULT_PART_NAME, msEspace.c_str(), NVS_TYPE_ANY);
  while (it != NULL) {
  #endif
    nvs_entry_info_t info;
    nvs_entry_info(it, &info);
    String sCle(info.key);
    cles.push_back({sCle, info.type, trie(sCle)});
    #if ESP_IDF_VERSION_MAJOR >= 5
    err = nvs_entry_next(&it);
    #else
    it = nvs_entry_next(it);   // libère l'itérateur en fin de liste
    #endif
  }
  #if ESP_IDF_VERSION_MAJOR >= 5
  nvs_release_iterator(it);   // NULL accepté
  #endif
  std::sort(cles.begin(), cles.end(), [](const SCle& a, const SCle& b) { return a.nom < b.nom; });
  return cles;
}

// Page /config : résumé, case des mots de passe, bouton d'export, liste des clés laissées de côté
void CSauvegarde::pageConfig(WebServer& server) {
  if (!autorise(server)) return;
  std::vector<SCle> cles = listeCles();
  int nbReglages = 0, nbSecrets = 0;
  String sExclues;
  for (const SCle& c : cles) {
    if (c.tri == TRI_REGLAGE) { nbReglages++; continue; }
    if (c.tri == TRI_SECRET)  { nbSecrets++; continue; }
    sExclues += "<tr><td><code>" + texteHtml(c.nom) + "</code></td><td>" + raisonTri(c.tri) + "</td></tr>";
  }

  String html = debutPage("Sauvegarde de la configuration");
  html += F("<a href='/' class='btn'>Retour</a>");
  html += "<div class='bloc'><b>" + texteHtml(mNom ? mNom() : String("")) + "</b> (" ETIQUETTE_FIRMWARE "), version " + msVersion +
          "<br>" + String(nbReglages) + " réglages et " + String(nbSecrets) + " mots de passe en mémoire</div>";
  html += F("<div class='bloc'><h3>Exporter</h3><form action='/config/export' method='GET'>"
    "<p><label><input type='checkbox' name='mdp' value='1'> Inclure les mots de passe (Wi-Fi, MQTT)</label><br>"
    "<small class='alerte'>Ils seront écrits en clair dans le fichier : à garder en lieu sûr.</small></p>"
    "<button type='submit' class='btn vert'>Télécharger le fichier</button></form></div>"
    "<div class='bloc'><h3>Importer</h3><form action='/config/verifie' method='POST' enctype='multipart/form-data'>"
    "<p><input type='file' name='fichier' accept='.json' required></p>"
    "<button type='submit' class='btn'>Vérifier le fichier</button><br>"
    "<small>La vérification n'écrit rien : elle montre d'abord ce qui changerait. Exporter la configuration actuelle "
    "avant d'importer.</small></form></div>");
  if (sExclues.length())
    html += "<div class='bloc'><details><summary>Clés jamais exportées ni importées</summary><table>" + sExclues + "</table></details></div>";
  html += F("</body></html>");
  server.send(200, "text/html", html);
}

// Fichier JSON envoyé par morceaux. Lecture seule : la NVS est ouverte en NVS_READONLY
void CSauvegarde::exporte(WebServer& server) {
  if (!autorise(server)) return;
  const bool bSecrets = server.hasArg("mdp") && server.arg("mdp") == "1";
  nvs_handle_t h;
  if (nvs_open(msEspace.c_str(), NVS_READONLY, &h) != ESP_OK) {
    server.send(500, "text/plain; charset=utf-8", "Lecture de la mémoire NVS impossible : rien n'a été exporté");
    return;
  }
  std::vector<SCle> cles = listeCles();
  const String sNom = mNom ? mNom() : String("");
  const String sDate = mHorodatage ? mHorodatage() : String("");

  server.sendHeader("Content-Disposition", "attachment; filename=\"config_" + texteFichier(sNom) + "_" + texteFichier(sDate) +
                                           (bSecrets ? "_avec-mdp" : "") + ".json\"");
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");

  String s = "{\n\"format\":" + String(SAUVEGARDE_FORMAT) + ",\n\"type\":\"" SAUVEGARDE_TYPE "\""
             ",\n\"appareil\":\"" ETIQUETTE_FIRMWARE "\""
             ",\n\"nom\":" + texteJson(sNom) +
             ",\n\"version\":" + texteJson(msVersion) +
             ",\n\"date\":" + texteJson(sDate) +
             ",\n\"espace\":" + texteJson(msEspace) +
             ",\n\"mots_de_passe\":" + (bSecrets ? "true" : "false") +
             ",\n\"cles\":{";
  int nb = 0;
  String sErreurs;
  for (const SCle& c : cles) {
    if (c.tri != TRI_REGLAGE && !(c.tri == TRI_SECRET && bSecrets)) continue;
    String sValeur;
    if (!valeurJson(h, c.nom.c_str(), c.type, sValeur)) {
      sErreurs += (sErreurs.length() ? "," : "") + texteJson(c.nom);
      continue;
    }
    s += String(nb ? "," : "") + "\n" + texteJson(c.nom) + ":{\"t\":\"" + nomType(c.type) + "\",\"v\":" + sValeur + "}";
    nb++;
    if (s.length() > SAUVEGARDE_TAILLE_ENVOI) {
      server.sendContent(s);
      s = "";
    }
  }
  nvs_close(h);
  s += "\n},\n\"nb_cles\":" + String(nb) + ",\n\"erreurs\":[" + sErreurs + "],\n\"fin\":true\n}\n";
  server.sendContent(s);
  server.sendContent("");   // Fin de l'envoi par morceaux
  Serial.printf("[SAUVEGARDE] Export : %d clés, mots de passe %s%s\n", nb, bSecrets ? "inclus" : "exclus",
                sErreurs.length() ? ", clés illisibles (voir le fichier)" : "");
}

//------------------------------------------------------------------------------
// Import
//------------------------------------------------------------------------------
void CSauvegarde::oublieFichier() {
  std::string().swap(msFichier);   // Rend la mémoire
  msJeton = "";
  mbRecu = false;
}

void CSauvegarde::refuse(WebServer& server, const String& sRaison) {
  oublieFichier();
  Serial.println("[SAUVEGARDE] Import refusé : " + sRaison);
  server.send(400, "text/html", debutPage("Import refusé") + "<div class='bloc'><p class='alerte'><b>" + texteHtml(sRaison) +
              "</b></p><p>Rien n'a été modifié.</p></div><a href='/config' class='btn'>Retour</a></body></html>");
}

// Réception du fichier, par paquets (avant l'appel de verifie())
void CSauvegarde::recoit(WebServer& server) {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    oublieFichier();
    msErreurEnvoi = "";
    if (!server.authenticate(SAUVEGARDE_UTILISATEUR, msMotDePasse.c_str())) msErreurEnvoi = "mot de passe refusé";
  }
  else if (up.status == UPLOAD_FILE_WRITE) {
    if (msErreurEnvoi.length()) return;
    if (msFichier.size() + up.currentSize > SAUVEGARDE_TAILLE_MAX) {
      oublieFichier();
      msErreurEnvoi = "fichier trop gros : ce n'est pas une sauvegarde de configuration";
      return;
    }
    msFichier.append((const char*)up.buf, up.currentSize);
  }
  else if (up.status == UPLOAD_FILE_END) mbRecu = msErreurEnvoi.length() == 0;
  else if (up.status == UPLOAD_FILE_ABORTED) { oublieFichier(); msErreurEnvoi = "envoi interrompu"; }
}

// Contrôle complet du fichier et comparaison avec la carte. N'écrit rien. false : fichier refusé (sErreur)
bool CSauvegarde::analyse(SFichier& f, std::vector<SLigne>& lignes, String& sErreur) const {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, msFichier);
  if (err) { sErreur = String("fichier abîmé ou incomplet (") + err.c_str() + ")"; return false; }
  if (String(doc["type"] | "") != SAUVEGARDE_TYPE) { sErreur = "ce n'est pas une sauvegarde de configuration"; return false; }
  if ((doc["format"] | 0) != SAUVEGARDE_FORMAT) { sErreur = "format de fichier inconnu de cette version du programme"; return false; }
  if (!(doc["fin"] | false)) { sErreur = "fichier incomplet"; return false; }
  f.nom      = doc["nom"] | "";
  f.appareil = doc["appareil"] | "";
  f.version  = doc["version"] | "";
  f.date     = doc["date"] | "";
  f.secrets  = doc["mots_de_passe"] | false;
  f.nbErreurs = doc["erreurs"].size();
  if (!appareilCompatible(f.appareil)) {
    sErreur = "fichier d'un autre type de carte (" + f.appareil + "), carte actuelle : " ETIQUETTE_FIRMWARE;
    return false;
  }
  JsonObjectConst cles = doc["cles"];
  if (cles.isNull() || cles.size() == 0) { sErreur = "aucun réglage dans le fichier"; return false; }
  if ((doc["nb_cles"] | 0) != (int)cles.size()) { sErreur = "nombre de réglages différent de celui annoncé : fichier abîmé"; return false; }

  std::vector<SCle> presentes = listeCles();
  nvs_handle_t h;
  const bool bNvs = nvs_open(msEspace.c_str(), NVS_READONLY, &h) == ESP_OK;   // false : carte jamais configurée
  for (JsonPairConst p : cles) {
    SLigne l;
    l.cle = p.key().c_str();
    l.type = typeDepuisNom(String(p.value()["t"] | ""));
    l.tri = trie(l.cle);
    l.changeType = false;
    if (l.cle.length() == 0 || l.cle.length() > 15 || l.type == NVS_TYPE_ANY || !valeurFichier(p.value()["v"], l.type, l.nouveau)) {
      sErreur = "réglage invalide dans le fichier : " + l.cle;
      break;
    }
    l.etat = LIGNE_NOUVELLE;
    if (l.tri != TRI_REGLAGE && l.tri != TRI_SECRET) l.etat = LIGNE_IGNOREE;
    else {
      for (const SCle& c : presentes) {
        if (c.nom != l.cle) continue;
        l.changeType = (c.type != l.type);
        if (!bNvs || !valeurJson(h, c.nom.c_str(), c.type, l.actuel)) l.actuel = "?";
        l.etat = (!l.changeType && l.actuel == l.nouveau) ? LIGNE_IDENTIQUE : LIGNE_MODIFIEE;
        break;
      }
    }
    lignes.push_back(l);
  }
  if (bNvs) nvs_close(h);
  if (sErreur.length()) return false;

  // Place : chaque nouvelle valeur est écrite avant que l'ancienne soit effacée
  int nbNecessaires = 0;
  for (const SLigne& l : lignes)
    if (l.etat == LIGNE_MODIFIEE || l.etat == LIGNE_NOUVELLE) nbNecessaires += nbEntrees(l.type, l.nouveau);
  nvs_stats_t st;
  if (nvs_get_stats(NULL, &st) != ESP_OK || (int)st.free_entries - SAUVEGARDE_NVS_RESERVE < nbNecessaires) {
    sErreur = "place insuffisante dans la mémoire des réglages (" + String(nbNecessaires) + " entrées nécessaires)";
    return false;
  }
  return true;
}

// Tableau actuel / nouveau. Rien n'est écrit
void CSauvegarde::verifie(WebServer& server) {
  if (!server.authenticate(SAUVEGARDE_UTILISATEUR, msMotDePasse.c_str())) {
    oublieFichier();
    server.requestAuthentication();
    return;
  }
  if (msErreurEnvoi.length()) { String s = msErreurEnvoi; msErreurEnvoi = ""; refuse(server, s); return; }
  if (!mbRecu || msFichier.empty()) { refuse(server, "aucun fichier reçu"); return; }
  mbRecu = false;

  SFichier f;
  std::vector<SLigne> lignes;
  String sErreur;
  if (!analyse(f, lignes, sErreur)) { refuse(server, sErreur); return; }

  int nbIdentiques = 0, nbChangees = 0;
  String sAlertes;
  for (const SLigne& l : lignes) {
    if (l.etat == LIGNE_IDENTIQUE) nbIdentiques++;
    if (l.etat != LIGNE_MODIFIEE && l.etat != LIGNE_NOUVELLE) continue;
    nbChangees++;
    // Nouveau réseau Wi-Fi sans son mot de passe : la carte ne serait plus joignable
    if (l.cle.endsWith("_ssid") && l.nouveau.length() > 2) {
      const String sPass = l.cle.substring(0, l.cle.length() - 4) + "password";
      bool bPass = false;
      for (const SLigne& m : lignes) if (m.cle == sPass) bPass = true;
      if (!bPass) sAlertes += "<p class='alerte'><b>Le réseau Wi-Fi change (" + texteHtml(l.cle) + ") mais son mot de passe n'est pas "
                              "dans le fichier : la carte risque de ne plus se connecter.</b></p>";
    }
  }
  if (f.nbErreurs) sAlertes += "<p class='alerte'>" + String(f.nbErreurs) + " réglage(s) n'avaient pas pu être lus à l'export.</p>";

  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");
  String s = debutPage("Vérification du fichier");
  s += "<div class='bloc'>Fichier : <b>" + texteHtml(f.nom) + "</b> (" + texteHtml(f.appareil) + "), version " + texteHtml(f.version) +
       ", " + texteHtml(f.date) + "<br>Cette carte : <b>" + texteHtml(mNom ? mNom() : String("")) + "</b> (" ETIQUETTE_FIRMWARE
       "), version " + msVersion + "<br>Mots de passe : " + (f.secrets ? "dans le fichier" : "absents du fichier, ceux de la carte sont gardés") +
       "<p><b>" + String(nbChangees) + " réglage(s) à changer</b>, " + String(nbIdentiques) + " identique(s). Rien n'est encore écrit.</p>" +
       sAlertes + "</div>";
  if (nbChangees) {
    s += F("<div class='bloc'><table><tr><th>Réglage</th><th>Actuel</th><th>Nouveau</th></tr>");
    for (const SLigne& l : lignes) {
      if (l.etat != LIGNE_MODIFIEE && l.etat != LIGNE_NOUVELLE) continue;
      const bool bSecret = l.tri == TRI_SECRET;
      s += "<tr><td><code>" + texteHtml(l.cle) + "</code></td><td>" +
           (l.etat == LIGNE_NOUVELLE ? String("(absent)") : bSecret ? String("••••") : l.changeType ? texteHtml(l.actuel) + " (autre type)"
                                                                                       : valeurAffichee(l.type, l.actuel)) +
           "</td><td>" + (bSecret ? String("•••• (différent)") : valeurAffichee(l.type, l.nouveau)) + "</td></tr>";
      if (s.length() > SAUVEGARDE_TAILLE_ENVOI) { server.sendContent(s); s = ""; }
    }
    s += F("</table></div>");
  }
  // Clés laissées de côté, et clés de la carte absentes du fichier (gardées)
  String sIgnorees, sGardees;
  for (const SLigne& l : lignes)
    if (l.etat == LIGNE_IGNOREE) sIgnorees += "<tr><td><code>" + texteHtml(l.cle) + "</code></td><td>" + raisonTri(l.tri) + "</td></tr>";
  for (const SCle& c : listeCles()) {
    if (c.tri != TRI_REGLAGE && !(c.tri == TRI_SECRET && f.secrets)) continue;
    bool bDansFichier = false;
    for (const SLigne& l : lignes) if (l.cle == c.nom) { bDansFichier = true; break; }
    if (!bDansFichier) sGardees += "<tr><td><code>" + texteHtml(c.nom) + "</code></td></tr>";
  }
  if (sIgnorees.length()) s += "<div class='bloc'><details><summary>Dans le fichier, non importés</summary><table>" + sIgnorees + "</table></details></div>";
  if (sGardees.length()) s += "<div class='bloc'><details><summary>Absents du fichier : la carte garde sa valeur</summary><table>" + sGardees + "</table></details></div>";
  if (nbChangees) {
    msJeton = String(esp_random(), HEX) + String(esp_random(), HEX);
    mulVerifie = millis();
    s += "<div class='bloc'><p class='alerte'>Si ce fichier vient d'une autre carte, <b>éteindre cette autre carte avant d'appliquer</b> : "
         "deux cartes de même rôle ne doivent pas fonctionner ensemble.</p><form action='/config/applique' method='POST'>"
         "<input type='hidden' name='jeton' value='" + msJeton + "'>"
         "<button type='submit' class='btn rouge'>Appliquer et redémarrer</button> <a href='/config' class='btn'>Annuler</a></form></div>";
  }
  else {
    oublieFichier();
    s += F("<a href='/config' class='btn'>Retour</a>");
  }
  s += F("</body></html>");
  server.sendContent(s);
  server.sendContent("");
}

// Écriture, relecture, redémarrage
void CSauvegarde::applique(WebServer& server) {
  if (!autorise(server)) return;
  if (msJeton.length() == 0 || server.arg("jeton") != msJeton || millis() - mulVerifie > SAUVEGARDE_DELAI_APPLICATION_MS) {
    refuse(server, "vérification trop ancienne ou déjà utilisée : recommencer");
    return;
  }
  SFichier f;
  std::vector<SLigne> lignes;
  String sErreur;
  if (!analyse(f, lignes, sErreur)) { refuse(server, sErreur); return; }
  JsonDocument doc;
  if (deserializeJson(doc, msFichier)) { refuse(server, "mémoire insuffisante"); return; }
  nvs_handle_t h;
  if (nvs_open(msEspace.c_str(), NVS_READWRITE, &h) != ESP_OK) { refuse(server, "mémoire des réglages inaccessible"); return; }

  int nbEcrits = 0;
  String sEchecs;
  for (const SLigne& l : lignes) {
    if (l.etat != LIGNE_MODIFIEE && l.etat != LIGNE_NOUVELLE) continue;
    if (l.changeType) nvs_erase_key(h, l.cle.c_str());
    String sRelu;
    if (ecritValeur(h, l.cle.c_str(), l.type, doc["cles"][l.cle]["v"]) == ESP_OK && nvs_commit(h) == ESP_OK &&
        valeurJson(h, l.cle.c_str(), l.type, sRelu) && sRelu == l.nouveau) nbEcrits++;
    else sEchecs += " " + l.cle;
  }
  nvs_close(h);
  oublieFichier();
  Serial.println("[SAUVEGARDE] Import : " + String(nbEcrits) + " réglages écrits et relus" +
                 (sEchecs.length() ? ", ÉCHECS :" + sEchecs : String("")));
  server.send(sEchecs.length() ? 500 : 200, "text/html", debutPage(sEchecs.length() ? "Import incomplet" : "Import terminé") +
              "<div class='bloc'><p><b>" + String(nbEcrits) + " réglage(s) écrit(s) et relu(s).</b></p>" +
              (sEchecs.length() ? "<p class='alerte'>Échecs :" + texteHtml(sEchecs) + ". Refaire l'import après le redémarrage.</p>" : String("")) +
              "<p>La carte redémarre. Si son Wi-Fi a changé, son adresse peut être différente.</p></div>"
              "<a href='/config' class='btn'>Retour</a></body></html>");
  delay(500);
  ESP.restart();
}
