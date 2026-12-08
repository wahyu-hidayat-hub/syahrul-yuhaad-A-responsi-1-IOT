
#include <WiFi.h>
#include <WebServer.h>

// ==========================================
// 1. KONFIGURASI WIFI
// ==========================================

const char* ssid = "Mode Pesawat";
const char* password = "aaaaaaaa";

// Ganti sesuai WiFi yang digunakan.

// ==========================================
// 2. KONFIGURASI PIN SENSOR
// ==========================================

#define PIN_LDR 34
#define PIN_TRIG 5
#define PIN_ECHO 18

// ==========================================
// 3. WEB SERVER
// ==========================================

WebServer server(80);

// ==========================================
// 4. VARIABEL SENSOR
// ==========================================

int kondisiLDR = HIGH;
float jarak = -1;

String statusCahaya = "MENUNGGU";
String statusJarak = "MENUNGGU";

// ==========================================
// 5. MEMBACA SENSOR ULTRASONIC
// ==========================================

float bacaJarak() {

  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(PIN_TRIG, LOW);

  long durasi = pulseIn(PIN_ECHO, HIGH, 30000);

  if (durasi == 0) {
    return -1;
  }

  float hasilJarak = durasi * 0.0343 / 2;

  return hasilJarak;
}

// ==========================================
// 6. MEMBACA SEMUA SENSOR
// ==========================================

void bacaSensor() {

  // Membaca LDR digital
  kondisiLDR = digitalRead(PIN_LDR);

  if (kondisiLDR == LOW) {
    statusCahaya = "TERANG";
  } else {
    statusCahaya = "GELAP";
  }

  // Membaca Ultrasonic
  jarak = bacaJarak();

  if (jarak < 0) {
    statusJarak = "TIDAK TERDETEKSI";
  }
  else if (jarak <= 10) {
    statusJarak = "SANGAT DEKAT";
  }
  else if (jarak <= 30) {
    statusJarak = "DEKAT";
  }
  else if (jarak <= 100) {
    statusJarak = "SEDANG";
  }
  else {
    statusJarak = "JAUH";
  }
}

// ==========================================
// 7. HALAMAN DASHBOARD WEB
// ==========================================

void halamanDashboard() {

  String html = R"rawliteral(

  <!DOCTYPE html>
  <html lang="id">

  <head>

    <meta charset="UTF-8">

    <meta name="viewport"
    content="width=device-width, initial-scale=1">

    <title>Monitoring IoT ESP32</title>

    <style>

      * {
        box-sizing: border-box;
      }

      body {
        margin: 0;
        padding: 20px;
        font-family: Arial, sans-serif;
        background: #eef2f7;
        color: #1e293b;
      }

      .container {
        max-width: 850px;
        margin: auto;
      }

      .header {
        background: #123b70;
        color: white;
        padding: 30px 20px;
        border-radius: 15px;
        text-align: center;
      }

      .header h2 {
        margin: 0 0 10px;
      }

      .header p {
        color: #dbeafe;
        margin: 5px;
      }

      .wifi {
        background: #dcfce7;
        color: #166534;
        padding: 12px;
        border-radius: 10px;
        margin-top: 20px;
        text-align: center;
        font-weight: bold;
      }

      .grid {
        display: grid;
        grid-template-columns:
          repeat(auto-fit, minmax(220px, 1fr));
        gap: 18px;
        margin-top: 25px;
      }

      .card {
        background: white;
        padding: 25px;
        border-radius: 15px;
        box-shadow: 0 3px 12px
        rgba(0,0,0,0.08);
        text-align: center;
      }

      .card h3 {
        color: #64748b;
        font-size: 16px;
      }

      .value {
        font-size: 30px;
        font-weight: bold;
        color: #2563eb;
        margin: 20px 0;
      }

      .status {
        padding: 10px;
        border-radius: 8px;
        background: #dbeafe;
        color: #1d4ed8;
        font-weight: bold;
      }

      .footer {
        margin-top: 25px;
        text-align: center;
        color: #64748b;
        font-size: 13px;
      }

    </style>

  </head>

  <body>

    <div class="container">

      <div class="header">

        <h2>MONITORING IoT ESP32</h2>

        <p>Sensor LDR dan Ultrasonic SRF05</p>

        <p>Dashboard Monitoring Berbasis WiFi</p>

      </div>

      <div class="wifi">
        STATUS: ESP32 ONLINE
      </div>

      <div class="grid">

        <div class="card">

          <h3>SENSOR LDR</h3>

          <div class="value" id="cahaya">
            Memuat...
          </div>

          <div class="status" id="statusCahaya">
            Menunggu data
          </div>

        </div>

        <div class="card">

          <h3>SENSOR ULTRASONIC SRF05</h3>

          <div class="value" id="jarak">
            Memuat...
          </div>

          <div class="status" id="statusJarak">
            Menunggu data
          </div>

        </div>

      </div>

      <div class="footer">

        <p id="waktu">Memuat waktu...</p>

        <p>Pembaruan data setiap 1 detik</p>

        <p>ESP32 IoT Monitoring System</p>

      </div>

    </div>

    <script>

      async function updateData() {

        try {

          const response = await fetch('/data');

          if (!response.ok) {
            throw new Error("Gagal mengambil data");
          }

          const data = await response.json();

          document.getElementById("cahaya")
            .innerHTML = data.cahaya;

          document.getElementById("statusCahaya")
            .innerHTML = "Kondisi: " + data.cahaya;

          document.getElementById("jarak")
            .innerHTML = data.jarak < 0
              ? "--"
              : data.jarak + " cm";

          document.getElementById("statusJarak")
            .innerHTML = "Status: " + data.statusJarak;

          document.getElementById("waktu")
            .innerHTML = "Terakhir diperbarui: " +
            new Date().toLocaleTimeString();

        }

        catch(error) {

          document.getElementById("waktu")
            .innerHTML = "Koneksi terputus";

        }

      }

      updateData();

      setInterval(updateData, 1000);

    </script>

  </body>

  </html>

  )rawliteral";

  server.send(200, "text/html", html);
}

// ==========================================
// 8. MENGIRIM DATA SENSOR KE BROWSER
// ==========================================

void kirimData() {

  bacaSensor();

  String json = "{";

  json += "\"cahaya\":\"" + statusCahaya + "\",";

  json += "\"jarak\":" + String(jarak, 2) + ",";

  json += "\"statusJarak\":\"" + statusJarak + "\"";

  json += "}";

  server.send(200, "application/json", json);
}

// ==========================================
// 9. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(PIN_LDR, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  digitalWrite(PIN_TRIG, LOW);

  Serial.println();
  Serial.println("==================================");
  Serial.println("       SISTEM MONITORING IoT");
  Serial.println("        ESP32 + LDR + SRF05");
  Serial.println("==================================");

  // Menghubungkan WiFi
  WiFi.mode(WIFI_STA);

  WiFi.begin(ssid, password);

  Serial.println();
  Serial.println("INFORMASI KONEKSI WIFI");
  Serial.println("----------------------------------");

  Serial.print("Nama WiFi (SSID): ");
  Serial.println(ssid);

  Serial.println("Password WiFi   : ********");

  Serial.print("Status WiFi     : Menghubungkan");

  unsigned long mulai = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - mulai < 20000) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println("----------------------------------");

    Serial.println("WIFI BERHASIL TERHUBUNG!");

    Serial.print("Nama WiFi       : ");
    Serial.println(WiFi.SSID());

    Serial.print("Alamat IP       : ");
    Serial.println(WiFi.localIP());

    Serial.print("Kekuatan Sinyal : ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");

    Serial.print("Dashboard       : http://");
    Serial.println(WiFi.localIP());

    Serial.println("----------------------------------");

  } else {

    Serial.println();
    Serial.println("WIFI GAGAL TERHUBUNG!");

    Serial.println("Periksa SSID dan password.");

  }

  // Mengatur alamat halaman web
  server.on("/", halamanDashboard);

  // Mengatur alamat data sensor
  server.on("/data", kirimData);

  // Menjalankan server
  server.begin();

  Serial.println("WEB SERVER AKTIF!");

  Serial.println("==================================");

}

// ==========================================
// 10. LOOP
// ==========================================

void loop() {

  // Melayani permintaan browser
  server.handleClient();

  // Monitoring sensor setiap 1 detik
  static unsigned long waktuSebelumnya = 0;

  if (millis() - waktuSebelumnya >= 1000) {

    waktuSebelumnya = millis();

    bacaSensor();

    Serial.println();
    Serial.println("======= DATA SENSOR =======");

    Serial.print("Cahaya LDR : ");
    Serial.println(statusCahaya);

    Serial.print("Jarak      : ");

    if (jarak < 0) {

      Serial.println("Tidak terdeteksi");

    } else {

      Serial.print(jarak);
      Serial.println(" cm");

    }

    Serial.print("Status     : ");
    Serial.println(statusJarak);

    Serial.println("===========================");

  }

  // Memeriksa WiFi setiap 5 detik
  static unsigned long cekWiFi = 0;

  if (millis() - cekWiFi >= 5000) {

    cekWiFi = millis();

    if (WiFi.status() == WL_CONNECTED) {

      Serial.print("[WIFI] Terhubung | IP: ");

      Serial.print(WiFi.localIP());

      Serial.print(" | Sinyal: ");

      Serial.print(WiFi.RSSI());

      Serial.println(" dBm");

    } else {

      Serial.println("[WIFI] Koneksi terputus!");

      Serial.println("[WIFI] Mencoba menyambungkan ulang...");

      WiFi.disconnect();

      WiFi.begin(ssid, password);

    }

  }

}
