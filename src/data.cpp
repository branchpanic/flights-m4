#include "data.h"
#include "airlines_data.h"
#include "airports_data.h"
#include "config.h"

#include <Arduino.h>

namespace {
const int IATA_CODE_LENGTH = 3;

template <typename T>
const T* find_by_iata_code(const T* list, int count, const char* iata_code)
{
    for (int i = 0; i < count; i++) {
        auto& candidate = list[i];
        if (candidate.iata_code == nullptr) {
            continue;
        }

        if (strncmp(candidate.iata_code, iata_code, 3) == 0) {
            return &candidate;
        }
    }

    return nullptr;
}
}

const Airport* get_airport(const char* iata_code)
{
    return find_by_iata_code(airports, airport_count, iata_code);
}

const Airline* get_airline(const char* iata_code)
{
    return find_by_iata_code(airlines, airline_count, iata_code);
}
