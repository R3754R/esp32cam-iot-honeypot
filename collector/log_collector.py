import json
from datetime import datetime
import paho.mqtt.client as mqtt

BROKER = "127.0.0.1"
PORT = 1883
TOPIC = "honeypot/esp32cam/alerts"
LOG_FILE = "honeypot_alerts.log"

def on_connect(client, userdata, flags, rc):
    print(f"Konek ke Mosquitto (rc={rc}), subscribe ke: {TOPIC}")
    client.subscribe(TOPIC)

def on_message(client, userdata, msg):
    waktu = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    raw = msg.payload.decode("utf-8", errors="ignore")
    try:
        data = json.loads(raw)
        data["timestamp"] = waktu
        hasil = json.dumps(data)
    except Exception:
        hasil = f"[{waktu}] {raw}"

    print(hasil)
    with open(LOG_FILE, "a", encoding="utf-8") as f:
        f.write(hasil + "\n")

client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message
client.connect(BROKER, PORT, 60)
client.loop_forever()