#pragma once

#define kFirmwareVersion "0.1.0"

// Donnée de l'anneau : D5, GPIO14. Sur le NodeMCU, VU et GND sont de l'autre côté,
// sur les broches de la flash (CLK, SD0–SD3, CMD). Elles ne peuvent pas piloter l'anneau.
#ifndef LED_PIN
#define LED_PIN 14
#endif

#ifndef LED_COUNT
#define LED_COUNT 24
#endif

// Bouton FLASH, GPIO0. Maintien pendant que le programme tourne.
// Ne pas le garder enfoncé au branchement : GPIO0 bas = mode téléchargement.
#ifndef BUTTON_PIN
#define BUTTON_PIN 0
#endif

#ifndef BUTTON_HOLD_MS
#define BUTTON_HOLD_MS 5000
#endif

// Plafond de courant des LEDs. 600 mA tient en général sur le port USB d'un PC.
// Avec une alim 5V dédiée (2A), passer à 1500.
#ifndef MAX_MILLIAMPS
#define MAX_MILLIAMPS 600
#endif

#ifndef OTA_PASSWORD
#define OTA_PASSWORD "caniwakeup"
#endif

// Mode sans réseau : le hotspot de réglage reste ouvert ce temps après le démarrage.
// S'il y a encore un téléphone connecté, il reste ouvert jusqu'à son départ.
#ifndef AP_WINDOW_MS
#define AP_WINDOW_MS 60000
#endif

constexpr int kMaxPeriods = 12;
constexpr int kMaxNameBytes = 49;
constexpr int kMaxTzBytes = 40;
