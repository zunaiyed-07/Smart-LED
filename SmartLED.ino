#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>

const char* ssid = "Smart LED";
const char* password = "";

ESP8266WebServer server(80);
DNSServer dnsServer;
const byte DNS_PORT = 53;

const int extPins[] = {16, 5, 4, 0, 14};
const int numExtLEDs = 5;
const int inbuiltPin = LED_BUILTIN;

bool ledStates[numExtLEDs + 1];
bool animationMode = false;
int currentMode = 0;

String ledNames[numExtLEDs + 1] = {"LED 1","LED 2","LED 3","LED 4","LED 5","Inbuilt LED"};

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Smart LED Panel</title>
<style>
  body {margin:0;font-family:'Poppins',sans-serif;background:linear-gradient(135deg,#141E30,#243B55);color:white;display:flex;flex-direction:column;align-items:center;padding:30px 10px;}
  h2{text-align:center;margin-bottom:15px;}
  .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:12px;width:100%;max-width:450px;}
  button{border:none;border-radius:16px;padding:12px 18px;font-size:15px;color:white;font-weight:600;background:linear-gradient(to right,#00C9A7,#0078FF);box-shadow:0 4px 10px rgba(0,0,0,0.3);transition:all 0.15s ease-in-out;cursor:pointer;width:100%;}
  button:hover{transform:scale(1.07);}
  button:active{transform:scale(0.95);filter:brightness(0.9);}
  .off{background:linear-gradient(to right,#ff416c,#ff4b2b);}
  .panel{background:rgba(255,255,255,0.05);border-radius:20px;padding:20px;box-shadow:0 4px 15px rgba(0,0,0,0.4);margin-bottom:25px;width:90%;max-width:480px;}
  footer{margin-top:25px;color:#bbb;font-size:14px;}
</style>
</head>
<body>
<div class="panel">
<h2>💡Smart LED Control</h2>
<div class="grid" id="led-grid"></div>
</div>
<div class="panel">
<h2>🎨 Animation Modes</h2>
<div class="grid">
<button onclick="runMode('wave')">🌊 Wave</button>
<button onclick="runMode('reverse')">↩ Reverse</button>
<button onclick="runMode('blink')">⚡ Blink</button>
<button onclick="runMode('running')">➡ Running</button>
<button onclick="runMode('breathing')">💫 Breathing</button>
<button onclick="runMode('random')">✨ Random</button>
<button class="off" onclick="runMode('stop')">🛑 Stop</button>
</div>
</div>
<footer>Made by Zunaiyed ⚙</footer>
<script>
const ledNames = ["LED 1","LED 2","LED 3","LED 4","LED 5","Inbuilt LED"];
const grid = document.getElementById('led-grid');
const ledStates = [false,false,false,false,false,false];

function renderButtons(){
  grid.innerHTML='';
  ledNames.forEach((name,i)=>{
    const btn=document.createElement('button');
    btn.textContent=ledStates[i]?`Turn OFF ${name}`:`Turn ON ${name}`;
    btn.className=ledStates[i]?'off':'';
    btn.onclick=()=>toggleLED(i,btn);
    grid.appendChild(btn);
  });
}

function toggleLED(idx,btn){
  ledStates[idx]=!ledStates[idx];
  btn.textContent=ledStates[idx]?`Turn OFF ${ledNames[idx]}`:`Turn ON ${ledNames[idx]}`;
  btn.className=ledStates[idx]?'off':'';
  fetch(`/toggle?led=${idx}`).catch(()=>{});
}

function runMode(mode){
  fetch(`/mode?type=${mode}`).catch(()=>{});
}

renderButtons();
</script>
</body>
</html>
)rawliteral";

  server.send(200, "text/html", html);
}

void handleToggle(){
  int idx = server.arg("led").toInt();
  if(idx<0||idx>=numExtLEDs+1){server.send(400,"text/plain","Invalid LED"); return;}
  ledStates[idx] = !ledStates[idx];
  if(idx<numExtLEDs) digitalWrite(extPins[idx], ledStates[idx]?HIGH:LOW);
  else digitalWrite(inbuiltPin, ledStates[idx]?HIGH:LOW);
  server.send(200,"text/plain","OK");
}

void handleMode(){
  String mode = server.arg("type");
  animationMode = (mode!="stop");
  if(mode=="wave") currentMode=1;
  else if(mode=="reverse") currentMode=2;
  else if(mode=="blink") currentMode=3;
  else if(mode=="running") currentMode=4;
  else if(mode=="breathing") currentMode=5;
  else if(mode=="random") currentMode=6;
  else{animationMode=false;currentMode=0;stopAll();}
  server.send(200,"text/plain","OK");
}

void stopAll(){for(int i=0;i<numExtLEDs;i++) digitalWrite(extPins[i],LOW);}

void setup(){
  Serial.begin(115200);
  for(int i=0;i<numExtLEDs;i++){pinMode(extPins[i],OUTPUT);digitalWrite(extPins[i],LOW);}
  pinMode(inbuiltPin,OUTPUT);digitalWrite(inbuiltPin,LOW);

  WiFi.softAP(ssid,password);
  dnsServer.start(DNS_PORT,"*",WiFi.softAPIP());
  server.on("/",handleRoot);
  server.on("/toggle",handleToggle);
  server.on("/mode",handleMode);
  server.begin();
  Serial.println("Server Started ✅");
}

void loop(){
  dnsServer.processNextRequest();
  server.handleClient();

  if(animationMode){
    switch(currentMode){
      case 1: for(int i=0;i<numExtLEDs;i++){digitalWrite(extPins[i],HIGH);delay(150);digitalWrite(extPins[i],LOW);} break;
      case 2: for(int i=numExtLEDs-1;i>=0;i--){digitalWrite(extPins[i],HIGH);delay(150);digitalWrite(extPins[i],LOW);} break;
      case 3: for(int i=0;i<numExtLEDs;i++)digitalWrite(extPins[i],HIGH);delay(250);for(int i=0;i<numExtLEDs;i++)digitalWrite(extPins[i],LOW);delay(250);break;
      case 4: for(int i=0;i<numExtLEDs;i++){digitalWrite(extPins[i],HIGH);delay(100);digitalWrite(extPins[i],LOW);} break;
      case 5: // Smooth Breathing
        for(int b=0;b<=255;b+=5){
          for(int i=0;i<numExtLEDs;i++) analogWrite(extPins[i],b);
          delay(30);
        }
        for(int b=255;b>=0;b-=5){
          for(int i=0;i<numExtLEDs;i++) analogWrite(extPins[i],b);
          delay(30);
        }
        break;
      case 6: digitalWrite(extPins[random(numExtLEDs)],HIGH);delay(120);stopAll();break;
    }
  }
}
