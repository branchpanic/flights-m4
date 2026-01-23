#include "flight_view.h"
#include "icons.h"

#define UNKNOWN "Unknown"
#define FORMAT_BUF_SIZE 128

namespace {

String format_identifier(const Flight* flight)
{
    if (!flight) {
        return UNKNOWN;
    }

    if (flight->flight_number) {
        return flight->flight_number;
    }

    if (flight->callsign) {
        return flight->callsign;
    }

    return UNKNOWN;
}

String format_extended_route(const Flight* flight)
{
    if (!flight) {
        return UNKNOWN;
    }

    if (flight->origin_city && !flight->destination_city) {
        return flight->origin_city;
    }

    if (!flight->origin_city && flight->destination_city) {
        return flight->destination_city;
    }

    if (!flight->origin_city && !flight->destination_city) {
        return UNKNOWN;
    }

    char buf[FORMAT_BUF_SIZE] = { 0 };
    snprintf(buf, FORMAT_BUF_SIZE, "%s - %s", flight->origin_city.c_str(), flight->destination_city.c_str());

    return String { buf };
}

String format_short_route(const Flight* flight)
{
    if (!flight) {
        return "???-???";
    }

    if (!flight->origin_iata && !flight->destination_iata) {
        return "???-???";
    }

    const char* unspecified = "???";
    const char* origin_str = unspecified;
    const char* destination_str = unspecified;

    if (flight->origin_iata) {
        origin_str = flight->origin_iata.c_str();
    }

    if (flight->destination_iata) {
        destination_str = flight->destination_iata.c_str();
    }

    char buf[FORMAT_BUF_SIZE] = { 0 };
    snprintf(buf, FORMAT_BUF_SIZE, "%s-%s", origin_str, destination_str);

    return String { buf };
}

String format_airline(const Flight* flight)
{
    if (!flight) {
        return UNKNOWN;
    }

    if (!flight->airline_name) {
        return UNKNOWN;
    }

    return flight->airline_name;
}
}

Timer::Timer(Time timeout)
    : m_time { 0 }
    , m_timeout { timeout }
{
}

bool Timer::update(Time dt)
{
    m_time += dt;

    if (m_time < m_timeout) {
        return false;
    }

    m_time = 0;
    return true;
}

void Timer::reset()
{
    m_time = 0;
}

void Timer::set_timeout(Time timeout)
{
    m_timeout = timeout;
}

PageView::PageView(int x, int y, int pages)
    : m_x { x }
    , m_y { y }
    , m_pages { pages }
    , m_current_page { 0 }
    , m_blinking { false }
    , m_blink_timer { k_page_blink_period }
{
}

void PageView::update(Adafruit_Protomatter& dst, Time dt)
{
    for (int i = 0; i < m_pages; i++) {
        if (i == m_current_page && !m_blinking) {
            continue;
        }

        dst.drawPixel(m_x + 2 * i, m_y, 0xFFFF);
    }

    if (m_blink_timer.update(dt)) {
        m_blinking = !m_blinking;
    }
}

void PageView::set_current_page(int current_page)
{
    if (current_page < 0 || current_page >= m_pages) {
        return;
    }

    m_current_page = current_page;
    m_blinking = false;
    m_blink_timer.reset();
}

void PageView::set_pages(int pages, int current_page)
{
    if (pages < 0) {
        pages = 0;
    }

    m_pages = pages;
    set_current_page(current_page);
}

FlightView::FlightView(const char* home_airport, const Flight* flight)
    : m_row_1 { "", 12, 0xFA20 }
    , m_row_2 { "", 21, 0xFA20 }
    , m_extended_display { false }
    , m_home_airport_iata { home_airport }
    , m_extended_display_timer { k_extended_display_period }
{
    set_flight(flight);
}

bool FlightView::is_flight_arriving() const
{
    if (!m_flight || !m_home_airport_iata || !m_flight->destination_iata) {
        return false;
    }

    return strncmp(m_home_airport_iata, m_flight->destination_iata.c_str(), 3) == 0;
}

void FlightView::update(Adafruit_Protomatter& dst, Time dt)
{
    auto* icon = is_flight_arriving() ? icon_arriving : icon_departing;
    dst.drawBitmap(0, 0, icon, 10, 10, 0xFFFF);

    dst.setCursor(13, 2);
    dst.setTextColor(0xFFFF);
    dst.print(format_identifier(m_flight));

    m_row_1.update(dst);
    m_row_2.update(dst);

    if (!m_extended_display_timer.update(dt)) {
        return;
    }

    m_extended_display = !m_extended_display;
    set_row_1_text();
}

void FlightView::set_row_1_text()
{
    m_row_1.m_text = m_extended_display ? format_extended_route(m_flight) : format_short_route(m_flight);
    m_row_1.reset();
}

void FlightView::set_flight(const Flight* flight)
{
    m_flight = flight;
    m_extended_display = false;
    m_extended_display_timer.reset();

    set_row_1_text();

    m_row_2.m_text = format_airline(m_flight);
    m_row_2.reset();
}

MultiFlightView::MultiFlightView(const char* home_airport, const Flight* flights, int flight_count)
    : m_flight_view { home_airport }
    , m_flight_display_timer { k_flight_display_period }
    , m_page_view { 0, 31, 0 }
{
    set_flights(flights, flight_count);
}

void MultiFlightView::set_flights(const Flight* flights, int flight_count)
{
    m_flights = flights;
    m_flight_count = flight_count;
    m_current_flight = 0;
    m_page_view.set_pages(m_flight_count);

    if (!m_flights || m_flight_count <= 0) {
        return;
    }

    m_flight_view.set_flight(&m_flights[m_current_flight]);
}

void MultiFlightView::update(Adafruit_Protomatter& dst, Time dt)
{
    if (!m_flights || m_flight_count <= 0) {
        return;
    }

    m_flight_view.update(dst, dt);
    m_page_view.update(dst, dt);

    if (m_flight_count == 1) {
        return;
    }

    if (!m_flight_display_timer.update(dt)) {
        return;
    }

    m_current_flight += 1;
    m_current_flight %= m_flight_count;
    m_page_view.set_current_page(m_current_flight);
    m_flight_view.set_flight(&m_flights[m_current_flight]);
}

Time MultiFlightView::full_display_time() const
{
    return k_flight_display_period * m_flight_count;
}
