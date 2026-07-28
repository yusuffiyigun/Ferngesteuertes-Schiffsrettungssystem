#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>

SoftwareSerial megaSerial(5, 4); 

//WLAN erstellen
const char* ssid = "RettungsBot_WIFI"; 
const char* password = "12345678";

ESP8266WebServer server(80);

//Daten
String liveEntfernung = "0";
String linkeGeschwindigkeit = "150";
String rechteGeschwindigkeit = "150";

void setup() {
  //Mit Arduino Serialport beginnen
  megaSerial.begin(9600); 
  WiFi.softAP(ssid, password); 

  server.on("/", handleRoot);
  server.on("/api/data", handleDataAPI); 
  
  // Servobuton wurde String-Variablen zugewiesen
  server.on("/servo_oeffnen", HTTP_GET, []() { megaSerial.println("SERVO_OEFFNEN"); server.send(200, "text/plain", "OK"); });
  server.on("/servo_schliessen", HTTP_GET, []() { megaSerial.println("SERVO_SCHLIESSEN"); server.send(200, "text/plain", "OK"); });
  
  // Motorbutons wurden String-Variablen zugewiesen
  server.on("/motor_f", HTTP_GET, []() { megaSerial.println("M_FORWARD"); server.send(200, "text/plain", "OK"); });
  server.on("/motor_b", HTTP_GET, []() { megaSerial.println("M_BACKWARD"); server.send(200, "text/plain", "OK"); });
  server.on("/motor_s", HTTP_GET, []() { megaSerial.println("M_STOP"); server.send(200, "text/plain", "OK"); });
  
  // Unabhängige Motorleistungen
  server.on("/set_left", HTTP_GET, []() {
    if (server.hasArg("val")) {
      linkeGeschwindigkeit = server.arg("val");
      megaSerial.println("L:" + linkeGeschwindigkeit); 
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/set_right", HTTP_GET, []() {
    if (server.hasArg("val")) {
      rechteGeschwindigkeit = server.arg("val");
      megaSerial.println("R:" + rechteGeschwindigkeit); 
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();
}

void loop() {
  // Aufrechterhaltung des Webservers und Verarbeitung von Benutzeranfragen über das Webinterface
  server.handleClient(); 
  
  // Prüfen, ob neue Daten über die serielle Schnittstelle vom Arduino Mega vorliegen
  if (megaSerial.available()) {
    // Einlesen der eingehenden Daten bis zum Zeilenumbruch ('\n')
    String daten = megaSerial.readStringUntil('\n');
    
    // Entfernen von führenden und nachfolgenden Leerzeichen sowie Steuerzeichen
    daten.trim();
    
    // Daten-Parsing: Überprüfung des Datenpakets anhand von Präfixen
    if (daten.startsWith("D:")) {
      // Extraktion und Speicherung des aktuellen Distanzwertes
      liveEntfernung = daten.substring(2);
    } else if (daten.startsWith("L_FB:")) {
      // Extraktion des Feedbacks für die Geschwindigkeit des linken Motors
      linkeGeschwindigkeit = daten.substring(5); 
    } else if (daten.startsWith("R_FB:")) {
      // Extraktion des Feedbacks für die Geschwindigkeit des rechten Motors
      rechteGeschwindigkeit = daten.substring(5); 
    }
  }
}

void handleDataAPI() {
  String json = "{\"entfernung\":\"" + liveEntfernung + "\",\"links\":\"" + linkeGeschwindigkeit + "\",\"rechts\":\"" + rechteGeschwindigkeit + "\"}";
  server.send(200, "application/json", json);
}

//Webseite_Frontend wurde mit HTMl und CSS erstellt.
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no'>";
  html += "<style>";
  html += "body { font-family: 'Segoe UI', sans-serif; background-color: #0f172a; color: #f8fafc; text-align: center; margin: 0; padding: 10px; user-select: none; }";
  html += "h2 { font-size: 20px; color: #38bdf8; margin: 10px 0; text-transform: uppercase; letter-spacing: 1px; }";
  html += ".card { background: #1e293b; padding: 12px; border-radius: 12px; margin-bottom: 10px; border: 1px solid #334155; }";
  html += ".val { font-size: 24px; font-weight: bold; color: #f43f5e; font-family: monospace; }";
  html += ".center-controls { flex: 1; display: flex; flex-direction: column; gap: 12px; }";
  html += ".btn-group { display: flex; gap: 8px; justify-content: center; }";
  html += "button { flex: 1; padding: 14px; font-size: 15px; font-weight: bold; border: none; border-radius: 8px; cursor: pointer; background: #3b82f6; color: white; transition: all 0.1s; }";
  html += "button:active { transform: scale(0.95); }";
  html += ".btn-stop { background: #dc2626; } .btn-fwd { background: #059669; } .btn-mech { background: #8b5cf6; }";
  html += ".slider-wrapper { display: flex; flex-direction: column; align-items: center; background: #1e293b; padding: 15px 8px; border-radius: 16px; border: 1px solid #334155; height: 240px; justify-content: space-between; }";
  html += ".slider-wrapper span { font-family: monospace; font-weight: bold; font-size: 14px; color: #38bdf8; }";
  html += ".slider-axis { height: 170px; display: flex; align-items: center; justify-content: center; width: 40px; }";
  html += "input[type=range].vertical-slider { -webkit-appearance: none; transform: rotate(-90deg); width: 160px; height: 8px; background: #475569; border-radius: 5px; outline: none; margin: 0; cursor: pointer; }";
  html += "input[type=range].vertical-slider::-webkit-slider-thumb { -webkit-appearance: none; width: 24px; height: 24px; border-radius: 50%; background: #38bdf8; cursor: pointer; box-shadow: 0 0 8px #38bdf8; }";
  html += "input[type=range].vertical-slider::-moz-range-thumb { width: 24px; height: 24px; border-radius: 50%; background: #38bdf8; cursor: pointer; border: none; box-shadow: 0 0 8px #38bdf8; }";
  html += "</style></head><body>";
  
  html += "<h2>Rettungsbot Tele-OP</h2>";
  html += "<div class='card'><div>Entfernung: <span class='val' id='dist'>0 cm</span></div></div>";
  html += "<div class='cockpit-container'>";
  
  // VERTIKALER SLIDER LINKER MOTOR
  html += "  <div class='slider-wrapper'>";
  html += "    <span id='lblLinks'>150</span>";
  html += "    <div class='slider-axis'><input type='range' id='sldLinks' class='vertical-slider' min='0' max='255' value='150' oninput='updateSpeed(\"left\", this.value)' onmousedown='isUserTouchingLinks=true' onmouseup='isUserTouchingLinks=false' ontouchstart='isUserTouchingLinks=true' ontouchend='isUserTouchingLinks=false'></div>";
  html += "    <small style='color:#64748b; font-size:11px;'>LINKS PWM</small>";
  html += "  </div>";
  
  // ZENTRALE HAUPTTASTEN
  html += "  <div class='center-controls'>";
  html += "    <div class='card' style='margin:0;'><h3>Bewegung</h3>";
  html += "      <div class='btn-group'><button class='btn-fwd' onclick='fetch(\"/motor_f\")'>VORWÄRTS</button></div>";
  html += "      <div class='btn-group' style='margin-top:8px;'><button class='btn-stop' onclick='fetch(\"/motor_s\")'>STOPP</button></div>";
  html += "      <div class='btn-group' style='margin-top:8px;'><button style='background:#475569;' onclick='fetch(\"/motor_b\")'>RÜCKWÄRTS</button></div>";
  html += "    </div>";
  html += "    <div class='card' style='margin:0;'><h3>Haken</h3>";
  html += "      <div class='btn-group'><button class='btn-mech' onclick='fetch(\"/servo_oeffnen\")'>LÖSEN</button><button class='btn-mech' style='background:#6366f1;' onclick='fetch(\"/servo_schliessen\")'>ZIEHEN</button></div>";
  html += "    </div>";
  html += "  </div>";
  
  // VERTIKALER SLIDER RECHTER MOTOR
  html += "  <div class='slider-wrapper'>";
  html += "    <span id='lblRechts'>150</span>";
  html += "    <div class='slider-axis'><input type='range' id='sldRechts' class='vertical-slider' min='0' max='255' value='150' oninput='updateSpeed(\"right\", this.value)' onmousedown='isUserTouchingRechts=true' onmouseup='isUserTouchingRechts=false' ontouchstart='isUserTouchingRechts=true' ontouchend='isUserTouchingRechts=false'></div>";
  html += "    <small style='color:#64748b; font-size:11px;'>RECHTS PWM</small>";
  html += "  </div>";
  html += "</div>"; 
  
  // INTELLIGENTER JAVASCRIPT-SYNCHRONISATIONSCODE
  html += "<script>";
  // Globale Flags für den Touch-Status des Benutzers
  html += "var isUserTouchingLinks = false;";
  html += "var isUserTouchingRechts = false;";
  
  html += "function updateSpeed(motor, val) {";
  html += "  document.getElementById(motor === 'left' ? 'lblLinks' : 'lblRechts').innerText = val;";
  html += "  fetch('/set_' + motor + '?val=' + val);"; 
  html += "}";
  
  html += "setInterval(function() {";
  html += "  fetch('/api/data').then(r => r.json()).then(data => {";
  html += "    document.getElementById('dist').innerText = (data.entfernung === '999' ? 'Außer Reichweite' : data.entfernung + ' cm');";
  
  // AKTUALISIEREN NUR WENN DER BENUTZER DEN SLIDER GERADE NICHT BERÜHRT (Verhindert das Zurückspringen)
  html += "    if(!isUserTouchingLinks) {";
  html += "      document.getElementById('lblLinks').innerText = data.links;";
  html += "      document.getElementById('sldLinks').value = data.links;";
  html += "    }";
  html += "    if(!isUserTouchingRechts) {";
  html += "      document.getElementById('lblRechts').innerText = data.rechts;";
  html += "      document.getElementById('sldRechts').value = data.rechts;";
  html += "    }";
  html += "  }).catch(err => {});";
  html += "}, 400);"; 
  html += "</script></body></html>";
  
  server.send(200, "text/html", html);
}