#include "MobileWeb.h"
#include "MobilePage.h"
#include "Communication.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
namespace dungeon {
static WebServer server(80);
static Game* currentGame=nullptr;
static Communication* currentCommunication=nullptr;
static char networkName[32],networkPassword[20];
static String savedSsid,savedPassword;
static bool started=false,webStarted=false;
static bool apReady=false;
const char* mobileNetworkName() {return networkName;}
const char* mobileNetworkPassword() {return networkPassword;}
bool mobileWebReady() {return apReady && webStarted;}
void beginMobileWeb() {
 uint64_t mac=ESP.getEfuseMac();
 unsigned suffix=unsigned((mac>>24)&0xffffu);
 snprintf(networkName,sizeof(networkName),"InfiniteDungeon-%04X",suffix);
 snprintf(networkPassword,sizeof(networkPassword),"Dungeon%04X",suffix);
 Preferences prefs;
 if(prefs.begin("mobile",true)) {
  savedSsid=prefs.getString("ssid",""); savedPassword=prefs.getString("pass",""); prefs.end();
 }
 WiFi.mode(WIFI_AP_STA);
 apReady=WiFi.softAP(networkName,networkPassword);
 if(savedSsid.length()) WiFi.begin(savedSsid.c_str(),savedPassword.c_str());
 server.on("/",HTTP_GET,[]{server.send_P(200,"text/html; charset=utf-8",MobilePage);});
 server.on("/icon.svg",HTTP_GET,[]{
  server.send(200,"image/svg+xml","<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'><path fill='#352214' d='M0 0h64v64H0z'/><path fill='#d9aa58' d='M32 5 55 14v20L43 51 32 59 21 51 9 34V14z'/><path fill='#49301c' d='M32 12 49 19v14L39 47 32 52 25 47 15 33V19z'/><path fill='#f4cd78' d='M28 20h8v10h9v7h-9v10h-8V37h-9v-7h9z'/></svg>");
 });
 server.on("/manifest.webmanifest",HTTP_GET,[]{
  server.send(200,"application/manifest+json","{\"name\":\"Infinite Dungeon\",\"short_name\":\"Dungeon\",\"start_url\":\"/\",\"display\":\"standalone\",\"background_color\":\"#24180f\",\"theme_color\":\"#352214\",\"icons\":[{\"src\":\"/icon.svg\",\"sizes\":\"any\",\"type\":\"image/svg+xml\"}]}");
 });
 server.on("/api",HTTP_POST,[]{
  if(!currentGame || !currentCommunication || !server.hasArg("plain") || server.arg("plain").length()>511) {
   server.send(400,"application/json","{\"success\":false,\"error\":\"invalid_request\"}");return;
  }
  String body=server.arg("plain");
  String response=currentCommunication->dispatch(*currentGame,body.c_str());
  server.send(200,"application/json",response);
 });
 server.on("/connection",HTTP_GET,[]{
  String json="{\"connected\":";
  json+=WiFi.status()==WL_CONNECTED?"true":"false";
  json+=",\"ip\":\"";json+=WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():"";json+="\"}";
  server.send(200,"application/json",json);
 });
 server.on("/network",HTTP_POST,[]{
  String ssid=server.arg("ssid"),pass=server.arg("pass");
  if(!ssid.length() || ssid.length()>32 || pass.length()>63) {server.send(400,"text/plain","Dados invalidos");return;}
  Preferences prefs;
  if(!prefs.begin("mobile",false)) {server.send(500,"text/plain","Falha ao salvar");return;}
  prefs.putString("ssid",ssid);prefs.putString("pass",pass);prefs.end();
  savedSsid=ssid;savedPassword=pass;
  WiFi.disconnect(false,false);WiFi.begin(savedSsid.c_str(),savedPassword.c_str());
  server.send(200,"text/plain","Configuracao salva. Aguarde a conexao.");
 });
 server.begin(); webStarted=true; started=true;
}
void pollMobileWeb(Game& game,Communication& communication) {
 if(!started || !webStarted) return;
 currentGame=&game;currentCommunication=&communication;
 server.handleClient();
}
}
