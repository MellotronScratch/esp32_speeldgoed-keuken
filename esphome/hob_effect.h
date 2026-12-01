#pragma once
// Het kookplaat-effect: de draaiknop bepaalt hoeveel ringen er branden, en de
// ringen lichten één voor één langzaam op, van binnen naar buiten. Staan alle
// vier de platen op vol, dan loopt er een lichtgolf van de binnenste naar de
// buitenste ring. De getallen hieronder kun je gerust aanpassen.
#include <cmath>
#include "esphome.h"

// De ringen van één kookplaat, van binnen naar buiten. Het totaal moet gelijk
// zijn aan leds_per_hob in kookplaten.yaml.
static const int RING_SIZES[] = {1, 8, 12, 16, 24, 32};
static const int RING_COUNT = sizeof(RING_SIZES) / sizeof(RING_SIZES[0]);
static const int HOB_COUNT = 4;

// Begint de plaat aan de buitenkant als je de knop één klik draait?
// Dan komt de data binnen aan de andere kant: zet dit op true.
static const bool DATA_ENTERS_AT_CENTER = false;

static const float RING_FADE_IN_SEC = 0.8f;   // zo lang doet één ring over aangaan
static const float RING_FADE_OUT_SEC = 0.5f;  // zo lang doet één ring over uitgaan
static const uint32_t AUTO_OFF_MS = 30UL * 60UL * 1000UL;  // 30 minuten

// Stroom voor alle LEDs samen, op 5 V. 1700 mA is zuinig voor de accu en past ruim
// binnen een omvormer van 3 A. Met een omvormer van 5 A mag dit tot ongeveer 3300.
static const float LED_BUDGET_MA = 1700.0f;
// Bovengrens voor de helderheid (0.0 - 1.0), om warmte in de epoxy te beperken.
static const float MAX_LEVEL = 0.30f;
// Hoe fel de platen zijn, als deel van wat de voeding toelaat (1.0 = zo fel als mag).
static const float BRIGHTNESS = 0.6f;

static const float LED_IDLE_MA = 1.0f;   // een LED verbruikt dit ook als hij uit is
static const float RED_MA = 20.0f;       // rood op volle sterkte
static const float GREEN_RATIO = 0.28f;  // meer groen is meer oranje

static const float CHASE_RING_SEC = 0.25f;   // zo snel gaat de golf per ring
static const float CHASE_TAIL_RINGS = 1.5f;  // lengte van de staart, in ringen

// Spiraal: staan precies twee platen op vol, dan draait op die twee een lichtpuntje
// rond, ring voor ring van buiten naar binnen, en loopt de plaat daarna vol.
static const float SPIRAL_SPIN_SEC = 0.8f;   // één rondje over één ring
static const float SPIRAL_TAIL_LEDS = 4.0f;  // lengte van de staart, in LEDs
static const float SPIRAL_FILL_SEC = 3.0f;   // zo lang duurt het vollopen
static const float SPIRAL_HOLD_SEC = 1.0f;   // zo lang blijft hij vol voor hij opnieuw begint

// Golf: staan precies drie platen op vol, dan gaat er op die drie één ring tegelijk
// van binnen naar buiten. De vorige ring gaat uit als de volgende aangaat.
static const float WAVE_RING_SEC = 0.35f;   // zo snel gaat de golf per ring
static const float WAVE_TAIL_RINGS = 0.6f;  // hoe snel de vorige ring uitgaat (kleiner is strakker)

struct Hob {
  float rings_lit = 0.0f;  // bijvoorbeeld 2.5: twee ringen aan, de derde half
  float position = 0.0f;   // stand van de knop: 0.0 is uit, 1.0 is vol
  float last_clicks = 0.0f;
  uint32_t last_touch_ms = 0;
  uint32_t last_draw_ms = 0;
};

static Hob hobs[HOB_COUNT];

// De helderheid waarbij alle platen samen, volledig aan, binnen het budget blijven.
inline float allowed_level() {
  int leds = 0;
  for (int size : RING_SIZES) leds += size;
  leds *= HOB_COUNT;
  const float level = (LED_BUDGET_MA - leds * LED_IDLE_MA) / (leds * RED_MA * (1.0f + GREEN_RATIO));
  return std::fmax(0.0f, std::fmin(MAX_LEVEL, level));
}

inline uint8_t to_channel(float value) { return static_cast<uint8_t>(value + 0.5f); }

inline int hobs_full() {
  int full = 0;
  for (const Hob &hob : hobs) {
    if (hob.position >= 1.0f) full++;
  }
  return full;
}

// Onthoudt wanneer een animatie begon, zodat hij altijd bij het begin start en
// alle platen gelijk lopen.
struct AnimationTimer {
  bool was_running = false;
  uint32_t start = 0;
};
static AnimationTimer spiral_timer, wave_timer;

inline float seconds_running(AnimationTimer &timer, bool running, uint32_t now) {
  if (running && !timer.was_running) timer.start = now;
  timer.was_running = running;
  return (now - timer.start) / 1000.0f;
}

// Hoe fel een ring is in de golf (0.0 - 1.0): één ring tegelijk, van binnen naar buiten.
inline float wave_shape(float distance) {
  if (distance < -1.0f) return 0.0f;
  if (distance < 0.0f) return 1.0f + distance;                      // ring gaat aan
  return std::fmax(0.0f, 1.0f - distance / WAVE_TAIL_RINGS);       // ring gaat uit
}

// Zodra een golf de buitenste ring bereikt, start in het midden alweer de volgende.
inline float wave_amount(int ring, float t) {
  const float cycle = RING_COUNT - 1;  // in ringen: van het midden tot de buitenste ring
  const float position = t / WAVE_RING_SEC;
  const float head = std::fmod(position, cycle);
  float amount = wave_shape(head - ring);
  if (position >= cycle) amount = std::fmax(amount, wave_shape(head + cycle - ring));  // vorige golf
  return amount;
}

// Hoe fel LED nummer index van een ring is in de spiraal (0.0 - 1.0).
inline float spiral_amount(int ring, int index, float t) {
  const float spin_total = RING_COUNT * SPIRAL_SPIN_SEC;
  t = std::fmod(t, spin_total + SPIRAL_FILL_SEC + SPIRAL_HOLD_SEC);
  const int size = RING_SIZES[ring];
  const int rank = RING_COUNT - 1 - ring;  // 0 is de buitenste ring

  // Deel 1: een lichtpuntje draait rond, eerst op de buitenste ring, dan steeds verder naar binnen.
  if (t < spin_total) {
    if (rank != static_cast<int>(t / SPIRAL_SPIN_SEC)) return 0.0f;
    const float head = std::fmod(t, SPIRAL_SPIN_SEC) / SPIRAL_SPIN_SEC * size;
    float distance = head - index;
    if (distance < 0.0f) distance += size;
    return std::fmax(0.0f, 1.0f - distance / std::fmin(SPIRAL_TAIL_LEDS, static_cast<float>(size)));
  }

  // Deel 2: de plaat loopt LED voor LED vol, in dezelfde volgorde.
  t -= spin_total;
  if (t < SPIRAL_FILL_SEC) {
    int total = 0, before = 0;
    for (int r = 0; r < RING_COUNT; r++) {
      total += RING_SIZES[r];
      if (r > ring) before += RING_SIZES[r];  // ringen buiten deze ring
    }
    const float filled = t / SPIRAL_FILL_SEC * total;
    return std::fmax(0.0f, std::fmin(1.0f, filled - (before + index)));
  }

  // Deel 3: even vol, daarna begint hij opnieuw.
  return 1.0f;
}

inline bool all_knobs_open() {
  for (const Hob &hob : hobs) {
    if (hob.position < 1.0f) return false;
  }
  return true;
}

// Hoe fel een ring is in het looplicht (0.0 - 1.0). Alle platen lopen gelijk,
// omdat de golf alleen van de klok afhangt.
inline float chase_amount(int ring, uint32_t now) {
  const uint32_t ring_ms = static_cast<uint32_t>(CHASE_RING_SEC * 1000.0f);
  const uint32_t period_ms = static_cast<uint32_t>((RING_COUNT + CHASE_TAIL_RINGS + 1.0f) * ring_ms);
  const float head = static_cast<float>(now % period_ms) / ring_ms;
  const float distance = head - ring;
  if (distance < 0.0f) return std::fmax(0.0f, 1.0f + distance);  // de golf komt eraan
  return std::fmax(0.0f, 1.0f - distance / CHASE_TAIL_RINGS);    // de staart dooft uit
}

// Tekent één kookplaat. Geeft true terug als de knop op nul gezet moet worden,
// omdat de plaat te lang niet is aangeraakt.
inline bool draw_hob(esphome::light::AddressableLight &it, Hob &hob, float clicks, int clicks_full) {
  if (std::isnan(clicks)) clicks = 0.0f;
  const uint32_t now = esphome::millis();

  float dt = (now - hob.last_draw_ms) / 1000.0f;
  hob.last_draw_ms = now;
  if (dt > 0.2f) dt = 0.2f;

  // Knop gedraaid of ingedrukt? Dan begint de timer voor automatisch uit opnieuw.
  bool auto_off = false;
  if (clicks != hob.last_clicks) {
    hob.last_clicks = clicks;
    hob.last_touch_ms = now;
  } else if (clicks > 0.0f && now - hob.last_touch_ms > AUTO_OFF_MS) {
    hob.last_touch_ms = now;
    auto_off = true;
  }

  hob.position = std::fmax(0.0f, std::fmin(1.0f, clicks / clicks_full));
  const float target = hob.position * RING_COUNT;
  if (hob.rings_lit < target) {
    hob.rings_lit = std::fmin(target, hob.rings_lit + dt / RING_FADE_IN_SEC);
  } else {
    hob.rings_lit = std::fmax(target, hob.rings_lit - dt / RING_FADE_OUT_SEC);
  }

  const float red = 255.0f * allowed_level() * std::fmax(0.0f, std::fmin(1.0f, BRIGHTNESS));
  const float green = red * GREEN_RATIO;
  const bool chase = all_knobs_open();
  const int full = hobs_full();
  const bool is_full = hob.position >= 1.0f;
  const float spiral_t = seconds_running(spiral_timer, full == 2, now);
  const float wave_t = seconds_running(wave_timer, full == 3, now);
  const bool spiral = full == 2 && is_full;
  const bool wave = full == 3 && is_full;

  // Loop langs de LEDs in de volgorde waarin de data ze bereikt.
  int led = 0;
  for (int step = 0; step < RING_COUNT; step++) {
    const int ring = DATA_ENTERS_AT_CENTER ? step : RING_COUNT - 1 - step;
    float ring_amount = std::fmax(0.0f, std::fmin(1.0f, hob.rings_lit - ring));
    if (chase) ring_amount = chase_amount(ring, now);
    if (wave) ring_amount = wave_amount(ring, wave_t);
    for (int i = 0; i < RING_SIZES[ring] && led < it.size(); i++) {
      const float amount = spiral ? spiral_amount(ring, i, spiral_t) : ring_amount;
      it[led++] = esphome::Color(to_channel(red * amount), to_channel(green * amount), 0);
    }
  }
  while (led < it.size()) it[led++] = esphome::Color(0, 0, 0);
  return auto_off;
}
