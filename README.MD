# ESP32-CAM IoT Honeypot & MQTT Log Collector

Simulasi *low-interaction honeypot* menggunakan mikrokontroler **ESP32-CAM** yang meniru tampilan login web admin IP Camera (`HTTP/80`). Setiap akses ke halaman login, percobaan *brute-force*, maupun *scanning* direktori dikirimkan secara *real-time* lewat protokol **MQTT** ke server **Ubuntu** untuk disimpan sebagai log serangan.

## Gambaran Sistem
Karena memori flash di ESP32-CAM terbatas untuk menyimpan log dalam jumlah banyak, pencatatan log dipisah ke server terpusat dalam satu jaringan lokal:
- **Node Honeypot:** AI-Thinker ESP32-CAM (Wi-Fi 2.4 GHz, IP `192.168.1.9`) menjalankan web server palsu di port `80`.
- **Broker & Collector:** VM Ubuntu Server di VMware (mode jaringan *Bridged*, IP `192.168.1.8`) menjalankan **Eclipse Mosquitto** pada port `1883` dengan topik `honeypot/esp32cam/alerts`.

## Endpoint Jebakan
- `GET /` — Menampilkan halaman form login palsu (`IPCam Admin Login`).
- `POST /login` — Menangkap input `username` dan `password` yang dikirim penyerang lalu membalas dengan `401 Unauthorized`.
- `GET /status` — Mengembalikan respons JSON status kamera palsu untuk memancing *scanner* perangkat IoT.
- `404 Handler` — Mencatat setiap percobaan akses ke *path* sensitif seperti `/admin/config.bak`.

## Cara Menjalankan

### 1. Setup Broker & Collector di Ubuntu Server
Install Mosquitto dan buka akses listener pada jaringan lokal:
```bash
sudo apt update && sudo apt install -y mosquitto mosquitto-clients python3-paho-mqtt
echo -e "listener 1883 0.0.0.0\nallow_anonymous true" | sudo tee /etc/mosquitto/conf.d/listener.conf
sudo systemctl restart mosquitto
# ESP32-CAM IoT Honeypot & MQTT Log Collector

Simulasi *low-interaction honeypot* menggunakan mikrokontroler **ESP32-CAM** yang meniru tampilan login web admin IP Camera (`HTTP/80`). Setiap akses ke halaman login, percobaan *brute-force*, maupun *scanning* direktori dikirimkan secara *real-time* lewat protokol **MQTT** ke server **Ubuntu** untuk disimpan sebagai log serangan.

## Gambaran Sistem
Karena memori flash di ESP32-CAM terbatas untuk menyimpan log dalam jumlah banyak, pencatatan log dipisah ke server terpusat dalam satu jaringan lokal:
- **Node Honeypot:** AI-Thinker ESP32-CAM (Wi-Fi 2.4 GHz, IP `192.168.1.9`) menjalankan web server palsu di port `80`.
- **Broker & Collector:** VM Ubuntu Server di VMware (mode jaringan *Bridged*, IP `192.168.1.8`) menjalankan **Eclipse Mosquitto** pada port `1883` dengan topik `honeypot/esp32cam/alerts`.

## Endpoint Jebakan
- `GET /` — Menampilkan halaman form login palsu (`IPCam Admin Login`).
- `POST /login` — Menangkap input `username` dan `password` yang dikirim penyerang lalu membalas dengan `401 Unauthorized`.
- `GET /status` — Mengembalikan respons JSON status kamera palsu untuk memancing *scanner* perangkat IoT.
- `404 Handler` — Mencatat setiap percobaan akses ke *path* sensitif seperti `/admin/config.bak`.

## Cara Menjalankan

### 1. Setup Broker & Collector di Ubuntu Server
Install Mosquitto dan buka akses listener pada jaringan lokal:
```bash
sudo apt update && sudo apt install -y mosquitto mosquitto-clients python3-paho-mqtt
echo -e "listener 1883 0.0.0.0\nallow_anonymous true" | sudo tee /etc/mosquitto/conf.d/listener.conf
sudo systemctl restart mosquitto
```

Jalankan script pencatat log:
```bash
python3 collector/log_collector.py
```

### 2. Upload Firmware ke ESP32-CAM
1. Copy `firmware/config.example.h` menjadi `firmware/config.h`, lalu isi SSID Wi-Fi **2.4 GHz**, password Wi-Fi, dan IP VM Ubuntu (`192.168.1.8`).
2. Buka `firmware/esp32_honeypot.ino` di Arduino IDE, pilih board **AI Thinker ESP32-CAM**, lalu upload pada baud rate `115200`.

## Hasil Pengujian

Simulasi dilakukan dari host (`192.168.1.5`) menggunakan `curl` untuk menguji akses portal, percobaan login, dan pencarian file konfigurasi:

```bash
curl -i http://192.168.1.9/
curl -X POST http://192.168.1.9/login -d "username=admin&password=password123"
curl -i http://192.168.1.9/admin/config.bak
```

### Sisi Penyerang
![Simulasi Serangan](docs/attacker-simulation.png)

### Log Alert di Ubuntu Server
![Log MQTT Ubuntu](docs/ubuntu-mqtt-alerts.png)