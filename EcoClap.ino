// ===== EcoClap + Web Dashboard =====
// Wiring: LDR -> D34 | Sound OUT -> D27 | Relay IN -> D26 (through series blue LED)

#include <WiFi.h>
#include <WebServer.h>
#include "time.h"

// ---------- WI-FI (telefon hotspot bilgileri) ----------
const char* WIFI_ADI   = "wifi adı";
const char* WIFI_SIFRE = "şifre";

// ---------- PINS ----------
const int LDR_PIN   = 34;
const int SOUND_PIN = 27;
const int RELAY_PIN = 26;

// ---------- SETTINGS ----------
const int ROLE_ACIK = LOW;
const int SES_AKTIF = LOW;
const int KARANLIK_ESIK = 1500;
const int AYDINLIK_ESIK = 2000;
const unsigned long ALKIS_PENCERESI = 1000;
const unsigned long OLU_ZAMAN       = 150;
const int ROLE_KAPALI = (ROLE_ACIK == LOW) ? HIGH : LOW;

WebServer server(80);

bool gece = false;
bool lambaAcik = false;
float ldrOrt = 0;
int alkisSayisi = 0;
int oncekiSes = -1;
unsigned long sonAlkis = 0, ldrZamani = 0, raporZamani = 0;

unsigned long acikToplamMs = 0, acilisZamani = 0;
int engellenenAlkis = 0;

const int KAYIT = 10;
String bildirimler[KAYIT];
int bildirimSayisi = 0;

String saat() {
  struct tm t;
  if (getLocalTime(&t, 10)) {
    char b[9];
    strftime(b, sizeof(b), "%H:%M:%S", &t);
    return String(b);
  }
  return String(millis() / 1000) + " s";
}

void bildir(String mesaj) {
  String satir = saat() + " - " + mesaj;
  Serial.println("[NOTIFICATION] " + satir);
  for (int i = KAYIT - 1; i > 0; i--) bildirimler[i] = bildirimler[i - 1];
  bildirimler[0] = satir;
  if (bildirimSayisi < KAYIT) bildirimSayisi++;
}

void lambaAyarla(bool acik) {
  if (acik && !lambaAcik) acilisZamani = millis();
  if (!acik && lambaAcik) acikToplamMs += millis() - acilisZamani;
  lambaAcik = acik;
  digitalWrite(RELAY_PIN, acik ? ROLE_ACIK : ROLE_KAPALI);
}

unsigned long acikSureMs() {
  return acikToplamMs + (lambaAcik ? millis() - acilisZamani : 0);
}

void alkisIsle(int n) {
  if (!gece) {
    engellenenAlkis++;
    bildir("Daytime mode: the lamp stays off to save energy.");
    return;
  }
  if (n == 1) {
    if (lambaAcik) bildir("Single clap: the lamp is already on.");
    else { lambaAyarla(true); bildir("Single clap: the lamp was turned on."); }
  } else if (n == 2) {
    if (!lambaAcik) bildir("Double clap: the lamp is already off.");
    else { lambaAyarla(false); bildir("Double clap: the lamp was turned off."); }
  } else {
    bildir(String(n) + " claps detected: not recognised. Use 1 clap to turn on, 2 claps to turn off.");
  }
}

// ---------- WEB DASHBOARD ----------
const char SAYFA[] = R"rawliteral(
<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>EcoClap Dashboard</title>
<style>
body{font-family:Arial,sans-serif;background:#f2f4f3;margin:0;padding:16px;color:#222}
h1{font-size:22px;margin:0 0 12px}
.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.card{background:#fff;border-radius:10px;padding:14px;box-shadow:0 1px 3px rgba(0,0,0,.1)}
.label{font-size:13px;color:#666}.value{font-size:22px;font-weight:bold;margin-top:4px}
.on{color:#d48806}.off{color:#555}
ul{background:#fff;border-radius:10px;padding:10px 14px 10px 30px;box-shadow:0 1px 3px rgba(0,0,0,.1)}
li{margin:6px 0;font-size:14px}
#err{color:#c00;font-size:13px}
</style></head><body>
<h1>EcoClap Dashboard</h1>
<div class="cards">
<div class="card"><div class="label">Lamp</div><div class="value" id="lamp">-</div></div>
<div class="card"><div class="label">Mode</div><div class="value" id="mode">-</div></div>
<div class="card"><div class="label">Light level (LDR)</div><div class="value" id="ldr">-</div></div>
<div class="card"><div class="label">Lamp on-time</div><div class="value" id="ontime">-</div></div>
<div class="card"><div class="label">Claps blocked in daytime</div><div class="value" id="blocked">-</div></div>
<div class="card"><div class="label">Energy saved (vs. always-on lamp)</div><div class="value" id="saved">-</div></div>
</div>
<h2 style="font-size:18px;margin:18px 0 8px">Notifications</h2>
<ul id="list"><li>Waiting...</li></ul>
<div id="err"></div>
<script>
async function refresh(){
 try{
  const r=await fetch('/durum');const d=await r.json();
  const l=document.getElementById('lamp');
  l.textContent=d.lamba?'ON':'OFF';l.className='value '+(d.lamba?'on':'off');
  document.getElementById('mode').textContent=d.gece?'Night':'Day';
  document.getElementById('ldr').textContent=d.ldr;
  document.getElementById('ontime').textContent=d.acikDk+' min';
  document.getElementById('blocked').textContent=d.engellenen;
  const s=d.calismaDk>0?Math.round((1-d.acikDk/d.calismaDk)*100):0;
  document.getElementById('saved').textContent=s+'%';
  document.getElementById('list').innerHTML=d.bildirimler.length?d.bildirimler.map(b=>'<li>'+b+'</li>').join(''):'<li>No notifications yet</li>';
  document.getElementById('err').textContent='';
 }catch(e){document.getElementById('err').textContent='Connection lost, retrying...';}
}
setInterval(refresh,1000);refresh();
</script></body></html>
)rawliteral";

void anaSayfa() {
  server.send(200, "text/html; charset=utf-8", SAYFA);
}

void durumJson() {
  String j = "{";
  j += "\"lamba\":" + String(lambaAcik ? "true" : "false");
  j += ",\"gece\":" + String(gece ? "true" : "false");
  j += ",\"ldr\":" + String((int)ldrOrt);
  j += ",\"acikDk\":" + String(acikSureMs() / 60000.0, 1);
  j += ",\"calismaDk\":" + String(millis() / 60000.0, 1);
  j += ",\"engellenen\":" + String(engellenenAlkis);
  j += ",\"bildirimler\":[";
  for (int i = 0; i < bildirimSayisi; i++) {
    if (i) j += ",";
    j += "\"" + bildirimler[i] + "\"";
  }
  j += "]}";
  server.send(200, "application/json; charset=utf-8", j);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  lambaAyarla(false);
  pinMode(SOUND_PIN, INPUT);
  analogReadResolution(12);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_ADI, WIFI_SIFRE);
  Serial.print("Connecting to Wi-Fi");
  unsigned long bas = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - bas < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("DASHBOARD ADDRESS: http://");
    Serial.println(WiFi.localIP());
    configTime(3 * 3600, 0, "pool.ntp.org");
  } else {
    Serial.println("Wi-Fi connection failed, running without dashboard.");
  }

  server.on("/", anaSayfa);
  server.on("/durum", durumJson);
  server.begin();

  ldrOrt = analogRead(LDR_PIN);
  if (ldrOrt < KARANLIK_ESIK) {
    gece = true;
    lambaAyarla(true);
    bildir("It is dark: the lamp was turned on automatically.");
  } else {
    bildir("System started: daytime mode, lamp is off.");
  }
}

void loop() {
  server.handleClient();
  unsigned long simdi = millis();

  // 1) Light level
  if (simdi - ldrZamani >= 50) {
    ldrZamani = simdi;
    ldrOrt = ldrOrt * 0.9 + analogRead(LDR_PIN) * 0.1;
    if (!gece && ldrOrt < KARANLIK_ESIK) {
      gece = true;
      lambaAyarla(true);
      bildir("Evening detected: the lamp was turned on automatically.");
    } else if (gece && ldrOrt > AYDINLIK_ESIK) {
      gece = false;
      lambaAyarla(false);
      bildir("Morning detected: the lamp was turned off to save energy.");
    }
  }

  // 2) Clap detection
  int ses = digitalRead(SOUND_PIN);
  if (ses == SES_AKTIF && oncekiSes != SES_AKTIF && simdi - sonAlkis > OLU_ZAMAN) {
    alkisSayisi++;
    sonAlkis = simdi;
    Serial.println("  clap #" + String(alkisSayisi));
  }
  oncekiSes = ses;

  // 3) Clap window finished
  if (alkisSayisi > 0 && simdi - sonAlkis > ALKIS_PENCERESI) {
    alkisIsle(alkisSayisi);
    alkisSayisi = 0;
  }

  // 4) Serial status report
  if (simdi - raporZamani >= 2000) {
    raporZamani = simdi;
    Serial.print("LDR: ");
    Serial.print((int)ldrOrt);
    Serial.print(" | Mode: ");
    Serial.print(gece ? "NIGHT" : "DAY");
    Serial.print(" | Lamp: ");
    Serial.println(lambaAcik ? "ON" : "OFF");
  }
}