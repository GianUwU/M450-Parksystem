// Parksystem - Pico 2 (Schranken & Kamera-Simulation)
// Gian G (D24a)

#include <HTTPClient.h>
#include <Servo.h>
#include <WebServer.h>
#include <WiFi.h>

// Verbindet sich mit dem eigenen WLAN von Pico 1
const char *ssid = "Parkhaus-WLAN";
const char *password = "12345678";

// Feste IP von Pico 1 (Kasse) und eigene feste IP fuer Pico 2
const char *kasseIp = "192.168.42.1";
IPAddress localIp(192, 168, 42, 2);
IPAddress gateway(192, 168, 42, 1);
IPAddress subnet(255, 255, 255, 0);

// Servo Pins (SG90: rot -> VBUS, braun -> GND, orange -> GPIO)
const int PIN_EINFAHRT = 8;
const int PIN_AUSFAHRT = 9;

// Winkel fuer Schranke (je nach Montage des Servo-Arms)
const int WINKEL_ZU = 90;
const int WINKEL_AUF = 0;

WebServer server(80);
Servo schranke;

// Kennzeichen bereinigen
String bereinigeKennzeichen(String text) {
  text.trim();
  text.toUpperCase();
  return text;
}

// Einfache Pruefung: 2 Buchstaben + Leerzeichen + 1-6 Ziffern (z.B. LU 123456)
bool istGueltigesKennzeichen(String k) {
  k = bereinigeKennzeichen(k);
  if (k.length() < 4 || k.length() > 9)
    return false;
  if (!isAlpha(k[0]) || !isAlpha(k[1]))
    return false;
  if (k[2] != ' ')
    return false;

  for (unsigned int i = 3; i < k.length(); i++) {
    if (!isDigit(k[i]))
      return false;
  }
  return true;
}

// Schranke kurz oeffnen und nach 3 Sekunden wieder schliessen
void oeffneSchranke(int pin) {
  schranke.attach(pin, 500, 2400);
  schranke.write(WINKEL_AUF);
  delay(3000);
  schranke.write(WINKEL_ZU);
  delay(500);
  schranke.detach();
}

// Sendet das Kennzeichen per HTTP POST an Pico 1 (Kasse)
int sendeAnKasse(String pfad, String plate, String &antwortText) {
  WiFiClient client;
  HTTPClient http;

  String url = "http://" + String(kasseIp) + pfad;
  http.setTimeout(3000);
  http.begin(client, url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String encodedPlate = plate;
  encodedPlate.replace(" ", "%20");

  int code = http.POST("plate=" + encodedPlate);
  if (code > 0) {
    antwortText = http.getString();
  } else {
    antwortText = "Keine Verbindung zur Kasse (Pico 1)";
  }
  http.end();
  return code;
}

// Weboberflaeche fuer Kamera-Simulation anzeigen
void zeigeSeite(String meldung = "", bool fehler = false) {
  String html = "<!DOCTYPE html><html lang='de'><head><meta charset='UTF-8'>";
  html += "<title>Kamera-Simulation</title>";
  html += "<style>body{font-family:Arial,sans-serif;max-width:600px;margin:"
          "30px auto;padding:0 15px;}";
  html += "input,button{padding:8px;font-size:15px;} "
          ".box{background:#f4f4f4;padding:12px;margin:15px 0;}</style>";
  html += "</head><body>";

  html += "<h1>Parkhaus Kamera-Simulation (Pico 2)</h1>";

  if (meldung != "") {
    String farbe = fehler ? "red" : "green";
    html += "<div class='box' style='color:" + farbe + ";'><b>" + meldung +
            "</b></div>";
  }

  // Einfahrt
  html += "<div class='box'><h3>Einfahrt</h3>";
  html += "<form method='POST' action='/einfahrt'>";
  html += "<input type='text' name='plate' placeholder='z.B. LU 123456'> ";
  html += "<button type='submit'>Einfahren</button>";
  html += "</form></div>";

  // Ausfahrt
  html += "<div class='box'><h3>Ausfahrt</h3>";
  html += "<form method='POST' action='/ausfahrt'>";
  html += "<input type='text' name='plate' placeholder='z.B. LU 123456'> ";
  html += "<button type='submit'>Ausfahren</button>";
  html += "</form></div>";

  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleStartseite() { zeigeSeite(); }

void handleEinfahrt() {
  String plate =
      server.hasArg("plate") ? bereinigeKennzeichen(server.arg("plate")) : "";

  if (!istGueltigesKennzeichen(plate)) {
    zeigeSeite("Ungültiges Kennzeichen! Einfahrtsschranke bleibt zu.", true);
    return;
  }

  String antwort;
  int code = sendeAnKasse("/api/einfahrt", plate, antwort);

  if (code == 200) {
    zeigeSeite("Einfahrt OK (" + plate + "). Schranke öffnet!", false);
    oeffneSchranke(PIN_EINFAHRT);
  } else {
    zeigeSeite("Einfahrt abgelehnt: " + antwort, true);
  }
}

void handleAusfahrt() {
  String plate =
      server.hasArg("plate") ? bereinigeKennzeichen(server.arg("plate")) : "";

  if (!istGueltigesKennzeichen(plate)) {
    zeigeSeite("Ungültiges Kennzeichen! Ausfahrtsschranke bleibt zu.", true);
    return;
  }

  String antwort;
  int code = sendeAnKasse("/api/ausfahrt", plate, antwort);

  if (code == 200) {
    zeigeSeite("Bezahlung bestätigt (" + plate + "). Ausfahrtsschranke öffnet!",
               false);
    oeffneSchranke(PIN_AUSFAHRT);
  } else {
    zeigeSeite("Ausfahrt verweigert: " + antwort, true);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  WiFi.mode(WIFI_STA);
  WiFi.config(localIp, gateway, gateway, subnet);
  WiFi.begin(ssid, password);
  Serial.print("Verbinde mit Parkhaus-WLAN");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("\nVerbunden! Kamera-Simulation (Pico 2): http://" +
                 WiFi.localIP().toString());

  // Beide Schranken nach WLAN-Start einmal sicher schliessen
  schranke.attach(PIN_EINFAHRT, 500, 2400);
  schranke.write(WINKEL_ZU);
  delay(400);
  schranke.detach();

  schranke.attach(PIN_AUSFAHRT, 500, 2400);
  schranke.write(WINKEL_ZU);
  delay(400);
  schranke.detach();

  server.on("/", HTTP_GET, handleStartseite);
  server.on("/einfahrt", HTTP_POST, handleEinfahrt);
  server.on("/ausfahrt", HTTP_POST, handleAusfahrt);

  server.begin();
}

void loop() { server.handleClient(); }
