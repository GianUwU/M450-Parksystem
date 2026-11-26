// Parksystem - Pico 1 (Kasse)
// Gian G (D24a)

#include <WiFi.h>
#include <WebServer.h>

// WLAN Daten (muss 2.4 GHz sein)
const char* ssid = "DEIN_WLAN_NAME";
const char* password = "DEIN_WLAN_PASSWORT";

// Preis pro angefangene Minute in Franken
const int PREIS_PRO_MINUTE = 1;

WebServer server(80);

struct Fahrzeug {
  String kennzeichen;
  unsigned long einfahrtszeit; // in Millisekunden (millis)
  bool bezahlt;
  bool aktiv;
};

const int MAX_AUTOS = 20;
Fahrzeug autos[MAX_AUTOS];

// Kennzeichen bereinigen (Grossbuchstaben, Leerzeichen am Rand weg)
String bereinigeKennzeichen(String text) {
  text.trim();
  text.toUpperCase();
  return text;
}

// Einfache Pruefung: z.B. "LU 123456" (2 Buchstaben, Leerzeichen, 1-6 Zahlen)
bool istGueltigesKennzeichen(String k) {
  k = bereinigeKennzeichen(k);
  if (k.length() < 4 || k.length() > 9) return false;
  if (!isAlpha(k[0]) || !isAlpha(k[1])) return false;
  if (k[2] != ' ') return false;

  for (unsigned int i = 3; i < k.length(); i++) {
    if (!isDigit(k[i])) return false;
  }
  return true;
}

// Sucht ein aktives Fahrzeug im Array, gibt Index oder -1 zurueck
int findeAuto(String k) {
  k = bereinigeKennzeichen(k);
  for (int i = 0; i < MAX_AUTOS; i++) {
    if (autos[i].aktiv && autos[i].kennzeichen == k) {
      return i;
    }
  }
  return -1;
}

// Berechnet die Gebuehr in CHF anhand der Parkdauer
int berechneGebuehr(unsigned long einfahrtMs) {
  unsigned long dauerMs = millis() - einfahrtMs;
  int minuten = (dauerMs / 60000) + 1; // jede angefangene Minute zaehlt
  return minuten * PREIS_PRO_MINUTE;
}

// Kassen-Weboberflaeche anzeigen
void zeigeKasse(String meldung = "", String gesuchtesKennzeichen = "") {
  String html = "<!DOCTYPE html><html lang='de'><head><meta charset='UTF-8'>";
  html += "<title>Parkhaus Kasse</title>";
  html += "<style>body{font-family:Arial,sans-serif;max-width:650px;margin:30px auto;padding:0 15px;}";
  html += "input,button{padding:8px;font-size:15px;} table{width:100%;border-collapse:collapse;margin-top:15px;}";
  html += "th,td{border:1px solid #ccc;padding:8px;text-align:left;} .box{background:#f4f4f4;padding:12px;margin:15px 0;}</style>";
  html += "</head><body>";

  html += "<h1>Parkhaus Kasse (Pico 1)</h1>";
  html += "<p>Tarif: CHF " + String(PREIS_PRO_MINUTE) + ".00 pro angefangene Minute</p>";

  if (meldung != "") {
    html += "<div class='box'><b>" + meldung + "</b></div>";
  }

  // Formular zum Abfragen
  html += "<h3>Parkgebuehr abfragen</h3>";
  html += "<form method='GET' action='/'>";
  html += "<input type='text' name='plate' placeholder='z.B. LU 123456' value='" + gesuchtesKennzeichen + "'> ";
  html += "<button type='submit'>Gebuehr berechnen</button>";
  html += "</form>";

  // Falls ein Kennzeichen gesucht wurde
  if (gesuchtesKennzeichen != "") {
    int idx = findeAuto(gesuchtesKennzeichen);
    if (idx == -1) {
      html += "<p style='color:red;'>Kennzeichen nicht gefunden.</p>";
    } else {
      unsigned long sekunden = (millis() - autos[idx].einfahrtszeit) / 1000;
      int gebuehr = autos[idx].bezahlt ? 0 : berechneGebuehr(autos[idx].einfahrtszeit);

      html += "<div class='box'>";
      html += "<p><b>Kennzeichen:</b> " + autos[idx].kennzeichen + "</p>";
      html += "<p><b>Parkdauer:</b> " + String(sekunden / 60) + " Min. " + String(sekunden % 60) + " Sek.</p>";
      html += "<p><b>Offene Gebuehr:</b> CHF " + String(gebuehr) + ".00</p>";

      if (autos[idx].bezahlt) {
        html += "<p style='color:green;'><b>Status: Bezahlt (Ausfahrt moeglich)</b></p>";
      } else {
        html += "<p style='color:red;'><b>Status: Noch nicht bezahlt</b></p>";
        html += "<form method='POST' action='/bezahlen'>";
        html += "<input type='hidden' name='plate' value='" + autos[idx].kennzeichen + "'>";
        html += "<button type='submit'>Jetzt bezahlen</button>";
        html += "</form>";
      }
      html += "</div>";
    }
  }

  // Tabelle aller aktuell geparkten Autos
  html += "<h3>Aktuell im Parkhaus</h3>";
  html += "<table><tr><th>Kennzeichen</th><th>Dauer (Sek.)</th><th>Gebuehr</th><th>Status</th></tr>";
  for (int i = 0; i < MAX_AUTOS; i++) {
    if (autos[i].aktiv) {
      unsigned long sek = (millis() - autos[i].einfahrtszeit) / 1000;
      int preis = autos[i].bezahlt ? 0 : berechneGebuehr(autos[i].einfahrtszeit);
      html += "<tr><td>" + autos[i].kennzeichen + "</td>";
      html += "<td>" + String(sek) + " s</td>";
      html += "<td>CHF " + String(preis) + ".00</td>";
      html += "<td>" + String(autos[i].bezahlt ? "Bezahlt" : "Offen") + "</td></tr>";
    }
  }
  html += "</table></body></html>";

  server.send(200, "text/html", html);
}

void handleStartseite() {
  String plate = server.hasArg("plate") ? server.arg("plate") : "";
  zeigeKasse("", plate);
}

void handleBezahlen() {
  String plate = server.hasArg("plate") ? bereinigeKennzeichen(server.arg("plate")) : "";
  int idx = findeAuto(plate);

  if (idx == -1) {
    zeigeKasse("Fehler: Kennzeichen nicht gefunden.", plate);
    return;
  }
  if (autos[idx].bezahlt) {
    zeigeKasse("Dieses Fahrzeug wurde bereits bezahlt.", plate);
    return;
  }

  autos[idx].bezahlt = true;
  Serial.println("Bezahlt: " + plate);
  zeigeKasse("Bezahlung erfolgreich! Sie koennen jetzt ausfahren.", plate);
}

// Wird von Pico 2 aufgerufen, wenn ein Auto einfaehrt
void handleApiEinfahrt() {
  String plate = server.hasArg("plate") ? bereinigeKennzeichen(server.arg("plate")) : "";

  if (!istGueltigesKennzeichen(plate)) {
    server.send(400, "text/plain", "Ungueltiges Kennzeichen");
    return;
  }
  if (findeAuto(plate) != -1) {
    server.send(409, "text/plain", "Fahrzeug ist bereits im Parkhaus");
    return;
  }

  // Freien Platz im Array suchen
  for (int i = 0; i < MAX_AUTOS; i++) {
    if (!autos[i].aktiv) {
      autos[i].kennzeichen = plate;
      autos[i].einfahrtszeit = millis();
      autos[i].bezahlt = false;
      autos[i].aktiv = true;
      Serial.println("Einfahrt gespeichert: " + plate);
      server.send(200, "text/plain", "OK");
      return;
    }
  }

  server.send(500, "text/plain", "Parkhaus ist voll");
}

// Wird von Pico 2 aufgerufen, wenn ein Auto ausfahren will
void handleApiAusfahrt() {
  String plate = server.hasArg("plate") ? bereinigeKennzeichen(server.arg("plate")) : "";
  int idx = findeAuto(plate);

  if (idx == -1) {
    server.send(404, "text/plain", "Kennzeichen nicht im Parkhaus gefunden");
    return;
  }
  if (!autos[idx].bezahlt) {
    server.send(402, "text/plain", "Parkgebuehr noch nicht bezahlt");
    return;
  }

  // Auto austragen, weil es jetzt ausfaehrt
  autos[idx].aktiv = false;
  Serial.println("Ausfahrt erlaubt: " + plate);
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  Serial.print("Verbinde mit WLAN");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nVerbunden! IP von Pico 1 (Kasse): " + WiFi.localIP().toString());

  server.on("/", HTTP_GET, handleStartseite);
  server.on("/bezahlen", HTTP_POST, handleBezahlen);
  server.on("/api/einfahrt", HTTP_POST, handleApiEinfahrt);
  server.on("/api/ausfahrt", HTTP_POST, handleApiAusfahrt);

  server.begin();
}

void loop() {
  server.handleClient();
}
