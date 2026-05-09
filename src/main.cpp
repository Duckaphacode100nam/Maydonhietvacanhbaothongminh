#include <WiFi.h>
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(LED_PIN, OUTPUT);

    dht.begin();

    WiFi.begin(ssid, password);

    while(WiFi.status() != WL_CONNECTED)
    {
        delay(1000);
        Serial.println("Connecting...");
    }

    Serial.println(WiFi.localIP());

    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        String html = index_html;
        html.replace("%STYLE%", style_css);
        html.replace("%SCRIPT%", script_js);

        request->send(200, "text/html", html);
    });

    server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        float t = dht.readTemperature();
        float h = dht.readHumidity();

        if(isnan(t) || isnan(h))
        {
            request->send(500, "text/plain", "Sensor Error");
            return;
        }

        if(t < minTemp) minTemp = t;
        if(t > maxTemp) maxTemp = t;

        sumTemp += t;
        countTemp++;

        float avg = sumTemp / countTemp;

        if(t >= TEMP_ALERT)
        {
            digitalWrite(BUZZER_PIN, HIGH);
            digitalWrite(LED_PIN, HIGH);
        }
        else
        {
            digitalWrite(BUZZER_PIN, LOW);
            digitalWrite(LED_PIN, LOW);
        }

        StaticJsonDocument<200> doc;

        doc["temperature"] = t;
        doc["humidity"] = h;
        doc["min"] = minTemp;
        doc["max"] = maxTemp;
        doc["avg"] = avg;
        doc["alert"] = TEMP_ALERT;

        String json;
        serializeJson(doc, json);

        request->send(200, "application/json", json);
    });

    server.begin();
}

void loop()
{
}