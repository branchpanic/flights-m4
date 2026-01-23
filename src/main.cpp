#include <Adafruit_NeoPixel.h>
#include <Adafruit_Protomatter.h>
#include <Arduino.h>
#include <HttpClient.h>
#include <SPI.h>
#include <WiFiNINA.h>

#include "config.h"
#include "flight_view.h"
#include "flightradar_client.h"
#include "icons.h"
#include "pin_config.h"
#include "scrolling_label.h"

#define FLIGHTS_SIZE 8

#if FM4_USE_SSL
WiFiSSLClient wifi_client;
#else
WiFiClient wifi_client;
#endif

FlightRadarClient flightradar_client {
    wifi_client, FM4_FR24_DATA_CLOUD_HOST, FM4_FR24_DATA_LIVE_HOST,
    FM4_FR24_PORT,
    Bounds::around_point(FM4_SCAN_LAT, FM4_SCAN_LON, FM4_SCAN_RADIUS_KM)
};

Adafruit_NeoPixel neopixel {
    NEOPIXEL_COUNT,
    NEOPIXEL
};

// TODO: use constants for magic numbers
Adafruit_Protomatter matrix {
    64, 4, 1, rgbPins, 4, addrPins, clockPin, latchPin, oePin, false
};

Flight flights[FLIGHTS_SIZE];
int flights_found = 0;

void neopixel_show_pending()
{
    neopixel.setPixelColor(0, neopixel.Color(0, 0, 255));
    neopixel.show();
}

void neopixel_show_error()
{
    neopixel.setPixelColor(0, neopixel.Color(255, 0, 0));
    neopixel.show();
}

void neopixel_show_ok()
{
    neopixel.setPixelColor(0, neopixel.Color(0, 255, 0));
    neopixel.show();
}

void neopixel_off()
{
    neopixel.clear();
    neopixel.show();
}

void wait_until_connected()
{
    int status = WiFi.begin(FM4_WIFI_SSID, FM4_WIFI_PASSWORD);
    while (status != WL_CONNECTED) {
        delay(5000);
        Serial.println("Waiting for connection...");
        status = WiFi.begin(FM4_WIFI_SSID, FM4_WIFI_PASSWORD);
    }
}

void setup()
{
    Serial.begin(9600);

    HttpClient::kUserAgent = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
                             "AppleWebKit/537.36 (KHTML, like Gecko) "
                             "Chrome/58.0.3029.110 "
                             "Safari/537.3";

    neopixel.begin();
    neopixel.setBrightness(8);
    neopixel.show(); // apply brightness

    neopixel_show_pending();

    if (matrix.begin() != PROTOMATTER_OK) {
        neopixel_show_error();
        Serial.println("Protomatter initialization failed");
        while (true) {
            delay(1000);
        }
    }

    WiFi.setPins(SPIWIFI_SS, SPIWIFI_ACK, ESP32_RESETN, ESP32_GPIO0, &SPIWIFI);
    while (WiFi.status() == WL_NO_MODULE) {
        Serial.println("Communication with WiFi module failed!");
        delay(1000);
    }

#ifdef FM4_OFFLINE_TEST
    Serial.println("FM4_OFFLINE_TEST is defined. Not connecting to WiFi. Test data will be used");
#else
    wait_until_connected();

    Serial.printf("Connected to SSID: %s", WiFi.SSID());
    Serial.println();
    Serial.print("  IP: ");
    Serial.print(WiFi.localIP());
    Serial.println();
#endif
}

enum class State {
    idle,
    fetching_flights,
    displaying_flights,
};

State state = State::fetching_flights;
int get_test_flights()
{
    flights[0] = Flight::from_minimal("SFO", "DEN", "ASDF", "UA1");
    flights[1] = Flight::from_minimal("JFK", nullptr, "ASDF", nullptr);
    return 2;
}

const Time displaying_flights_default_timeout = FM4_REFRESH_PERIOD_SEC * 1000;
Timer displaying_flights_timer { displaying_flights_default_timeout };

MultiFlightView multi_flight_view { FM4_HOME_AIRPORT_IATA };

void enter_state(State new_state)
{
    switch (new_state) {
    case State::idle: {
        Serial.println("Entering idle");
        break;
    }
    case State::fetching_flights: {
        Serial.println("Entering fetching_flights");
        break;
    }
    case State::displaying_flights: {
        Serial.println("Entering displaying_flights");
        multi_flight_view.set_flights(flights, flights_found);

        // The default timeout is usually enough, but when there are a lot of flights,
        // make sure the state lasts long enough to display them all.
        auto timeout = max(
            displaying_flights_default_timeout,
            multi_flight_view.full_display_time());
        Serial.printf("Flight display will last for %d ms", timeout);
        Serial.println();

        displaying_flights_timer.set_timeout(timeout);
        displaying_flights_timer.reset();
        break;
    }
    default:
        break;
    }
}

void loop()
{
    auto old_state = state;

    switch (state) {
    case State::idle: {
        Serial.println("Idle...");
        neopixel_off();

        matrix.fillScreen(0x0000);
        matrix.drawBitmap(matrix.width() / 2 - 5, matrix.height() / 2 - 5, icon_idle, 10, 10, matrix.color565(255, 255, 255));
        matrix.show();

        delay(FM4_REFRESH_PERIOD_SEC * 1000);

        state = State::fetching_flights;
        break;
    }
    case State::fetching_flights: {
        Serial.println("Fetching flights...");
        neopixel_show_pending();

#ifdef FM4_OFFLINE_TEST
        flights_found = get_test_flights();
        delay(3000);
#else
        flights_found = flightradar_client.get_flights(flights, FLIGHTS_SIZE);
#endif

        if (flights_found > 0) {
            state = State::displaying_flights;
        } else {
            state = State::idle;
        }

        break;
    }
    case State::displaying_flights: {
        neopixel_show_ok();

        matrix.fillScreen(0x0000);
        multi_flight_view.update(matrix, FM4_DISPLAY_UPDATE_PERIOD_MS);
        matrix.show();

        if (displaying_flights_timer.update(FM4_DISPLAY_UPDATE_PERIOD_MS)) {
            state = State::fetching_flights;
        }

        delay(FM4_DISPLAY_UPDATE_PERIOD_MS);
        break;
    }
    }

    if (state != old_state) {
        enter_state(state);
    }
}
