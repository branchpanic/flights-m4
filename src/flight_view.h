#ifndef FM4_FLIGHT_VIEW_H_
#define FM4_FLIGHT_VIEW_H_

#include <Adafruit_Protomatter.h>
#include <Arduino.h>

#include "flightradar_client.h"
#include "scrolling_label.h"

using Time = unsigned long;

class Timer {
private:
    Time m_time;
    Time m_timeout;

public:
    Timer(Time timeout);

    // Advance the timer dt units.
    // Returns true if the timer has timed out.
    bool update(Time dt);

    void reset();
    void set_timeout(Time timeout);
};

// Page indicator view (blinking dots).
// One dot per page, the active page blinks.
class PageView {
private:
    int m_x, m_y;
    int m_pages;
    int m_current_page;
    bool m_blinking;

    Timer m_blink_timer;

public:
    // Period in which the active page blinks.
    // TODO: Move constants to config.h
    static constexpr Time k_page_blink_period = 500;

    PageView(int x, int y, int pages);

    void update(Adafruit_Protomatter& dst, Time dt);
    void set_current_page(int current_page);
    void set_pages(int pages, int current_page = 0);
};

// The view for a flight.
// Has a non-owning pointer to a flight (m_flight).
class FlightView {
private:
    const Flight* m_flight; // The flight we are displaying. May be nullptr.
    ScrollingLabel m_row_1;
    ScrollingLabel m_row_2;
    bool m_extended_display; // If true, row 1 displays city names instead of IATA codes.

    // If set, an "arriving" icon will be displayed next to the flight identifier
    // when the destination airport IATA code matches this value.
    const char* m_home_airport_iata;

    Timer m_extended_display_timer;

    bool is_flight_arriving() const;
    void set_row_1_text();

public:
    // Period in which row 1 switches between the regular and extended display.
    static constexpr Time k_extended_display_period = 4000;

    FlightView(const char* home_airport = nullptr, const Flight* flight = nullptr);

    void set_flight(const Flight* flight);
    void update(Adafruit_Protomatter& dst, Time dt);
};

class MultiFlightView {
private:
    FlightView m_flight_view;

    const Flight* m_flights;
    int m_flight_count;
    int m_current_flight;

    Timer m_flight_display_timer;
    PageView m_page_view;

public:
    // How long each individual flight is displayed.
    static constexpr Time k_flight_display_period = FlightView::k_extended_display_period * 4;

    MultiFlightView(const char* home_airport = nullptr, const Flight* flights = nullptr, int flight_count = 0);

    void set_flights(const Flight* flights, int flight_count);
    void update(Adafruit_Protomatter& dst, Time dt);

    // The time it will take to cycle through all flights once.
    Time full_display_time() const;
};

#endif