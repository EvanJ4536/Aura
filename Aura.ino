#include <Arduino.h>
#include "ESP8266WiFi.h"
#include <ESP8266WebServer.h>
#include <string.h>
extern "C" {
  #include "user_interface.h"
}

int beaconSpamStatus = 0;

int MAX_SSID_LENGTH = 32;

char beaconSpamSSIDs[25][33] = {};
int beaconSSIDsCtr = 0;

uint8_t beaconFrame[128] = { 0x80, 0x00, //Frame Control 
                    0x00, 0x00, //Duration
            /*4*/   0xff, 0xff, 0xff, 0xff, 0xff, 0xff, //Destination address 
            /*10*/  0x01, 0x02, 0x03, 0x04, 0x05, 0x06, //Source address - overwritten later
            /*16*/  0x01, 0x02, 0x03, 0x04, 0x05, 0x06, //BSSID - overwritten to the same as the source address
            /*22*/  0xc0, 0x6c, //Seq-ctl
            //Frame body starts here
            /*24*/  0x83, 0x51, 0xf7, 0x8f, 0x0f, 0x00, 0x00, 0x00, //timestamp - the number of microseconds the AP has been active
            /*32*/  0xFF, 0x00, //Beacon interval
            /*34*/  0x01, 0x04, //Capability info
            /* SSID */
            /*36*/  0x00
            };

uint8_t postSSID[13] = {0x01, 0x08, 0x82, 0x84, 0x8b, 0x96, 0x24, 0x30, 0x48, 0x6c, //supported rate
                0x03, 0x01, 0x04}; //DSSS (Current Channel)

//SERVER
const char* ssid = "Aura";
const char* password = "superSecure";

const int interval = 1000;
bool dialogue = false;
bool SSIDLengthError = false;
bool maxSSIDs = false;

IPAddress local_ip(192,168,1,1);
IPAddress gateway(192,168,1,1);
IPAddress subnet(255,255,255,0);

ESP8266WebServer server(80);

void setup() {
  Serial.begin(115200);
  delay(5000);
  Serial.println("SETUP STARTED");
  
  if (WiFi.softAP(ssid, password, 1, 1, 10)) {
    Serial.println("AP started");
  }
  else {
    Serial.println("AP failed to start.");
  }

  WiFi.softAPConfig(local_ip, gateway, subnet);

  server.on("/", handle_OnConnect);
  server.on("/BSON", handle_beaconSpamOn);
  server.on("/BSOFF", handle_beaconSpamOff);
  server.on("/ADD-SSID", handle_addSSID);
  server.on("/postForm", handle_postForm);
  server.onNotFound(handle_NotFound);

  server.begin();

  Serial.println(F("Started Web Server."));
}

void sendBeacon(char* newSSID) {
  byte channel = 1;
  wifi_set_channel(channel);

  int ssidLen = 0;

  ssidLen = strlen(newSSID);

  beaconFrame[37] = ssidLen;

  for(int i = 0; i < ssidLen; i++) {
    beaconFrame[38+i] = newSSID[i];
  }

  for(int i = 0; i < 12; i++) {
    beaconFrame[38 + ssidLen + i] = postSSID[i];
  }

  beaconFrame[50 + ssidLen] = channel;

  // Randomize SRC MAC
  beaconFrame[10] = beaconFrame[16] = random(256);
  beaconFrame[11] = beaconFrame[17] = random(256);
  beaconFrame[12] = beaconFrame[18] = random(256);
  beaconFrame[13] = beaconFrame[19] = random(256);
  beaconFrame[14] = beaconFrame[20] = random(256);
  beaconFrame[15] = beaconFrame[21] = random(256);

  int packetSize = 51 + ssidLen;

  wifi_send_pkt_freedom(beaconFrame, packetSize, 0);
  wifi_send_pkt_freedom(beaconFrame, packetSize, 0);
  wifi_send_pkt_freedom(beaconFrame, packetSize, 0);
  delay(3);
}

void loop() {
  unsigned long lastTime = millis();

  if ((millis() - lastTime) <= interval) {
    server.handleClient();
    if (beaconSpamStatus) {
      if (dialogue == false) {
        Serial.println(F("Sending Frames."));
        dialogue = true;
      }

      for (int i = 0; i < beaconSSIDsCtr; i++) {  
        sendBeacon(beaconSpamSSIDs[i]);
      }
    }
  }
  server.handleClient();
  yield();
}

// SERVER HANDLES
void handle_OnConnect()
{
  Serial.println("Home page requested");
  server.send(200, "text/html", SendHTML());
  Serial.println("Home page sent");
}

void handle_beaconSpamOn()
{
  Serial.println("Beacon Spam on requested.");
  beaconSpamStatus = 1;
  Serial.println("Beacon Spam Started.");
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", ""); 
}

void handle_beaconSpamOff()
{
  Serial.println("Beacon spam off requested.");
  beaconSpamStatus = 0;
  dialogue = false;
  Serial.println("Beacon Spam Stopped.");
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", ""); 
  
}

void handle_addSSID()
{
  Serial.println("Add SSID requested.");
  server.send(200, "text/html", addSSID_HTML()); 
}

void handle_postForm() {
  SSIDLengthError = false;
  maxSSIDs = false;
  String new_SSID = server.arg("new_SSID");

  //String c_str_new_SSID = new_SSID.c_str();
  if (new_SSID.length() > 32) {
    SSIDLengthError = true;
    server.send(200, "text/html", addSSID_HTML());
    return;
  }

  if (beaconSSIDsCtr >= 25) {
    maxSSIDs = true;
    server.send(200, "text/html", addSSID_HTML());
    return;
  }

  strcpy(beaconSpamSSIDs[beaconSSIDsCtr], new_SSID.c_str());
  beaconSSIDsCtr++;

  Serial.println("Length: " + String(beaconSSIDsCtr));
  for (int i = 0; i < beaconSSIDsCtr; i++) {
    Serial.println(String(beaconSpamSSIDs[i]));
  }

  server.send(200, "text/html", addSSID_HTML()); 
}

void handle_NotFound()
{
  server.send(404, "text/plain", "Not found");
}

String addSSID_HTML() {
  String ptr = "<!DOCTYPE html> <html>\n";
  ptr +="<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0, user-scalable=no\">\n";
  ptr +="<title>Aura</title>\n";
  ptr +="<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}\n";
  ptr +="body{margin-top: 50px;} h1 {color: #444444;margin: 50px auto 30px;} h3 {color: #444444;margin-bottom: 50px;}\n";
  ptr +=".button {display: block;width: 80px;background-color: #1abc9c;border: none;color: white;padding: 13px 30px;text-decoration: none;font-size: 25px;margin: 0px auto 35px;cursor: pointer;border-radius: 4px;}\n";
  ptr +=".button-on {background-color: #1abc9c;}\n";
  ptr +=".button-on:active {background-color: #16a085;}\n";
  ptr +=".button-off {background-color: #34495e;}\n";
  ptr +=".button-off:active {background-color: #2c3e50;}\n";
  ptr +="p {font-size: 14px;color: #888;margin-bottom: 10px;}\n";
  ptr +="</style>\n";
  ptr +="</head>\n";
  ptr +="<body>\n";
  ptr +="<h1>Aura</h1>\n";
  ptr +="<h3>Add SSID</h3>\n";
  ptr += "<p>Max length: 32 characters</p>";
  ptr += "<FORM METHOD=\"POST\"action=\"/postForm\">";
  if (SSIDLengthError) {
    ptr += "<p style=\"color: red;\">New SSID length too large.</p>";
  }
  if (maxSSIDs) {
    ptr += "<p style=\"color: red;\">SSID list full.</p>";
  }
  ptr += "<input type=\"text\" name=\"new_SSID\" value=\"\">";
  ptr += "<input type=\"submit\" value=\"Add\">";
  ptr += "</form>";

  for (int i = 0; i < beaconSSIDsCtr; i++) {
    ptr +="<p>" + String(beaconSpamSSIDs[i]) + "</p>";
  }

  ptr +="<a class=\"button button-home\" href=\"/\">Back</a>\n";

  ptr +="</body>\n";
  ptr +="</html>\n";

  return ptr;
}

String SendHTML()
{
  String ptr = "<!DOCTYPE html> <html>\n";
  ptr +="<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0, user-scalable=no\">\n";
  ptr +="<title>Aura</title>\n";
  ptr +="<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}\n";
  ptr +="body{margin-top: 50px;} h1 {color: #444444;margin: 50px auto 30px;} h3 {color: #444444;margin-bottom: 50px;}\n";
  ptr +=".button {display: block;width: 80px;background-color: #1abc9c;border: none;color: white;padding: 13px 30px;text-decoration: none;font-size: 25px;margin: 0px auto 35px;cursor: pointer;border-radius: 4px;}\n";
  ptr +=".button-on {background-color: #1abc9c;}\n";
  ptr +=".button-on:active {background-color: #16a085;}\n";
  ptr +=".button-off {background-color: #34495e;}\n";
  ptr +=".button-off:active {background-color: #2c3e50;}\n";
  ptr +="p {font-size: 14px;color: #888;margin-bottom: 10px;}\n";
  ptr +="</style>\n";
  ptr +="</head>\n";
  ptr +="<body>\n";
  ptr +="<h1>Aura</h1>\n";
  ptr +="<h3>Control Server</h3>\n";

  if(beaconSpamStatus == 1)
  {
    ptr +="<p>Custom Beacon Spam: ON</p><a class=\"button button-off\" href=\"/BSOFF\">Off</a>\n";
  }
  else
  {
    ptr +="<p>Custom Beacon Spam: OFF</p><a class=\"button button-on\" href=\"/BSON\">On</a>\n";
  }

  ptr +="<a class=\"button button-on\" href=\"/ADD-SSID\">+</a>\n";\

  for (int i = 0; i < beaconSSIDsCtr; i++) {
    ptr +="<p>" + String(beaconSpamSSIDs[i]) + "</p>";
  }

  ptr +="</body>\n";
  ptr +="</html>\n";

  return ptr;
}
