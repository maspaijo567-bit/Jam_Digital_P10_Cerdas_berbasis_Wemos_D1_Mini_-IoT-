#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#define ARDUINOJSON_ENABLE_PROGMEM 0
#include <ArduinoJson.h>
#include <NTPClient.h>
#include <WiFiUDP.h>
#include <RtcDS1302.h>
#include <DMDESP.h>
#include <fonts/Font3x5.h>
#include <fonts/Font5x6.h>

// --- LIBRARY WEB SERVER & MEMORI ---
#include <ESP8266WebServer.h>
#include <EEPROM.h>

// ==========================================
// KONFIGURASI PIN (BEBAS GANGGUAN HARDWARE)
// ==========================================
#define RELAY1 TX
#define RELAY2 D1   // Relay 2 di D1 (Sinyal sangat bersih)
#define LDR_PIN A0

// RTC DS1302: RST di RX (GPIO3), CLK=D2, DAT=D4
ThreeWire myWire(D4, D2, 3); 
RtcDS1302<ThreeWire> Rtc(myWire);
DMDESP display(1, 1);

// Web Server pada port 80
ESP8266WebServer server(80);

// --- VARIABEL WIFI & CUACA ---
char eepromSsid[32] = "nama_wifi";
char eepromPass[32] = "password_wifi";
String apiKey       = "apiKey_openweathermap";
String city         = "nama_kota";

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "time.google.com", 25200);

String cuacaInfo = "wait";
unsigned long lastWeatherUpdate = 0, lastSync = 0, lastScrollTime = 0, lastLDRCheck = 0;
int scrollPos = 32;

// --- VARIABEL JAM & MENIT RELAY ---
int jamOnR1, mntOnR1, jamOffR1, mntOffR1;
int jamOnR2, mntOnR2, jamOffR2, mntOffR2;

// Fungsi membaca string dari EEPROM
String readStringFromEEPROM(int offset) {
  String text = "";
  for (int i = 0; i < 32; ++i) {
    char c = char(EEPROM.read(offset + i));
    if (c == '\0') break;
    text += c;
  }
  return text;
}

// Fungsi menulis string ke EEPROM
void writeStringToEEPROM(int offset, String text) {
  for (int i = 0; i < 32; ++i) {
    if (i < text.length()) {
      EEPROM.write(offset + i, text[i]);
    } else {
      EEPROM.write(offset + i, '\0');
    }
  }
}

// Fungsi Tampilan Web Server (HTML + CSS)
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>body{font-family:Arial; margin:20px; background:#f0f2f5;} h2{color:#1a365d;} .card{background:white; padding:20px; border-radius:8px; box-shadow:0 2px 4px rgba(0,0,0,0.1); margin-bottom:15px;} input[type=text], input[type=password]{width:100%; padding:10px; margin:5px 0 15px 0; border:1px solid #ccc; border-radius:4px; box-sizing:border-box;} input[type=number]{width:50px; padding:8px; margin:5px; text-align:center;} input[type=submit]{background:#38a169; color:white; border:none; padding:12px 20px; border-radius:4px; cursor:pointer; font-size:16px; width:100%;}</style>";
  html += "</head><body>";
  html += "<h2>Pusat Pengaturan Jam P10</h2>";
  
  html += "<form action='/simpan' method='POST'>";
  
  // 1. Form Pengaturan WiFi
  html += "<div class='card'>";
  html += "<h3>1. Pengaturan Koneksi WiFi</h3>";
  html += "Nama WiFi: <input type='text' name='wifissid' value='" + String(eepromSsid) + "' placeholder='Masukkan nama WiFi'>";
  html += "Password: <input type='password' name='wifipass' value='" + String(eepromPass) + "' placeholder='Masukkan password WiFi'>";
  html += "</div>";

  // 2. Form Relay 1
  html += "<div class='card'>";
  html += "<h3>2. Jadwal Relay 1 (TX)</h3>";
  html += "Waktu ON : <input type='number' name='jon1' min='0' max='23' value='" + String(jamOnR1) + "'> : <input type='number' name='mon1' min='0' max='59' value='" + String(mntOnR1) + "'><br>";
  html += "Waktu OFF: <input type='number' name='joff1' min='0' max='23' value='" + String(jamOffR1) + "'> : <input type='number' name='moff1' min='0' max='59' value='" + String(mntOffR1) + "'><br>";
  html += "</div>";
  
  // 3. Form Relay 2
  html += "<div class='card'>";
  html += "<h3>3. Jadwal Relay 2 (D1)</h3>";
  html += "Waktu ON : <input type='number' name='jon2' min='0' max='23' value='" + String(jamOnR2) + "'> : <input type='number' name='mon2' min='0' max='59' value='" + String(mntOnR2) + "'><br>";
  html += "Waktu OFF: <input type='number' name='joff2' min='0' max='23' value='" + String(jamOffR2) + "'> : <input type='number' name='moff2' min='0' max='59' value='" + String(mntOffR2) + "'><br>";
  html += "</div>";
  
  html += "<input type='submit' value='Simpan & Hubungkan Alat'>";
  html += "</form></body></html>";
  
  server.send(200, "text/html", html);
}

// Fungsi Memproses Data dari HP
void handleSimpan() {
  String baruSsid = server.arg("wifissid");
  String baruPass = server.arg("wifipass");
  
  if (server.hasArg("jon1")) jamOnR1 = server.arg("jon1").toInt();
  if (server.hasArg("mon1")) mntOnR1 = server.arg("mon1").toInt();
  if (server.hasArg("joff1")) jamOffR1 = server.arg("joff1").toInt();
  if (server.hasArg("moff1")) mntOffR1 = server.arg("moff1").toInt();
  
  if (server.hasArg("jon2")) jamOnR2 = server.arg("jon2").toInt();
  if (server.hasArg("mon2")) mntOnR2 = server.arg("mon2").toInt();
  if (server.hasArg("joff2")) jamOffR2 = server.arg("joff2").toInt();
  if (server.hasArg("moff2")) mntOffR2 = server.arg("moff2").toInt();

  // Simpan string WiFi ke EEPROM (Alamat offset 10-74)
  writeStringToEEPROM(10, baruSsid);
  writeStringToEEPROM(42, baruPass);

  // Simpan nilai Relay ke EEPROM (Alamat offset 0-7)
  EEPROM.write(0, jamOnR1);  EEPROM.write(1, mntOnR1);
  EEPROM.write(2, jamOffR1); EEPROM.write(3, mntOffR1);
  EEPROM.write(4, jamOnR2);  EEPROM.write(5, mntOnR2);
  EEPROM.write(6, jamOffR2); EEPROM.write(7, mntOffR2);
  EEPROM.commit();

  String s = "<html><head><meta name='viewport' content='width=device-width, initial-scale=1.0'></head><body style='font-family:Arial; text-align:center; margin-top:50px;'><h3>Data Berhasil Disimpan!</h3><p>Wemos akan melakukan restart untuk terhubung ke WiFi baru.</p></body></html>";
  server.send(200, "text/html", s);

  delay(2000);
  ESP.restart(); // Wemos otomatis mulai ulang untuk menerapkan WiFi baru
}

void updateWeather() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClient client;
    HTTPClient http;
    String url = "http://api.openweathermap.org/data/2.5/weather?q=" + city + ",ID&units=metric&appid=" + apiKey;
    http.begin(client, url);
    if (http.GET() > 0) {
      StaticJsonDocument<1024> doc;
      deserializeJson(doc, http.getString());
      float temp = doc["main"]["temp"];
      cuacaInfo = String(temp, 1) + "C";
    }
    http.end();
    lastWeatherUpdate = millis();
  }
}

void updateBrightness() {
  int ldrRaw = analogRead(LDR_PIN); 
  int brightness = map(ldrRaw, 0, 1024, 20, 180); 
  brightness = constrain(brightness, 20, 180);
  display.setBrightness(brightness);
}

void setup() {
  EEPROM.begin(512);
  
  // 1. Ambil Data Relay dari EEPROM
  jamOnR1  = EEPROM.read(0); mntOnR1  = EEPROM.read(1);
  jamOffR1 = EEPROM.read(2); mntOffR1 = EEPROM.read(3);
  jamOnR2  = EEPROM.read(4); mntOnR2  = EEPROM.read(5);
  jamOffR2 = EEPROM.read(6); mntOffR2 = EEPROM.read(7);

  // 2. Ambil Data WiFi dari EEPROM
  String savedSsid = readStringFromEEPROM(10);
  String savedPass = readStringFromEEPROM(42);
  savedSsid.toCharArray(eepromSsid, 32);
  savedPass.toCharArray(eepromPass, 32);

  // Validasi (Jika memori kosong, gunakan bawaan awal)
  if(jamOnR1 > 23 || mntOnR1 > 59)   { jamOnR1 = 18; mntOnR1 = 0; }
  if(jamOffR1 > 23 || mntOffR1 > 59) { jamOffR1 = 5;  mntOffR1 = 0; }
  if(jamOnR2 > 23 || mntOnR2 > 59)   { jamOnR2 = 18; mntOnR2 = 0; }
  if(jamOffR2 > 23 || mntOffR2 > 59) { jamOffR2 = 22; mntOffR2 = 0; }

  // Jika memori WiFi kosong, isi dengan WiFi default ZEARA
  if (savedSsid.length() == 0) {
    String("ZEARA").toCharArray(eepromSsid, 32);
    String("12345678").toCharArray(eepromPass, 32);
  }

  // 3. Bersihkan sisa Serial agar pin RX aman untuk RTC
  Serial.begin(115200);
  Serial.flush();
  delay(50);
  Serial.end(); 
  pinMode(3, INPUT); 
  delay(50);
  pinMode(3, FUNCTION_3); 
  delay(50);

  // 4. Inisialisasi Pin Relay
  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);
  digitalWrite(RELAY1, HIGH); 
  digitalWrite(RELAY2, HIGH);

  // 5. Mulai Tampilan P10
  display.start();
  display.setBrightness(20); 

  // ==========================================
  // KONEKSI DUAL WIFI (MODE AP + STA)
  // ==========================================
  WiFi.mode(WIFI_AP_STA);
  // Pancarkan WiFi bernama "Jam_P10_Config" untuk pengaturan
  WiFi.softAP("Jam_P10_Config", "12345678"); 
  // Coba terhubung ke WiFi rumah sesuai isi EEPROM
  WiFi.begin(eepromSsid, eepromPass);

  Rtc.Begin();
  timeClient.begin();

  server.on("/", handleRoot);
  server.on("/simpan", handleSimpan);
  server.begin(); 
}

void loop() {
  server.handleClient(); // Pantau Web Server terus-menerus

  if (WiFi.status() == WL_CONNECTED && (millis() - lastSync > 7200000UL || lastSync == 0)) {
    if (timeClient.update()) {
      unsigned long epochTime = timeClient.getEpochTime();
      struct tm *ptm = gmtime((time_t *)&epochTime);
      int thn = ptm->tm_year + 1900;
      if (thn > 2025 && thn < 2028) {
        RtcDateTime ntpTime(thn, ptm->tm_mon + 1, ptm->tm_mday, 
                            timeClient.getHours(), timeClient.getMinutes(), timeClient.getSeconds());
        Rtc.SetDateTime(ntpTime);
        lastSync = millis();
      }
    }
  }

  if (millis() - lastWeatherUpdate > 1800000UL) updateWeather();
  if (millis() - lastLDRCheck > 5000) { updateBrightness(); lastLDRCheck = millis(); }

  RtcDateTime now = Rtc.GetDateTime();
  int jam = now.Hour();
  int menit = now.Minute();

  int waktuSekarang = (jam * 60) + menit;
  int waktuOnR1    = (jamOnR1 * 60) + mntOnR1;
  int waktuOffR1   = (jamOffR1 * 60) + mntOffR1;
  int waktuOnR2    = (jamOnR2 * 60) + mntOnR2;
  int waktuOffR2   = (jamOffR2 * 60) + mntOffR2;

  // --- KONTROL RELAY 1 (Di pin TX) ---
  if (waktuOnR1 > waktuOffR1) {
    if (waktuSekarang >= waktuOnR1 || waktuSekarang < waktuOffR1) digitalWrite(RELAY1, LOW);
    else digitalWrite(RELAY1, HIGH);
  } else {
    if (waktuSekarang >= waktuOnR1 && waktuSekarang < waktuOffR1) digitalWrite(RELAY1, LOW);
    else digitalWrite(RELAY1, HIGH);
  }

  // --- KONTROL RELAY 2 (Di pin D1 - Stabil & Aman) ---
  if (waktuOnR2 > waktuOffR2) {
    if (waktuSekarang >= waktuOnR2 || waktuSekarang < waktuOffR2) digitalWrite(RELAY2, LOW);
    else digitalWrite(RELAY2, HIGH);
  } else {
    if (waktuSekarang >= waktuOnR2 && waktuSekarang < waktuOffR2) digitalWrite(RELAY2, LOW);
    else digitalWrite(RELAY2, HIGH);
  }

  // --- UPDATE TAMPILAN P10 ---
  char jamStr[6], tglStr[11];
  sprintf(jamStr, "%02d:%02d", jam, menit);
  sprintf(tglStr, "%02d/%02d/%04d", now.Day(), now.Month(), now.Year());
  String teksJalan = String(tglStr) + " | " + city + " | " + cuacaInfo + "   ";

  if (millis() - lastScrollTime > 100) {
    scrollPos--;
    if (scrollPos < -160) scrollPos = 32;
    lastScrollTime = millis();
  }

  display.clear();
  display.setFont(Font5x6);
  display.drawText(2, 1, jamStr); 
  display.setFont(Font3x5);
  display.drawText(scrollPos, 7, teksJalan); 
  display.loop(); 
}