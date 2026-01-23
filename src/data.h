#ifndef FM4_DATA_H_
#define FM4_DATA_H_

struct Airport {
    const char* iata_code;
    const char* city;
};

struct Airline {
    const char* iata_code;
    const char* name;
};

const Airport* get_airport(const char* iata_code);
const Airline* get_airline(const char* iata_code);

#endif