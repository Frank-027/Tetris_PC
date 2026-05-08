// ==================================================================================================
// Tetris Remote Control - ESP32
// Auteur: [Frank Demonie, May 2026]
//
// Beschrijving:
//
// Deze code maakt van een ESP32 een draadloze controller voor een Tetris-spel dat
// draait op een iMac/PC via een WebSocket verbinding. De ESP32 leest de status van
// vijf knoppen (links, rechts, roteren, naar beneden, hold) en stuurt de bijbehorende
// commando's naar de Tetris server.
//
// Knoppen zijn aangesloten met een pull-up configuratie, wat betekent dat ze normaal HIGH zijn
// en LOW worden wanneer ze worden ingedrukt. De code bevat ook eenvoudige foutafhandeling
// voor het verbinden met Wi-Fi en de WebSocket server, evenals debouncing van de knoppen
// voor een betere gebruikerservaring.
// Opmerkingen:
// - Zorg ervoor dat de knoppen correct zijn aangesloten op de aangegeven pinnen en dat ze
//   een pull-up configuratie hebben (verbonden met GND).
// - Pas de Wi-Fi SSID, wachtwoord en WebSocket URL aan naar jouw netwerk en server instellingen.
// - De code maakt gebruik van de ArduinoWebsockets library, zorg ervoor dat deze 
//   is geïnstalleerd in je Arduino IDE.
// ==================================================================================================
// Change Log:
// - 2026-05-01: Eerste versie van de code geschreven door Frank Demonie. 
//      Basisfunctionaliteit geïmplementeerd en getest met een eenvoudige Tetris server.
// - 2026-05-15: Kleine aanpassingen gemaakt voor betere foutafhandeling en debouncing van knoppen.
// =================================================================================================

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoWebsockets.h>

#define MAX_RETRIES 10
#define LEFTRIGHT_DELAY 150
#define ROTATE_DELAY 150
#define DOWN_DELAY 50

#define PIN_LEFT 18
#define PIN_RIGHT 23
#define PIN_ROTATE 22
#define PIN_DOWN 19
#define PIN_HOLD 21

// --- CONFIGURATIE ---
const char* ssid = "E109-E110";         // Vul hier je eigen Wi-Fi naam in
const char* password = "DBHaacht24";     // Vul hier je Wi-Fi wachtwoord in
const char* ws_url = "ws://192.168.0.30:8765"; // VUL HIER HET IP VAN JE IMAC/PC IN

using namespace websockets;
WebsocketsClient client;

void setup() {
    int retries = 0;

    Serial.begin(115200);

    // Knoppen instellen als INPUT_PULLUP
    // De knop verbinden met GND geeft een LOW signaal
    pinMode(PIN_LEFT, INPUT_PULLUP);
    pinMode(PIN_RIGHT, INPUT_PULLUP);
    pinMode(PIN_ROTATE, INPUT_PULLUP);
    pinMode(PIN_DOWN, INPUT_PULLUP);
    pinMode(PIN_HOLD, INPUT_PULLUP);

    // Verbinding maken met Wi-Fi
    WiFi.begin(ssid, password);
    WiFi.setSleep(false); // Voorkomt dat de Wi-Fi in slaapstand gaat
    Serial.print("Verbinden met WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi verbonden!");

    // Verbinden met de Tetris WebSocket server
    bool connected = client.connect(ws_url);

    while( !client.connect(ws_url) && retries < MAX_RETRIES ){
        Serial.println("Verbinding met Tetris Server mislukt!");
        connected = client.connect(ws_url);
        retries++;
        delay( 1000 );
    }

    if ( client.available() ) {
        Serial.println("Verbonden met Tetris Server!");
        client.send("RESTART"); // Optioneel: herstart spel bij connectie
    } else {
        Serial.println("Verbinding met Tetris Server mislukt!");
    }
}

void loop() {
    if (client.available()) {
        // Lees de knoppen uit (LOW betekent ingedrukt bij PULLUP)
        if (digitalRead(PIN_LEFT) == LOW) {
            client.send("LEFT");
            Serial.println("Commando: LEFT");
            delay(LEFTRIGHT_DELAY); // Debounce delay
        }
        if (digitalRead(PIN_RIGHT) == LOW) {
            client.send("RIGHT");
            Serial.println("Commando: RIGHT");
            delay(LEFTRIGHT_DELAY);
        }
        if (digitalRead(PIN_ROTATE) == LOW) {
            client.send("ROTATE");
            Serial.println("Commando: ROTATE");
            delay(ROTATE_DELAY); // Iets langere delay voor roteren is prettiger
        }
        if (digitalRead(PIN_DOWN) == LOW) {
            client.send("DOWN");
            Serial.println("Commando: DOWN");
            delay(DOWN_DELAY); // Korte delay voor 'sneller vallen'
        }
        if (digitalRead(PIN_HOLD) == LOW) {
            client.send("HOLD");
            Serial.println("Commando: HOLD");
            delay(LEFTRIGHT_DELAY); 
        }

        client.poll();
    } else {
        // Probeer opnieuw te verbinden als de verbinding wegvalt
        Serial.println("Verbinding kwijt, opnieuw proberen...");
        client.connect(ws_url);
        delay(1000);
    }
}