#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>

// Wi-Fi credentials
const char* ssid = "Smart LED";
const char* password = "";

// Web server
ESP8266WebServer server(80);
DNSServer dnsServer;
const byte DNS_PORT = 53;

// External LED pins using GPIO numbers
const int extPins[] = {16, 5, 4, 0, 14}; // D0=16, D1=5, D2=4, D3=0, D5=14
const int numExtLEDs = 5;

// Inbuilt LED
const int inbuiltPin = LED_BUILTIN;

// LED states
bool ledStates[numExtLEDs + 1]; // last index = inbuilt LED

// LED Names
String ledNames[numExtLEDs + 1] = {"LED 1","LED 2","LED 3","LED 4","LED 5","Inbuilt LED"};

// Serve root page
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>Smart LED Dashboard</title>";

  // CSS
  html += "<style>";
  html += "body{margin:0;padding:0;font-family:Arial,sans-serif;background:linear-gradient(135deg,#1e3c72,#2a5298);color:#fff;display:flex;justify-content:center;align-items:flex-start;min-height:100vh;}";
  html += ".container{margin-top:50px;width:90%;max-width:400px;}";
  html += ".card{background: rgba(255,255,255,0.05); padding:20px 30px; border-radius:20px; box-shadow:0 8px 20px rgba(0,0,0,0.3); margin-bottom:20px; transition:0.3s;}";
  html += "h2{margin-bottom:15px;font-size:20px;}";
  html += "button{border:none;color:white;padding:15px 40px;border-radius:30px;font-size:18px;cursor:pointer;transition:0.3s;}";
  html += "button:hover{transform:scale(1.05);}";
  html += "p{margin-top:10px;font-size:16px;}";
  html += "footer{margin-top:30px;font-size:14px;color:#ccc;text-align:center;}";
  html += "</style>";

  // AJAX Script
  html += "<script>";
  html += "function toggleLED(idx){";
  html += "fetch('/toggle?led='+idx).then(r=>r.json()).then(d=>{";
  html += "let btn=document.getElementById('btn'+idx);";
  html += "btn.innerHTML=d.text;";
  html += "btn.style.background='linear-gradient(to right,'+d.color1+','+d.color2+')';";
  html += "document.getElementById('status'+idx).innerHTML=d.status;";
  html += "});}";
  html += "</script>";

  html += "</head><body><div class='container'>";

  // Generate cards for all LEDs
  for(int i=0;i<numExtLEDs + 1;i++){
    String btnText = ledStates[i] ? "Turn OFF" : "Turn ON";
    String color1 = ledStates[i] ? "#ff4757" : "#00C9A7";
    String color2 = ledStates[i] ? "#ff6b81" : "#00bfa5";
    String status = ledStates[i] ? "LED is ON" : "LED is OFF";

    html += "<div class='card'>";
    html += "<h2>"+ledNames[i]+"</h2>";
    html += "<button id='btn"+String(i)+"' onclick='toggleLED("+String(i)+")' style='background:linear-gradient(to right,"+color1+","+color2+")'>"+btnText+"</button>";
    html += "<p id='status"+String(i)+"'>"+status+"</p>";
    html += "</div>";
  }

  html += "<footer>Made by Zunaiyed</footer></div></body></html>";
  server.send(200,"text/html",html);
}

// Toggle LED handler
void handleToggle() {
  if(!server.hasArg("led")){
    server.send(400,"text/plain","Bad Request");
    return;
  }

  int idx = server.arg("led").toInt();
  if(idx<0 || idx>=numExtLEDs+1){
    server.send(400,"text/plain","Invalid LED index");
    return;
  }

  ledStates[idx] = !ledStates[idx];

  // Write to pin
  if(idx<numExtLEDs){
    digitalWrite(extPins[idx], ledStates[idx]?LOW:HIGH); // External LED Active LOW
  } else {
    digitalWrite(inbuiltPin, ledStates[idx]?LOW:HIGH); // Inbuilt LED
  }

  String text = ledStates[idx] ? "Turn OFF" : "Turn ON";
  String color1 = ledStates[idx] ? "#ff4757" : "#00C9A7";
  String color2 = ledStates[idx] ? "#ff6b81" : "#00bfa5";
  String status = ledStates[idx] ? "LED is ON" : "LED is OFF";

  String json = "{\"text\":\""+text+"\",\"color1\":\""+color1+"\",\"color2\":\""+color2+"\",\"status\":\""+status+"\"}";
  server.send(200,"application/json",json);
}

void setup() {
  Serial.begin(115200);

  // Set LED pins as output
  for(int i=0;i<numExtLEDs;i++){
    pinMode(extPins[i], OUTPUT);
    digitalWrite(extPins[i], HIGH); // OFF
  }
  pinMode(inbuiltPin, OUTPUT);
  digitalWrite(inbuiltPin, HIGH); // OFF

  // Start AP
  WiFi.softAP(ssid,password);
  Serial.print("AP IP: "); Serial.println(WiFi.softAPIP());

  // DNS server for captive portal
  dnsServer.start(DNS_PORT,"*",WiFi.softAPIP());

  // Server routes
  server.on("/",handleRoot);
  server.on("/toggle",handleToggle);
  server.begin();
  Serial.println("HTTP server started ✅");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}
