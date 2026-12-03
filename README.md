# Parksystem mit Schranken (M450)

## Gruppenmitglieder
- Gian G (D24a)

## Kurze Beschreibung der Umsetzung
Das Parksystem besteht aus zwei Raspberry Pi Pico W, die mit Arduino (C++) programmiert wurden und über WLAN per HTTP miteinander kommunizieren:

- **Pico 1 (`pico1_kasse/pico1_kasse.ino`)**: Startet ein eigenes WLAN (`Parkhaus-WLAN`, Passwort `12345678`, feste IP `http://192.168.42.1`) und stellt die Kassen-Weboberfläche bereit. Dort wird für jedes eingefahrene Auto das Kennzeichen, die Einfahrtszeit (`millis()`) und der Bezahlstatus gespeichert. Der Tarif ist CHF 1.00 pro angefangene Minute.
- **Pico 2 (`pico2_schranken/pico2_schranken.ino`)**: Verbindet sich automatisch mit `Parkhaus-WLAN` (feste IP `http://192.168.42.2`), stellt die Kamera-Simulation als Weboberfläche bereit und steuert die beiden SG90-Servos (Einfahrt auf `GP8`, Ausfahrt auf `GP9`). Bei der Einfahrt sendet Pico 2 das Kennzeichen an Pico 1 und öffnet die Schranke bei gültigem Kennzeichen. Bei der Ausfahrt fragt Pico 2 bei Pico 1 nach, ob bezahlt wurde, und öffnet die Ausfahrtsschranke nur dann.

### Einrichtung
1. `pico1_kasse.ino` auf Pico 1 laden (grüne LED leuchtet, sobald `Parkhaus-WLAN` aktiv ist).
2. `pico2_schranken.ino` auf Pico 2 laden (grüne LED leuchtet, sobald Pico 2 mit Pico 1 verbunden ist).
3. Laptop oder Handy mit `Parkhaus-WLAN` (Passwort `12345678`) verbinden:
   - Kasse (Pico 1): `http://192.168.42.1`
   - Kamera-Simulation (Pico 2): `http://192.168.42.2`

## Umgesetzte User Stories / Anforderungen
- **US-01:** Kennzeichenregistrierung bei der Einfahrt (Schweizer Format, z.B. `LU 123456`) und automatisches Öffnen/Schliessen der Einfahrtsschranke. Ungültige oder doppelte Einfahrten werden abgewiesen.
- **US-02:** Erfassen und Speichern der Einfahrtszeit pro Fahrzeug auf Pico 1.
- **US-03:** Berechnung der Parkgebühr anhand der Aufenthaltsdauer (CHF 1.00 pro angefangene Minute) auf der Kassen-Weboberfläche.
- **US-04:** Bezahlen der Parkgebühr an der Kasse (Status wechselt auf bezahlt, keine Doppelbezahlung).
- **US-05:** Ausfahrtskontrolle über Abfrage von Pico 2 an Pico 1 – die Ausfahrtsschranke öffnet nur, wenn bezahlt wurde.
