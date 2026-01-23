#ifndef FM4_FLIGHTRADAR_CLIENT_H_
#define FM4_FLIGHTRADAR_CLIENT_H_

#include <Arduino.h>
#include <ArduinoJson.h>
#include <HttpClient.h>

class Flight : public Printable {
public:
    String origin_iata;
    String origin_city;
    String destination_iata;
    String destination_city;
    String callsign;
    String airline_name;
    String flight_number;

    static Flight from_minimal(
        const char* origin_iata,
        const char* destination_iata,
        const char* callsign,
        const char* flight_number);

    size_t printTo(Print& p) const override;
};

class Bounds : public Printable {
public:
    float m_lat_min;
    float m_lon_min;
    float m_lat_max;
    float m_lon_max;

    Bounds(float lat_min, float lon_min, float lat_max, float lon_max)
        : m_lat_min { lat_min }
        , m_lon_min { lon_min }
        , m_lat_max { lat_max }
        , m_lon_max { lon_max }
    {
    }

    static Bounds around_point(float latitude, float longitude, float radius_km);

    size_t printTo(Print& p) const override;
};

class FlightRadarClient {
private:
    HttpClient m_data_cloud_client;
    HttpClient m_data_live_client;
    Bounds m_bounds;

    bool get_flight_details_json(const char* id, JsonDocument& out);
    bool get_flights_json(JsonDocument& out, int max_flights);

public:
    FlightRadarClient(HttpClient data_cloud_client,
        HttpClient data_live_client,
        Bounds bounds)
        : m_data_cloud_client { data_cloud_client }
        , m_data_live_client { data_live_client }
        , m_bounds { bounds }
    {
    }

    FlightRadarClient(Client& network_client,
        const char* data_cloud_host,
        const char* data_live_host,
        uint16_t port,
        Bounds bounds)
        : FlightRadarClient(HttpClient { network_client, data_cloud_host, port },
              HttpClient { network_client, data_live_host, port },
              bounds)
    {
    }

    FlightRadarClient(FlightRadarClient& copy) = delete;
    FlightRadarClient& operator=(FlightRadarClient& copy) = delete;

    // Fetches flights from the FlightRadar API and stores up to *count* results
    // in *dst*.
    // Returns the number of flights retrieved, or -1 if an error occurred.
    int get_flights(Flight* dst, int count);
};

#endif
