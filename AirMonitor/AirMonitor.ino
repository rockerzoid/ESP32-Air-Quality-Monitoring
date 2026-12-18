#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

#define MQ135_PIN 34
#define DHTPIN 4
#define DHTTYPE DHT22
#define BUZZER_PIN 26

DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);

const char* ssid = "AirQuality_ESP32";
// Keep the access point password in a private local file.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copy secrets.example.h to secrets.h and set AP_PASSWORD first."
#endif
const char* password = AP_PASSWORD;

int airValue = 0;
int threshold = 3500;

float temperature = NAN;
float humidity = NAN;

bool autoMode = true;
bool manualBuzzer = false;
bool buzzerState = false;
bool sensorReady = false;

unsigned long lastRead = 0;

const char webpage[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Air Quality Monitoring V2.0</title>

<style>

*{box-sizing:border-box}

body{
margin:0;
padding:25px;
background:#050b16;
color:#e2e8f0;
font-family:Arial,sans-serif;
}

.container{
max-width:1400px;
margin:auto;
}

header{
display:flex;
justify-content:space-between;
align-items:center;
flex-wrap:wrap;
gap:15px;
}

h1{
color:#38bdf8;
font-size:30px;
margin-bottom:8px;
}

h2{font-size:19px}

.subtitle{
color:#94a3b8;
font-size:14px;
}

.badge{
padding:10px 18px;
border-radius:25px;
background:#334155;
font-size:13px;
font-weight:bold;
}

.grid{
display:grid;
grid-template-columns:repeat(auto-fit,minmax(220px,1fr));
gap:20px;
margin:25px 0;
}

.card,.panel{
background:linear-gradient(145deg,#111e32,#0b1424);
border:1px solid #243850;
border-radius:20px;
padding:22px;
box-shadow:0 0 25px #00000040;
}

.card{text-align:center}

.label{
color:#94a3b8;
font-size:14px;
letter-spacing:1px;
}

.gauge{
--p:0%;
--c:#38bdf8;
width:155px;
height:155px;
margin:22px auto;
border-radius:50%;
background:conic-gradient(var(--c) var(--p),#233247 0);
display:grid;
place-items:center;
box-shadow:0 0 22px #38bdf820;
transition:background .4s;
}

.gauge-inner{
width:133px;
height:133px;
border-radius:50%;
background:#0c1728;
display:flex;
flex-direction:column;
align-items:center;
justify-content:center;
}

.value{
font-size:29px;
font-weight:bold;
color:#38bdf8;
}

.unit{
font-size:12px;
color:#94a3b8;
margin-top:6px;
}

.status{
font-size:26px;
font-weight:bold;
margin:30px 0;
}

.graph-grid{
display:grid;
grid-template-columns:repeat(auto-fit,minmax(300px,1fr));
gap:20px;
}

canvas{
display:block;
width:100%;
height:250px;
}

.stats{
display:flex;
justify-content:space-between;
gap:8px;
margin-top:18px;
font-size:12px;
color:#94a3b8;
}

.stats b{
display:block;
color:white;
font-size:17px;
margin-top:5px;
}

.controls{
display:grid;
grid-template-columns:repeat(auto-fit,minmax(280px,1fr));
gap:20px;
margin-top:20px;
}

button{
background:#0284c7;
color:white;
border:0;
border-radius:9px;
padding:12px 17px;
margin:5px 3px;
cursor:pointer;
font-weight:bold;
}

button:hover{filter:brightness(1.2)}

.green{background:#15803d}
.red{background:#dc2626}
.gray{background:#334155}

input{
background:#08111f;
border:1px solid #475569;
border-radius:8px;
padding:12px;
color:white;
width:110px;
}

.warning{
padding:15px;
background:#17263b;
border-radius:10px;
margin-top:15px;
}

small{color:#94a3b8}

footer{
text-align:center;
margin:25px 0;
color:#64748b;
font-size:12px;
line-height:1.8;
}

@media(max-width:600px){
body{padding:12px}
h1{font-size:23px}
.graph-grid{grid-template-columns:1fr}
}

</style>
</head>

<body>

<div class="container">

<header>

<div>
<h1>SMART AIR QUALITY MONITORING</h1>
<div class="subtitle">
ESP32 IoT Environmental Monitoring System | V2.0
</div>
</div>

<div>
<span class="badge" id="connection">CONNECTING</span>
<button onclick="fullscreen()">Full Screen</button>
</div>

</header>

<div class="grid">

<div class="card">
<div class="label">AIR SENSOR</div>

<div class="gauge" id="airGauge">
<div class="gauge-inner">
<div class="value" id="air">--</div>
<div class="unit">RAW ADC</div>
</div>
</div>

<small>MQ135 Gas Sensor</small>
</div>

<div class="card">
<div class="label">TEMPERATURE</div>

<div class="gauge" id="tempGauge">
<div class="gauge-inner">
<div class="value" id="temp">--</div>
<div class="unit">DEGREE CELSIUS</div>
</div>
</div>

<small>DHT Temperature Sensor</small>
</div>

<div class="card">
<div class="label">HUMIDITY</div>

<div class="gauge" id="humGauge">
<div class="gauge-inner">
<div class="value" id="hum">--</div>
<div class="unit">RELATIVE HUMIDITY</div>
</div>
</div>

<small>DHT Humidity Sensor</small>
</div>

<div class="card">
<div class="label">SYSTEM STATUS</div>

<div class="status" id="status">WAITING</div>

<p>Buzzer: <b id="buzzer">--</b></p>
<p>Mode: <b id="mode">--</b></p>
<p>Threshold: <b id="limit">3500</b></p>

<small>Relative sensor alert system</small>
</div>

</div>

<div class="graph-grid">

<div class="panel">
<h2>Live Air Sensor Graph</h2>
<small>Dynamic scale - Raw ADC</small>

<canvas id="airGraph"></canvas>

<div class="stats">
<div>MIN<b id="airMin">--</b></div>
<div>MAX<b id="airMax">--</b></div>
<div>AVG<b id="airAvg">--</b></div>
</div>
</div>

<div class="panel">
<h2>Live Temperature Graph</h2>
<small>Dynamic scale - Celsius</small>

<canvas id="tempGraph"></canvas>

<div class="stats">
<div>MIN<b id="tempMin">--</b></div>
<div>MAX<b id="tempMax">--</b></div>
<div>AVG<b id="tempAvg">--</b></div>
</div>
</div>

<div class="panel">
<h2>Live Humidity Graph</h2>
<small>Dynamic scale - Percentage</small>

<canvas id="humGraph"></canvas>

<div class="stats">
<div>MIN<b id="humMin">--</b></div>
<div>MAX<b id="humMax">--</b></div>
<div>AVG<b id="humAvg">--</b></div>
</div>
</div>

</div>

<div class="controls">

<div class="panel">

<h2>Alert Control Center</h2>

<button class="green" onclick="control('auto')">
Automatic Mode
</button>

<button class="red" onclick="control('on')">
Buzzer ON
</button>

<button class="gray" onclick="control('off')">
Buzzer OFF
</button>

<h3>Warning Threshold</h3>

<input type="number" id="threshold"
min="0" max="4095" value="3500">

<button onclick="setThreshold()">Apply</button>

<div class="warning" id="warning">
Waiting for sensor data...
</div>

</div>

<div class="panel">

<h2>System Information</h2>

<p>Controller: <b>ESP32</b></p>
<p>Refresh Rate: <b>2.5 Seconds</b></p>
<p>Samples Recorded: <b id="count">0</b></p>
<p>System Uptime: <b id="uptime">--</b></p>
<p>Last Updated: <b id="lastUpdate">--</b></p>

<button class="green" onclick="downloadCSV()">
Download CSV
</button>

<button class="gray" onclick="clearHistory()">
Clear History
</button>

</div>

</div>

<footer>
IoT-Based Smart Air Quality Monitoring and Alert System
<br>
Experimental raw sensor readings. Not calibrated AQI or PPM.
<br>
Graphs automatically zoom to display actual sensor variations.
</footer>

</div>

<script>

let historyData=[];
let initialized=false;
let busy=false;
let currentThreshold=3500;

function el(id){
return document.getElementById(id);
}

function gauge(id,percent,color){

let g=el(id);

g.style.setProperty(
'--p',
Math.max(0,Math.min(100,percent))+'%'
);

g.style.setProperty('--c',color);
}

function uptimeFormat(s){

let h=Math.floor(s/3600);
let m=Math.floor((s%3600)/60);
let sec=s%60;

return h+'h '+m+'m '+sec+'s';
}

async function updateData(){

if(busy)return;
busy=true;

try{

let response=await fetch('/data',{cache:'no-store'});

if(!response.ok)throw Error();

let d=await response.json();

el('connection').innerText='SYSTEM ONLINE';
el('connection').style.background='#15803d';

if(!d.ready)return;

currentThreshold=d.threshold;

el('air').innerText=d.air;

el('temp').innerText=
d.temp===null?'--':d.temp.toFixed(1)+'°C';

el('hum').innerText=
d.hum===null?'--':d.hum.toFixed(1)+'%';

el('buzzer').innerText=d.buzzer?'ACTIVE':'OFF';
el('mode').innerText=d.auto?'AUTO':'MANUAL';
el('limit').innerText=d.threshold;

el('uptime').innerText=uptimeFormat(d.uptime);

el('lastUpdate').innerText=
new Date().toLocaleTimeString();

if(!initialized){
el('threshold').value=d.threshold;
initialized=true;
}

let color='#22c55e';

if(d.air>=d.threshold){

color='#ef4444';

el('status').innerText='HIGH READING';

el('warning').innerText=
'Warning: Sensor threshold exceeded. Check ventilation.';

}else if(d.air>=d.threshold*0.9){

color='#f59e0b';

el('status').innerText='ELEVATED';

el('warning').innerText=
'Sensor reading approaching warning threshold.';

}else{

el('status').innerText='BELOW LIMIT';

el('warning').innerText=
'Sensor reading below configured threshold.';

}

el('status').style.color=color;

gauge('airGauge',d.air/4095*100,color);

gauge('tempGauge',
d.temp===null?0:d.temp/50*100,
'#f59e0b');

gauge('humGauge',
d.hum===null?0:d.hum,
'#22d3ee');

historyData.push({

time:new Date().toLocaleTimeString(),
date:new Date().toISOString(),
air:d.air,
temp:d.temp,
hum:d.hum

});

if(historyData.length>3600){
historyData.shift();
}

el('count').innerText=historyData.length;

drawAll();

}catch(e){

el('connection').innerText='SYSTEM OFFLINE';
el('connection').style.background='#dc2626';

}finally{

busy=false;

}

}

function drawGraph(id,key,color,minSpan){

let canvas=el(id);

canvas.width=canvas.clientWidth;
canvas.height=250;

let ctx=canvas.getContext('2d');

let w=canvas.width;
let h=canvas.height;

ctx.clearRect(0,0,w,h);

let data=historyData.slice(-60);

let values=data.map(d=>d[key])
.filter(v=>Number.isFinite(v));

if(!values.length)return;

let actualMin=Math.min(...values);
let actualMax=Math.max(...values);

let center=(actualMin+actualMax)/2;

let span=Math.max(
actualMax-actualMin,
minSpan
);

let low=center-span*0.65;
let high=center+span*0.65;

if(key==='air'||key==='hum'){
low=Math.max(0,low);
}

if(key==='air')high=Math.min(4095,high);
if(key==='hum')high=Math.min(100,high);

let range=Math.max(high-low,0.01);

let left=48;
let right=w-15;
let top=18;
let bottom=h-32;

function X(i){

return left+i*(right-left)/
Math.max(1,data.length-1);

}

function Y(v){

return bottom-
(v-low)/range*(bottom-top);

}

ctx.font='11px Arial';

for(let i=0;i<=4;i++){

let value=high-i*range/4;
let y=Y(value);

ctx.strokeStyle='#26374b';
ctx.lineWidth=1;

ctx.beginPath();
ctx.moveTo(left,y);
ctx.lineTo(right,y);
ctx.stroke();

ctx.fillStyle='#94a3b8';

ctx.fillText(
value.toFixed(key==='air'?0:1),
3,y+4
);

}

if(key==='air' &&
currentThreshold>=low &&
currentThreshold<=high){

ctx.strokeStyle='#ef4444';
ctx.setLineDash([6,4]);

ctx.beginPath();
ctx.moveTo(left,Y(currentThreshold));
ctx.lineTo(right,Y(currentThreshold));
ctx.stroke();

ctx.setLineDash([]);

ctx.fillStyle='#ef4444';
ctx.fillText('LIMIT',left+5,Y(currentThreshold)-5);

}

ctx.strokeStyle=color;
ctx.lineWidth=2.5;
ctx.beginPath();

let started=false;

data.forEach((d,i)=>{

if(!Number.isFinite(d[key])){
started=false;
return;
}

let x=X(i);
let y=Y(d[key]);

if(!started){
ctx.moveTo(x,y);
started=true;
}else{
ctx.lineTo(x,y);
}

});

ctx.stroke();

data.forEach((d,i)=>{

if(!Number.isFinite(d[key]))return;

ctx.fillStyle=color;
ctx.beginPath();
ctx.arc(X(i),Y(d[key]),2.7,0,Math.PI*2);
ctx.fill();

});

ctx.fillStyle='#94a3b8';

ctx.fillText(data[0].time,left,h-8);

ctx.textAlign='right';

ctx.fillText(
data[data.length-1].time,
right,h-8
);

ctx.textAlign='left';

let all=historyData.map(d=>d[key])
.filter(v=>Number.isFinite(v));

let avg=all.reduce((a,b)=>a+b,0)/all.length;

let decimals=key==='air'?0:1;

el(key+'Min').innerText=
Math.min(...all).toFixed(decimals);

el(key+'Max').innerText=
Math.max(...all).toFixed(decimals);

el(key+'Avg').innerText=
avg.toFixed(decimals);

}

function drawAll(){

drawGraph('airGraph','air','#38bdf8',40);

drawGraph('tempGraph','temp','#f59e0b',0.5);

drawGraph('humGraph','hum','#22d3ee',1);

}

async function control(mode){

try{

let r=await fetch('/control?mode='+mode);

if(!r.ok)throw Error();

updateData();

}catch(e){

alert('ESP32 connection unavailable');

}

}

async function setThreshold(){

let value=el('threshold').value;

if(value===''||
Number(value)<0||
Number(value)>4095){

alert('Enter a value from 0 to 4095');
return;

}

try{

let r=await fetch(
'/threshold?value='+encodeURIComponent(value)
);

if(!r.ok)throw Error();

updateData();

}catch(e){

alert('Unable to update threshold');

}

}

function clearHistory(){

historyData=[];

el('count').innerText='0';

['air','temp','hum'].forEach(key=>{

['Min','Max','Avg'].forEach(s=>{

el(key+s).innerText='--';

});

});

drawAll();

}

function downloadCSV(){

let csv='Timestamp,Raw ADC,Temperature C,Humidity %\n';

historyData.forEach(d=>{

csv+=d.date+','+d.air+','+
(d.temp??'')+','+
(d.hum??'')+'\n';

});

let blob=new Blob([csv],{type:'text/csv'});

let a=document.createElement('a');

a.href=URL.createObjectURL(blob);
a.download='Air_Quality_Report.csv';
a.click();

setTimeout(()=>URL.revokeObjectURL(a.href),1000);

}

function fullscreen(){

if(!document.fullscreenElement){

document.documentElement.requestFullscreen()
.catch(()=>alert('Fullscreen unavailable'));

}else{

document.exitFullscreen();

}

}

updateData();

setInterval(updateData,2500);

window.addEventListener('resize',drawAll);

</script>

</body>
</html>
)HTML";

void updateBuzzer(){

  bool desiredState = false;

  if(autoMode){

    desiredState =
      sensorReady && airValue >= threshold;

  }else{

    desiredState = manualBuzzer;

  }

  if(desiredState != buzzerState){

    buzzerState = desiredState;

    if(buzzerState){

      tone(BUZZER_PIN,2000);

    }else{

      noTone(BUZZER_PIN);
      digitalWrite(BUZZER_PIN,LOW);

    }
  }
}

void setup(){

  Serial.begin(115200);

  pinMode(MQ135_PIN,INPUT);
  pinMode(BUZZER_PIN,OUTPUT);

  digitalWrite(BUZZER_PIN,LOW);

  analogReadResolution(12);

  dht.begin();

  WiFi.mode(WIFI_AP);

  if (strlen(password) < 8 || strlen(password) > 63 || !WiFi.softAP(ssid,password)) {
    Serial.println("Access point failed. Check secrets.h and restart.");
    while (true) delay(1000);
  }

  Serial.println();
  Serial.println("================================");
  Serial.println("AIR QUALITY DASHBOARD V2.0");
  Serial.println("================================");
  Serial.println("WiFi: AirQuality_ESP32");


  Serial.print("Dashboard IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/",[](){

    server.send_P(
      200,
      "text/html; charset=UTF-8",
      webpage
    );

  });

  server.on("/data",[](){

    String json="{";

    json+="\"air\":"+String(airValue);

    json+=",\"temp\":";

    json+=isnan(temperature)?
      String("null"):String(temperature,1);

    json+=",\"hum\":";

    json+=isnan(humidity)?
      String("null"):String(humidity,1);

    json+=",\"threshold\":"+String(threshold);

    json+=",\"auto\":";
    json+=autoMode?"true":"false";

    json+=",\"buzzer\":";
    json+=buzzerState?"true":"false";

    json+=",\"ready\":";
    json+=sensorReady?"true":"false";

    json+=",\"uptime\":"+String(millis()/1000);

    json+="}";

    server.sendHeader("Cache-Control","no-store");

    server.send(200,"application/json",json);

  });

  server.on("/control",[](){

    String mode=server.arg("mode");

    if(mode=="auto"){

      autoMode=true;

    }else if(mode=="on"){

      autoMode=false;
      manualBuzzer=true;

    }else if(mode=="off"){

      autoMode=false;
      manualBuzzer=false;

    }else{

      server.send(400,"text/plain","Invalid mode");
      return;

    }

    updateBuzzer();

    server.send(200,"text/plain","OK");

  });

  server.on("/threshold",[](){

    if(!server.hasArg("value")){

      server.send(400,"text/plain","Missing value");
      return;

    }

    threshold=constrain(
      server.arg("value").toInt(),
      0,4095
    );

    updateBuzzer();

    server.send(200,"text/plain","OK");

  });

  server.begin();

  Serial.println("Web Server Started");

}

void loop(){

  server.handleClient();

  if(millis()-lastRead>=2500){

    lastRead=millis();

    airValue=analogRead(MQ135_PIN);

    temperature=dht.readTemperature();

    humidity=dht.readHumidity();

    sensorReady=true;

    updateBuzzer();

    Serial.println("--------------------------");

    Serial.print("Air Sensor: ");
    Serial.println(airValue);

    Serial.print("Temperature: ");
    Serial.println(temperature);

    Serial.print("Humidity: ");
    Serial.println(humidity);

    Serial.print("Threshold: ");
    Serial.println(threshold);

    Serial.print("Buzzer: ");
    Serial.println(buzzerState?"ON":"OFF");

  }

}
