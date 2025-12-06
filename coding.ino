#include <SoftwareSerial.h>
#include "DHT.h"

#define DHTPIN 13       // DHT22 pada pin digital 13
#define DHTTYPE DHT22   // Tipe sensornya

DHT dht(DHTPIN, DHTTYPE);

SoftwareSerial esp(2, 3); // RX = D2, TX = D3

String ssid = "putra";
String pass = "12345678";

void sendCmd(String cmd, int wait = 1000) {
  esp.println(cmd);
  delay(wait);
  while (esp.available()) Serial.write(esp.read());
}

void setup() {
  Serial.begin(9600);
  esp.begin(115200);  // Sesuaikan baudrate ESP

  dht.begin();

  Serial.println("Setup ESP8266 Web Server...");
  delay(2000);

  sendCmd("AT+RST", 3000);
  sendCmd("AT+CWMODE=1");

  String join = "AT+CWJAP=\"" + ssid + "\",\"" + pass + "\"";
  sendCmd(join, 6000);

  sendCmd("AT+CIPMUX=1");
  sendCmd("AT+CIPSERVER=1,80");
  Serial.println("Web server running on port 80");
}

void loop() {

  if (esp.available()) {
    String req = esp.readString();
    Serial.println(req);

    // Ambil ID koneksi (0–4)
    int id = req.substring(0, 1).toInt();

    // Baca sensor
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    // Cek error
    if (isnan(h) || isnan(t)) {
      Serial.println("Gagal baca dari DHT22");
      return;
    }

    // Buat isi web
    String html = 
      "HTTP/1.1 200 OK\r\n"
      "Content-Type: text/html\r\n"
      "Connection: close\r\n\r\n"
      "<h1>Data DHT22</h1>"
      "<p>Suhu: " + String(t, 1) + " °C</p>"
      "<p>Kelembaban: " + String(h, 1) + " %</p>";

    // Kirim panjang data
    String cmd = "AT+CIPSEND=" + String(id) + "," + String(html.length());
    sendCmd(cmd, 500);

    // Kirim HTML
    esp.print(html);
    delay(300);

    // Tutup koneksi
    String closeCmd = "AT+CIPCLOSE=" + String(id);
    sendCmd(closeCmd, 200);
  }

}
