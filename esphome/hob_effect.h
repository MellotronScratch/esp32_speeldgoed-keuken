#pragma once
// Het kookplaat-effect: de draaiknop (een potmeter met schakelaar) bepaalt hoeveel
// ringen er branden, en de ringen lichten één voor één langzaam op, van binnen naar
// buiten, elk in een eigen warme kleur die zachtjes flakkert. Staan alle
// vier de platen op vol, dan geven ze samen een kleurenshow in alle kleuren van
// de regenboog. De getallen hieronder kun je gerust aanpassen.
#include <algorithm>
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
// Lager zetten dooft de buitenste ringen eerst. Helemaal uitzetten dooft juist van
// binnen naar buiten, ring voor ring, met de snelheid van RING_FADE_OUT_SEC.
// Na zo lang niet aan de knop komen gaat de plaat uit. Hij gaat weer aan zodra
// iemand de knop verdraait, of hem dicht- en weer opendraait.
static const uint32_t AUTO_OFF_MS = 30UL * 60UL * 1000UL;  // 30 minuten

// De potmeter. Net na de klik van de schakelaar staat de plaat op stand 1; bij
// POT_FULL_V staat hij op vol. De ESP32 meet tot ongeveer 3,1 V, dus vol ligt iets
// lager, zodat je vol altijd haalt. Haal je vol niet, verlaag dan POT_FULL_V.
static const float POT_START_V = 0.15f;
static const float POT_FULL_V = 2.9f;
// Zoveel moet je voorbij de grens draaien voor de stand wisselt (deel van één stand).
// Zo flikkert een ring niet als de knop precies op de grens staat.
static const float POT_HYSTERESIS = 0.2f;

// Stroom voor alle LEDs samen, op 5 V. 1700 mA is zuinig voor de accu. De omvormer
// kan 5 A, dus dit mag tot ongeveer 3300 (dan is de accu wel sneller leeg).
static const float LED_BUDGET_MA = 1700.0f;
// Bovengrens voor de helderheid (0.0 - 1.0), om warmte in de epoxy te beperken.
static const float MAX_LEVEL = 0.30f;
// Hoe fel de platen zijn, als deel van wat de voeding toelaat (1.0 = zo fel als mag).
static const float BRIGHTNESS = 0.6f;

static const float LED_IDLE_MA = 1.0f;   // een LED verbruikt dit ook als hij uit is
static const float RED_MA = 20.0f;       // rood op volle sterkte
// De stroomgrens rekent met oranje (rood plus dit deel groen). Elke andere kleur
// kost per LED evenveel stroom, dus dit hoef je niet aan te passen.
static const float GREEN_RATIO = 0.28f;

// De kleur van elke ring bij de start, van binnen naar buiten, als plek op het regenboogwiel:
// 0.0 rood, 0.08 oranje, 0.15 geel, 0.33 groen, 0.67 blauw, 0.80 paars, 0.89 roze.
static const float RING_HUES[] = {0.15f, 0.08f, 0.0f, 0.89f, 0.80f, 0.70f};
// Rimpeling: zolang de plaat aan is, loopt er steeds een zachte golf van kleur en
// licht van het midden naar buiten.
static const float RIPPLE_SEC = 3.0f;          // zo lang doet één rimpeling over van midden naar buiten
static const float RIPPLE_HUE = 0.05f;         // hoe ver de kleur meeschuift (0 = geen kleurverschil)
static const float RIPPLE_BRIGHTNESS = 0.2f;   // hoeveel feller de top van de rimpeling is (0 = niet)
// Alle kleuren draaien samen heel langzaam het regenboogwiel rond: de ringen houden
// hun onderlinge verschil, maar de buitenring gaat bijvoorbeeld van blauw via paars,
// roze, rood, oranje, geel en groen weer naar blauw.
static const uint32_t COLOR_CYCLE_MS = 10UL * 60UL * 1000UL;  // 10 minuten voor een heel rondje
static const float FLICKER = 0.25f;         // hoe sterk de LEDs flakkeren, als een kaarsvlam (0 = rustig)

// Feestshow: staan alle vier de platen op vol, dan spelen ze samen een kleurenshow
// af die steeds van onderdeel wisselt: draaikolk, regenboogringen, discoplaten,
// confetti en vuurwerk. Daarna begint hij weer bij de draaikolk.
static const float SHOW_SCENE_SEC = 8.0f;  // zo lang duurt elk onderdeel
static const float SHOW_BLEND_SEC = 1.0f;  // zo lang loopt het ene onderdeel over in het volgende
static const int SHOW_SCENES = 5;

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
  float rings_out = 0.0f;  // bij uitzetten: zoveel ringen zijn vanaf het midden al uit
  float position = 0.0f;   // hoe hoog de plaat brandt: 0.0 is uit, 1.0 is vol
  int knob_stand = 0;      // de stand van de knop, 0 is uit
  int ha_stand = -1;       // stand uit Home Assistant, of -1 als de knop het voor het zeggen heeft
  int stand = 0;           // de stand waarop de plaat brandt: 0 als hij vanzelf uit ging
  bool asleep = false;     // vanzelf uitgegaan na AUTO_OFF_MS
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
static AnimationTimer spiral_timer, wave_timer, show_timer;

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

// Een kleur als drie getallen van 0.0 tot 1.0.
struct Rgb {
  float r, g, b;
};

inline Rgb scale(Rgb c, float amount) { return {c.r * amount, c.g * amount, c.b * amount}; }
inline Rgb mix(Rgb a, Rgb b, float f) {
  return {a.r + (b.r - a.r) * f, a.g + (b.g - a.g) * f, a.b + (b.b - a.b) * f};
}

// Kleur op het regenboogwiel: 0.0 is rood, 1/3 groen, 2/3 blauw en 1.0 weer rood.
// Rood + groen + blauw is altijd 1, zodat elke kleur evenveel stroom kost.
inline Rgb rainbow(float hue) {
  hue = (hue - std::floor(hue)) * 3.0f;
  const int part = std::min(2, static_cast<int>(hue));
  const float f = hue - part;
  if (part == 0) return {1.0f - f, f, 0.0f};
  if (part == 1) return {0.0f, 1.0f - f, f};
  return {f, 0.0f, 1.0f - f};
}

// Een vast "willekeurig" getal van 0.0 tot 1.0 bij elk getal: zo flonkeren alle
// LEDs anders, zonder dat we per LED iets hoeven te onthouden.
inline float random01(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dUL;
  x ^= x >> 15;
  x *= 0x846ca68bUL;
  x ^= x >> 16;
  return (x & 0xFFFF) / 65535.0f;
}

// De gewone kleur van een plaat: elke ring zijn eigen kleur, met een zachte rimpeling
// van binnen naar buiten, en elke LED flakkert zachtjes, als een kaarsvlam.
static_assert(sizeof(RING_HUES) / sizeof(RING_HUES[0]) == sizeof(RING_SIZES) / sizeof(RING_SIZES[0]),
              "RING_HUES moet voor elke ring een kleur hebben");

inline Rgb hob_color(int hob, int ring, int index, float t, float cycle) {
  const float pi = 3.14159f;
  // De rimpeling: een golf die in RIPPLE_SEC van het midden naar de buitenste ring loopt.
  const float ripple = std::sin(2.0f * pi * (t / RIPPLE_SEC - static_cast<float>(ring) / RING_COUNT) + hob * 1.7f);
  const Rgb color = scale(rainbow(RING_HUES[ring] + cycle + RIPPLE_HUE * ripple),
                          1.0f - RIPPLE_BRIGHTNESS * (0.5f - 0.5f * ripple));

  const uint32_t led_id = hob * 4096u + ring * 256u + index;
  const float slow = std::sin(t * (1.5f + 1.5f * random01(led_id)) + 6.3f * random01(led_id + 1u));
  const float fast = std::sin(t * (4.0f + 4.0f * random01(led_id + 2u)) + 6.3f * random01(led_id + 3u));
  const float flicker = 0.5f + 0.25f * slow + 0.25f * fast;  // 0.0 - 1.0
  return scale(color, 1.0f - FLICKER * flicker);
}

// Eén onderdeel van de show: de kleur van LED nummer index van een ring.
// Platen krijgen elk een kwart regenboog verschil, zodat ze niet gelijk zijn.
inline Rgb show_scene(int scene, int hob, int ring, int index, float t) {
  const float around = static_cast<float>(index) / RING_SIZES[ring];  // 0.0 - 1.0 rond de ring
  switch (scene) {
    case 0:  // Draaikolk: een regenboog draait rond, elke ring een stukje verder
      return rainbow(around + t * 0.5f + ring * 0.08f + hob * 0.25f);

    case 1:  // Regenboogringen: elke ring een kleur, de kleuren stromen naar buiten
      return rainbow(t * 0.6f - static_cast<float>(ring) / RING_COUNT + hob * 0.25f);

    case 2: {  // Discoplaten: hele platen in één kleur die op de maat meepulseert
      const float beat = std::fmod(t, 0.6f) / 0.6f;
      return scale(rainbow(t * 0.15f + hob * 0.25f), 1.0f - 0.7f * beat);
    }

    case 3: {  // Confetti: losse LEDs flonkeren op in willekeurige kleuren
      const uint32_t led_id = hob * 4096u + ring * 256u + index;
      const float period = 1.2f + random01(led_id) * 0.8f;
      const float shifted = t / period + random01(led_id + 77777u);
      const uint32_t flash = static_cast<uint32_t>(shifted);
      const float phase = shifted - flash;
      if (phase > 0.4f) return {0.0f, 0.0f, 0.0f};
      return scale(rainbow(random01(led_id * 31u + flash * 7919u)), std::sin(phase / 0.4f * 3.14159f));
    }

    default: {  // Vuurwerk: knallen van kleur vanuit het midden, elke keer een andere kleur
      const float burst_sec = 1.2f;
      const float shifted = t + hob * 0.3f;
      const int burst = static_cast<int>(shifted / burst_sec);
      const float head = std::fmod(shifted, burst_sec) / burst_sec * (RING_COUNT + 2.0f);
      const float distance = head - ring;
      const float amount = distance < 0.0f ? 0.0f : std::fmax(0.0f, 1.0f - distance / 2.5f);
      return scale(rainbow(burst * 0.37f + hob * 0.25f), amount);
    }
  }
}

// De kleur in de show, met aan het eind van elk onderdeel een zachte overgang naar het volgende.
inline Rgb show_color(int hob, int ring, int index, float t) {
  const int scene = static_cast<int>(t / SHOW_SCENE_SEC) % SHOW_SCENES;
  const float scene_t = std::fmod(t, SHOW_SCENE_SEC);
  const Rgb color = show_scene(scene, hob, ring, index, t);
  const float blend_start = SHOW_SCENE_SEC - SHOW_BLEND_SEC;
  if (scene_t <= blend_start) return color;
  const Rgb next = show_scene((scene + 1) % SHOW_SCENES, hob, ring, index, t);
  return mix(color, next, (scene_t - blend_start) / SHOW_BLEND_SEC);
}

// Rekent de spanning van de potmeter om naar een stand van 1 tot steps_full.
// Is de schakelaar uit, dan is de stand altijd 0.
inline int knob_to_stand(const Hob &hob, float volts, bool switch_on, int steps_full) {
  if (!switch_on) return 0;
  if (std::isnan(volts)) return std::max(1, hob.knob_stand);
  const float raw = 1.0f + (volts - POT_START_V) / (POT_FULL_V - POT_START_V) * (steps_full - 1);
  const int current = std::max(1, hob.knob_stand);
  if (std::fabs(raw - current) < 0.5f + POT_HYSTERESIS) return current;
  return std::max(1, std::min(steps_full, static_cast<int>(std::lround(raw))));
}

// Home Assistant zet een stand. Die geldt tot iemand weer aan de knop draait:
// de laatste verandering wint.
inline void set_stand_from_ha(Hob &hob, float value, int steps_full) {
  if (std::isnan(value)) return;
  hob.ha_stand = std::max(0, std::min(steps_full, static_cast<int>(std::lround(value))));
  hob.last_touch_ms = esphome::millis();
  hob.asleep = false;
}

// Tekent één kookplaat.
inline void draw_hob(esphome::light::AddressableLight &it, Hob &hob, float volts, bool switch_on,
                     int steps_full) {
  const uint32_t now = esphome::millis();

  float dt = (now - hob.last_draw_ms) / 1000.0f;
  hob.last_draw_ms = now;
  if (dt > 0.2f) dt = 0.2f;

  // Knop verdraaid? Dan heeft de knop het weer voor het zeggen (ook als Home Assistant
  // een stand had gezet), begint de timer voor automatisch uit opnieuw, en gaat een
  // plaat die vanzelf uit was gegaan weer aan.
  const int knob_stand = knob_to_stand(hob, volts, switch_on, steps_full);
  if (knob_stand != hob.knob_stand) {
    hob.knob_stand = knob_stand;
    hob.ha_stand = -1;
    hob.last_touch_ms = now;
    hob.asleep = false;
  }
  const int wanted = hob.ha_stand >= 0 ? hob.ha_stand : knob_stand;
  if (wanted > 0 && now - hob.last_touch_ms > AUTO_OFF_MS) hob.asleep = true;
  hob.stand = hob.asleep ? 0 : wanted;

  hob.position = static_cast<float>(hob.stand) / steps_full;
  const float target = hob.position * RING_COUNT;
  if (target <= 0.0f && hob.rings_lit > 0.0f) {
    // Helemaal uit: de ringen doven van binnen naar buiten.
    hob.rings_out += dt / RING_FADE_OUT_SEC;
    if (hob.rings_out >= std::ceil(hob.rings_lit)) hob.rings_lit = hob.rings_out = 0.0f;
  } else {
    // Weer aangezet tijdens het uitgaan? Dan komen de binnenste ringen terug.
    hob.rings_out = std::fmax(0.0f, hob.rings_out - dt / RING_FADE_IN_SEC);
    if (hob.rings_lit < target) {
      hob.rings_lit = std::fmin(target, hob.rings_lit + dt / RING_FADE_IN_SEC);
    } else {
      hob.rings_lit = std::fmax(target, hob.rings_lit - dt / RING_FADE_OUT_SEC);
    }
  }

  const float red = 255.0f * allowed_level() * std::fmax(0.0f, std::fmin(1.0f, BRIGHTNESS));
  const float green = red * GREEN_RATIO;
  const int full = hobs_full();
  const bool show = full == HOB_COUNT;
  const float show_t = seconds_running(show_timer, show, now);
  const int hob_index = &hob - hobs;
  // Elke kleur mag per LED net zoveel stroom gebruiken als oranje (rood + groen),
  // maar geen enkel kanaal feller dan MAX_LEVEL, voor de warmte.
  const float color_total = red + green;
  const float color_max = 255.0f * MAX_LEVEL;
  // De klok voor het flakkeren loopt elk uur rond, zodat hij nauwkeurig blijft.
  const float color_t = (now % 3600000UL) / 1000.0f;
  const float color_cycle = static_cast<float>(now % COLOR_CYCLE_MS) / COLOR_CYCLE_MS;  // 0.0 - 1.0
  const bool is_full = hob.position >= 1.0f;
  const float spiral_t = seconds_running(spiral_timer, full == 2, now);
  const float wave_t = seconds_running(wave_timer, full == 3, now);
  const bool spiral = full == 2 && is_full;
  const bool wave = full == 3 && is_full;

  // Loop langs de LEDs in de volgorde waarin de data ze bereikt.
  int led = 0;
  for (int step = 0; step < RING_COUNT; step++) {
    const int ring = DATA_ENTERS_AT_CENTER ? step : RING_COUNT - 1 - step;
    float ring_amount = std::fmax(0.0f, std::fmin(1.0f, hob.rings_lit - ring)) *
                        std::fmax(0.0f, std::fmin(1.0f, ring + 1.0f - hob.rings_out));
    if (wave) ring_amount = wave_amount(ring, wave_t);
    for (int i = 0; i < RING_SIZES[ring] && led < it.size(); i++) {
      Rgb c;
      if (show) {
        c = show_color(hob_index, ring, i, show_t);
      } else {
        const float amount = spiral ? spiral_amount(ring, i, spiral_t) : ring_amount;
        c = scale(hob_color(hob_index, ring, i, color_t, color_cycle), amount);
      }
      it[led++] = esphome::Color(to_channel(std::fmin(color_max, c.r * color_total)),
                                 to_channel(std::fmin(color_max, c.g * color_total)),
                                 to_channel(std::fmin(color_max, c.b * color_total)));
    }
  }
  while (led < it.size()) it[led++] = esphome::Color(0, 0, 0);
}
