# Parksystem mit Schranken (M450)

## Gruppenmitglieder
- Gian G (D24a)

## Kurze Beschreibung der Umsetzung
Das Parksystem besteht aus zwei Raspberry Pi Pico W, die mit Arduino (C++) programmiert wurden und ueber WLAN per HTTP miteinander kommunizieren:

- **Pico 1 (`pico1_kasse/pico1_kasse.ino`)**: Stellt die Kassen-Weboberflaeche bereit. Dort wird fuer jedes eingefahrene Auto das Kennzeichen, die Einfahrtszeit (`millis()`) und der Bezahlstatus gespeichert. Der Tarif ist CHF 1.00 pro angefangene Minute. Ueber die Weboberflaeche kann man die Gebuehr abfragen und bezahlen.
- **Pico 2 (`pico2_schranken/pico2_schranken.ino`)**: Stellt die Kamera-Simulation als Weboberflaeche bereit (manuelle Eingabe fuer Einfahrt und Ausfahrt) und steuert die beiden SG90-Servos fuer die Schranken (Einfahrt auf GP8, Ausfahrt auf GP9). Bei der Einfahrt sendet Pico 2 das Kennzeichen an Pico 1 und oeffnet die Schranke bei gueltigem Kennzeichen. Bei der Ausfahrt fragt Pico 2 bei Pico 1 nach, ob bezahlt wurde, und oeffnet die Ausfahrtsschranke nur dann.

### Einrichtung
1. In beiden `.ino`-Dateien oben `ssid` und `password` (2.4 GHz WLAN) eintragen.
2. `pico1_kasse.ino` auf Pico 1 laden und die IP-Adresse im Serial Monitor (115200 Baud) ablesen.
3. Diese IP in `pico2_schranken.ino` bei `kasseIp` eintragen und auf Pico 2 laden.

## Umgesetzte User Stories / Anforderungen
- **US-01:** Kennzeichenregistrierung bei der Einfahrt (Schweizer Format, z.B. `LU 123456`) und automatisches Oeffnen/Schliessen der Einfahrtsschranke. Ungueltige oder doppelte Einfahrten werden abgewiesen.
- **US-02:** Erfassen und Speichern der Einfahrtszeit pro Fahrzeug auf Pico 1.
- **US-03:** Berechnung der Parkgebuehr anhand der Aufenthaltsdauer (CHF 1.00 pro angefangene Minute) auf der Kassen-Weboberflaeche.
- **US-04:** Bezahlen der Parkgebuehr an der Kasse (Status wechselt auf bezahlt, keine Doppelbezahlung).
- **US-05:** Ausfahrtskontrolle ueber Abfrage von Pico 2 an Pico 1 – die Ausfahrtsschranke oeffnet nur, wenn bezahlt wurde.
