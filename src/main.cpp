#include <WiFi.h>
#include <WebServer.h>
#include "DHT.h"

// ================= WIFI =================
const char* ssid = "Tiny Cafe 1";
const char* password = "12345678";

const char* apSsid = "MDNVCB_Web_Dashboard";
const char* apPassword = "87654321";

// ================= DHT =================
#define DHTPIN 15
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// ================= SERVER =================
WebServer server(80);

float lastTemperature = NAN;
float lastHumidity = NAN;

// ================= API =================
void handleRoot()
{
    String html = R"HTML(
<!DOCTYPE html>
<html lang="vi">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>MDNVCB Dashboard</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        body{margin:0;font-family:Arial,sans-serif;background:#0f172a;color:#fff}
        .container{max-width:1100px;margin:0 auto;padding:24px}
        .card{background:#1e293b;border-radius:16px;padding:18px;margin:14px 0;box-shadow:0 8px 24px rgba(0,0,0,.25)}
        .grid{display:grid;grid-template-columns:2fr 1fr;gap:14px}
        .big{font-size:56px;font-weight:700;color:#38bdf8}
        .row{display:flex;gap:14px;flex-wrap:wrap}
        .mini{min-width:160px;flex:1}
        .warn{font-weight:700}
        canvas{width:100% !important;height:320px !important}
        @media (max-width: 800px){.grid{grid-template-columns:1fr}.big{font-size:44px}}
    </style>
</head>
<body>
    <div class="container">
        <h1>SMART ENVIRONMENT MONITORING</h1>
        <p>Realtime Temperature & Humidity Dashboard</p>

        <div class="grid">
            <div class="card">
                <div>Temperature</div>
                <div class="big" id="temp">--°C</div>
                <div class="warn" id="warning">Connecting...</div>
            </div>

            <div class="card">
                <div>Humidity</div>
                <div class="big" style="font-size:40px" id="hum">--%</div>
                <div>ESP32 IP: 192.168.1.158</div>
            </div>
        </div>

        <div class="card">
            <canvas id="tempChart"></canvas>
        </div>

        <div class="row">
            <div class="card mini">Min: <span id="min">--</span>°C</div>
            <div class="card mini">Max: <span id="max">--</span>°C</div>
            <div class="card mini">Avg: <span id="avg">--</span>°C</div>
        </div>
    </div>

    <script>
        const chartCtx = document.getElementById('tempChart').getContext('2d');
        const labels = [];
        const tempData = [];
        let minTemp = Infinity, maxTemp = -Infinity, sumTemp = 0, count = 0;

        const chart = new Chart(chartCtx, {
            type: 'line',
            data: {
                labels,
                datasets: [{
                    label: 'Temperature',
                    data: tempData,
                    borderColor: '#38bdf8',
                    backgroundColor: 'rgba(56,189,248,0.2)',
                    fill: true,
                    tension: 0.35
                }]
            },
            options: {
                responsive: true,
                plugins: { legend: { labels: { color: '#fff' } } },
                scales: {
                    x: { ticks: { color: '#fff' }, grid: { color: 'rgba(255,255,255,0.1)' } },
                    y: { ticks: { color: '#fff' }, grid: { color: 'rgba(255,255,255,0.1)' } }
                }
            }
        });

        async function getData() {
            try {
                const res = await fetch('/data');
                if (!res.ok) throw new Error('HTTP ' + res.status);
                const data = await res.json();

                const temp = Number(data.temperature);
                const hum = Number(data.humidity);

                document.getElementById('temp').textContent = temp.toFixed(1) + '°C';
                document.getElementById('hum').textContent = hum.toFixed(1) + '%';

                minTemp = Math.min(minTemp, temp);
                maxTemp = Math.max(maxTemp, temp);
                sumTemp += temp;
                count += 1;

                document.getElementById('min').textContent = minTemp.toFixed(1);
                document.getElementById('max').textContent = maxTemp.toFixed(1);
                document.getElementById('avg').textContent = (sumTemp / count).toFixed(1);
                document.getElementById('warning').textContent = temp >= 35 ? '⚠ HIGH TEMPERATURE DETECTED' : '✅ SYSTEM RUNNING NORMALLY';

                labels.push(new Date().toLocaleTimeString());
                tempData.push(temp);
                if (labels.length > 20) {
                    labels.shift();
                    tempData.shift();
                }
                chart.update();
            } catch (err) {
                document.getElementById('warning').textContent = '❌ ' + err.message;
            }
        }

        getData();
        setInterval(getData, 2000);
    </script>
</body>
</html>
    )HTML";
    server.send(200, "text/html; charset=utf-8", html);
}

void handleNotFound()
{
    server.send(404, "text/plain", "Not Found");
}

void handleData()
{
    float temperature = NAN;
    float humidity = NAN;

    // DHT11 can fail on the first read; retry a few times before giving up.
    for (int i = 0; i < 3; i++)
    {
        temperature = dht.readTemperature();
        humidity = dht.readHumidity();

        if (!isnan(temperature) && !isnan(humidity))
        {
            break;
        }

        delay(100);
    }

    // Kiểm tra lỗi cảm biến
    if (isnan(temperature) || isnan(humidity))
    {
        Serial.println("DHT read failed (NaN)");

        // If we already have a valid previous sample, return it instead of HTTP 500.
        if (!isnan(lastTemperature) && !isnan(lastHumidity))
        {
            String fallbackJson = "{";
            fallbackJson += "\"temperature\":" + String(lastTemperature);
            fallbackJson += ",";
            fallbackJson += "\"humidity\":" + String(lastHumidity);
            fallbackJson += ",";
            fallbackJson += "\"stale\":true";
            fallbackJson += "}";

            server.sendHeader("Access-Control-Allow-Origin", "*");
            server.send(200,
                        "application/json",
                        fallbackJson);
            return;
        }

        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.send(500,
                    "application/json",
                    "{\"error\":\"Sensor Error\",\"message\":\"Check DHT wiring and power\"}");

        return;
    }

    lastTemperature = temperature;
    lastHumidity = humidity;

    // Tạo JSON thủ công
    String json = "{";
    
    json += "\"temperature\":";
    json += String(temperature);

    json += ",";

    json += "\"humidity\":";
    json += String(humidity);

    json += "}";

    // Gửi JSON (với header CORS để trình duyệt cho phép request từ khác nguồn)
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200,
                "application/json",
                json);
}

// ================= SETUP =================
void setup()
{
    Serial.begin(115200);

    // Khởi động cảm biến
    dht.begin();
    delay(1500);

    // Kết nối WiFi
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    Serial.print("Connecting to WiFi");

    unsigned long startAttemptTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 15000)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("WiFi Connected");
        Serial.print("ESP32 IP Address: ");
        Serial.println(WiFi.localIP());
    }
    else
    {
        Serial.println("WiFi failed, starting AP fallback");
        WiFi.mode(WIFI_AP);
        WiFi.softAP(apSsid, apPassword);
        Serial.print("AP SSID: ");
        Serial.println(apSsid);
        Serial.print("ESP32 AP IP Address: ");
        Serial.println(WiFi.softAPIP());
    }

    // API
    server.on("/", HTTP_GET, handleRoot);
    server.on("/data",
              HTTP_GET,
              handleData);

    server.onNotFound(handleNotFound);

    // Start server
    server.begin();

    Serial.println("Server Started");
}

// ================= LOOP =================
void loop()
{
    server.handleClient();
}