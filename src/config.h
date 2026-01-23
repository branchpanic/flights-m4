//
// Scan behavior
//

#define FM4_SCAN_RADIUS_KM (6.0f)

//
// Display behavior
//

// TODO: Align in terms of the rotating flight display screen, like the old version
// How often to fetch new flights.
// If a lot of flights are being displayed, we might go longer than this between updates.
#define FM4_REFRESH_PERIOD_SEC 60

// How often to update the display when displaying flights.
#define FM4_DISPLAY_UPDATE_PERIOD_MS 20

//
// API configuration
//

#define FM4_USE_SSL 1
#define FM4_FR24_DATA_CLOUD_HOST "data-cloud.flightradar24.com"
#define FM4_FR24_DATA_LIVE_HOST "data-live.flightradar24.com"
#define FM4_FR24_PORT 443

//
// Debugging
//

// If defined, use test data instead of making API requests.
// #define FM4_OFFLINE_TEST

//
// Secrets
//

// Define sensitive data in config_secret.h (i.e. WiFi SSID/password, lat/lon to scan).
// See config_secret.h.example for an example.
#include "config_secret.h"
