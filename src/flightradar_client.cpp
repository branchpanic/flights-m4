#include "flightradar_client.h"

#include <Arduino.h>
#include <WiFiNINA.h>

#include "data.h"

#define PATH_BUFFER_SIZE 512

namespace {

constexpr float EARTH_RADIUS_KM = 6371.0f;
constexpr float LAT_MIN = -90.0f;
constexpr float LAT_MAX = 90.0f;
constexpr float LON_MIN = -180.0f;
constexpr float LON_MAX = 180.0f;

constexpr int INDEX_ORIGN_IATA = 11;
constexpr int INDEX_DESTINATION_IATA = 12;
constexpr int INDEX_CALLSIGN = 16;
constexpr int INDEX_FLIGHT_NUMBER = 13;
// constexpr int INDEX_AIRLINE_ICAO = 18;

constexpr int HTTP_OK = 200;

void send_common_headers(HttpClient& client)
{
    client.sendHeader("Accept", "application/json");
    client.sendHeader("Accept-Encoding", "identity");
    client.sendHeader("Cache-Control", "max-age=0");
    client.sendHeader("Connection", "close");
    client.sendHeader("Origin", "https://www.flightradar24.com");
    client.sendHeader("Referrer", "https://www.flightradar24.com/");
    client.sendHeader("Sec-Fetch-Dest", "empty");
    client.sendHeader("Sec-Fetch-Mode", "cors");
    client.sendHeader("Sec-Fetch-Site", "same-site");
}

bool request_succeeded(HttpClient& client)
{
    return client.responseStatusCode() == HTTP_OK;
}

// Originally factored out when we were also trying to get flight data via the API (too slow)
// Not strictly necessary but it works fine
bool do_get_request(HttpClient& client, const char* path, JsonDocument& out)
{
    client.beginRequest();
    client.get(path);
    send_common_headers(client);
    client.endRequest();

    if (!request_succeeded(client)) {
        return false;
    }

    client.skipResponseHeaders();
    auto err = deserializeJson(out, client);
    if (err) {
        Serial.print("JSON deserialize error: ");
        Serial.println(err.c_str());
        return false;
    }

    return true;
}

size_t print_maybe_invalid(Print& p, const String& s)
{
    if (s) {
        return p.print(s);
    } else {
        return p.print("<null>");
    }
}

} // namespace

Flight Flight::from_minimal(
    const char* origin_iata,
    const char* destination_iata,
    const char* callsign,
    const char* flight_number)
{
    Flight f;

    f.origin_iata = origin_iata;
    f.destination_iata = destination_iata;
    f.callsign = callsign;
    f.flight_number = flight_number;

    const Airport* airport;

    if (f.origin_iata && (airport = get_airport(f.origin_iata.c_str()))) {
        f.origin_city = airport->city;
    } else {
        f.origin_city = static_cast<const char*>(nullptr);
    }

    if (f.destination_iata && (airport = get_airport(f.destination_iata.c_str()))) {
        f.destination_city = airport->city;
    } else {
        f.destination_city = static_cast<const char*>(nullptr);
    }

    if (f.flight_number && f.flight_number.length() >= 2) {
        char airline_iata[3] = { f.flight_number[0], f.flight_number[1], 0 };
        auto* airline = get_airline(airline_iata);
        if (airline) {
            f.airline_name = airline->name;
        } else {
            f.airline_name = static_cast<const char*>(nullptr);
        }
    } else {
        f.airline_name = static_cast<const char*>(nullptr);
    }

    return f;
}

size_t Flight::printTo(Print& p) const
{
    auto result = 0;

    result += print_maybe_invalid(p, flight_number);
    result += p.print(": ");

    result += print_maybe_invalid(p, origin_iata);
    result += p.print(" (");
    result += print_maybe_invalid(p, origin_city);
    result += p.print(") -> ");

    result += print_maybe_invalid(p, destination_iata);
    result += p.print(" (");
    result += print_maybe_invalid(p, destination_city);
    result += p.print(") on ");

    result += print_maybe_invalid(p, callsign);
    result += p.print(" (");
    result += print_maybe_invalid(p, airline_name);
    result += p.print(")");

    return result;
}

// Rough port of http://janmatuschek.de/LatitudeLongitudeBoundingCoordinates
Bounds Bounds::around_point(float lat, float lon, float radius_km)
{
    float distance_rad = radius_km / EARTH_RADIUS_KM;
    float distance_deg = degrees(distance_rad);

    float lat_min = lat - distance_deg;
    float lat_max = lat + distance_deg;

    float lon_min, lon_max;
    if (lat_min > LAT_MIN && lat_max < LAT_MAX) {
        float d_lon = degrees(asin(sin(distance_rad) / cos(radians(lat))));
        lon_min = lon - d_lon;
        if (lon_min < LON_MIN) {
            lon_min += 360.0f;
        }
        lon_max = lon + d_lon;
        if (lon_max > LON_MAX) {
            lon_max -= 360.0f;
        }
    } else {
        lat_min = max(lat_min, LAT_MIN);
        lat_max = min(lat_max, LAT_MAX);
        lon_min = LON_MIN;
        lon_max = LON_MAX;
    }

    return Bounds { lat_min, lon_min, lat_max, lon_max };
}

size_t Bounds::printTo(Print& p) const
{
    auto result = 0;

    result += p.print("Lat min: ");
    result += p.print(m_lat_min, 8);
    result += p.print("  Lon min: ");
    result += p.print(m_lon_min, 8);
    result += p.print("  Lat max: ");
    result += p.print(m_lat_max, 8);
    result += p.print("  Lon max: ");
    result += p.print(m_lon_max, 8);

    return result;
}

bool FlightRadarClient::get_flights_json(JsonDocument& out, int max_flights)
{
    Serial.println("get_flights_json");

    char path[PATH_BUFFER_SIZE] = { 0 };
    snprintf(path, sizeof(path),
        "/zones/fcgi/feed.js"
        "?limit=%d"
        "&faa=1"
        "&satellite=1"
        "&mlat=1"
        "&flarm=1"
        "&adsb=1"
        "&gnd=1"
        "&air=1"
        "&vehicles=0"
        "&estimated=1"
        "&maxage=14400"
        "&gliders=0"
        "&states=0"
        "&bounds=%3.8f%%2C%3.8f%%2C%3.8f%%2C%3.8f",
        max_flights, m_bounds.m_lat_max, m_bounds.m_lat_min,
        m_bounds.m_lon_min, m_bounds.m_lon_max);

    Serial.print("Request path: ");
    Serial.println(path);

    Serial.print("Bounds: ");
    Serial.println(m_bounds);

    return do_get_request(m_data_cloud_client, path, out);
}

int FlightRadarClient::get_flights(Flight* dst, int count)
{
    JsonDocument result;

    JsonDocument details_filter;
    details_filter["airline"]["short"] = true;
    details_filter["airport"]["origin"]["position"]["region"]["city"] = true;
    details_filter["airport"]["destination"]["position"]["region"]["city"] = true;

    if (!get_flights_json(result, count)) {
        return -1;
    }

    int i = 0;
    for (JsonPair kv : result.as<JsonObject>()) {
        const char* key_name = kv.key().c_str();

        if (strcmp(key_name, "full_count") == 0 || strcmp(key_name, "version") == 0) {
            continue;
        }

        auto value = kv.value();

        // Annoying thing: assigning NULL to a String frees its buffer immediately
        const char* origin_iata = value[INDEX_ORIGN_IATA];
        const char* destination_iata = value[INDEX_DESTINATION_IATA];
        const char* callsign = value[INDEX_CALLSIGN];
        const char* flight_number = value[INDEX_FLIGHT_NUMBER];

        dst[i] = Flight::from_minimal(
            origin_iata,
            destination_iata,
            callsign,
            flight_number);

        i += 1;

        if (i >= count) {
            break;
        }
    }

    return i;
}

#undef PATH_BUFFER_SIZE
