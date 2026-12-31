#pragma once
#include <stdint.h>

// Logica pura automazioni: regole giorni+fascia, festivi italiani, batteria.
// Giorni: bit0=lunedi ... bit6=domenica. Minuti: 0..1439, fine esclusa.
// Fascia oltre mezzanotte (inizio>fine): i giorni selezionati sono quelli
// di INIZIO; la parte dopo mezzanotte appartiene all'occorrenza del giorno prima.

// Filtro festivi per regola: tutte le combinazioni feriali/festivi.
// Feriali = Lun-Ven + HOLIDAY_EXCLUDE. Solo festivi = giorni scelti + HOLIDAY_ONLY.
static const uint8_t HOLIDAY_ALWAYS = 0;   // inclusi sempre
static const uint8_t HOLIDAY_EXCLUDE = 1;  // escludi festivi italiani
static const uint8_t HOLIDAY_ONLY = 2;     // solo festivi italiani

struct ScheduleRule {
  bool enabled = false;
  uint8_t daysMask = 0;
  uint16_t startMin = 0;
  uint16_t endMin = 0;
  uint8_t holidayMode = HOLIDAY_ALWAYS;
};

// Interruttori schermate rotazione (persistenti). Batteria non e' un
// interruttore: compare solo <=10%, sempre.
struct ScreenToggles {
  bool dateTime = true;
  bool weather = true;
  bool homeTemp = true;
  bool homeHumidity = true;
  bool trains = true;
};
static inline bool anyScreenEnabled(const ScreenToggles &t) {
  return t.dateTime || t.weather || t.homeTemp || t.homeHumidity || t.trains;
}
static inline uint8_t packScreenToggles(const ScreenToggles &t) {
  return (t.dateTime?1:0) | (t.weather?2:0) | (t.homeTemp?4:0) |
         (t.homeHumidity?8:0) | (t.trains?16:0);
}
static inline ScreenToggles unpackScreenToggles(int v) {
  ScreenToggles t;
  if (v < 0) return t;  // default tutti attivi
  t.dateTime = v & 1; t.weather = v & 2; t.homeTemp = v & 4;
  t.homeHumidity = v & 8; t.trains = v & 16;
  return t;
}

static inline bool batteryScreenVisible(int battery) {
  return battery >= 0 && battery <= 10;
}

static inline bool isLeapYear(int y) {
  return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}
static inline int daysInMonth(int y, int m) {
  static const int dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (m < 1 || m > 12) return 30;
  return dm[m-1] + (m == 2 && isLeapYear(y) ? 1 : 0);
}
struct CivilDate { int year; int month; int day; };
static inline CivilDate addDays(CivilDate d, int n) {
  while (n > 0) {
    int dim = daysInMonth(d.year, d.month);
    if (d.day + n <= dim) { d.day += n; n = 0; }
    else {
      n -= (dim - d.day + 1);
      d.day = 1;
      if (++d.month > 12) { d.month = 1; d.year++; }
    }
  }
  while (n < 0) {
    if (d.day + n >= 1) { d.day += n; n = 0; }
    else {
      n += d.day;
      if (--d.month < 1) { d.month = 12; d.year--; }
      d.day = daysInMonth(d.year, d.month);
    }
  }
  return d;
}
// Giorni dal 1970-01-01 (algoritmo days_from_civil di Hinnant).
static inline long daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153u * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + (long)doe - 719468L;
}
// 0=lunedi ... 6=domenica. 1970-01-01 era giovedi (=3).
static inline int weekdayMon0(CivilDate d) {
  long z = daysFromCivil(d.year, d.month, d.day) + 3;
  int w = (int)(z % 7);
  return w < 0 ? w + 7 : w;
}
// Pasqua gregoriana (computus anonimo/Meeus).
static inline CivilDate easterSunday(int y) {
  int a = y % 19, b = y / 100, c = y % 100;
  int d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
  int h = (19 * a + b - d - g + 15) % 30;
  int i = c / 4, k = c % 4;
  int l = (32 + 2 * e + 2 * i - h - k) % 7;
  int m = (a + 11 * h + 22 * l) / 451;
  int month = (h + l - 7 * m + 114) / 31;
  int day = ((h + l - 7 * m + 114) % 31) + 1;
  return CivilDate{y, month, day};
}
// Festivita nazionali italiane. Ritorna nome o nullptr.
static inline const char *italianHolidayName(CivilDate d) {
  struct Fixed { int month; int day; const char *name; };
  static const Fixed fixed[] = {
    {1,1,"Capodanno"}, {1,6,"Epifania"}, {4,25,"Liberazione"},
    {5,1,"Festa del Lavoro"}, {6,2,"Festa della Repubblica"},
    {8,15,"Ferragosto"}, {11,1,"Ognissanti"}, {12,8,"Immacolata"},
    {12,25,"Natale"}, {12,26,"Santo Stefano"},
  };
  for (auto &f : fixed)
    if (d.month == f.month && d.day == f.day) return f.name;
  CivilDate pasquetta = addDays(easterSunday(d.year), 1);
  if (d.month == pasquetta.month && d.day == pasquetta.day)
    return "Lunedi dell'Angelo (Pasquetta)";
  return nullptr;
}
static inline bool isItalianHoliday(CivilDate d) {
  return italianHolidayName(d) != nullptr;
}
static inline bool holidayModeOk(uint8_t mode, CivilDate d) {
  if (mode == HOLIDAY_EXCLUDE) return !isItalianHoliday(d);
  if (mode == HOLIDAY_ONLY) return isItalianHoliday(d);
  return true;
}

// La regola e attiva alla data/ora date? (ora locale, minuto del giorno)
static inline bool ruleActiveAt(const ScheduleRule &r, CivilDate date, int minute) {
  if (!r.enabled || r.daysMask == 0) return false;
  if (r.startMin == r.endMin) return false;  // fascia vuota non valida
  if (r.startMin < r.endMin) {
    if (minute < r.startMin || minute >= r.endMin) return false;
    if (!(r.daysMask & (1u << weekdayMon0(date)))) return false;
    if (!holidayModeOk(r.holidayMode, date)) return false;
    return true;
  }
  // Oltre mezzanotte.
  if (minute >= r.startMin) {
    if (!(r.daysMask & (1u << weekdayMon0(date)))) return false;
    if (!holidayModeOk(r.holidayMode, date)) return false;
    return true;
  }
  if (minute < r.endMin) {
    CivilDate startDate = addDays(date, -1);
    if (!(r.daysMask & (1u << weekdayMon0(startDate)))) return false;
    if (!holidayModeOk(r.holidayMode, startDate)) return false;
    return true;
  }
  return false;
}
static inline bool anyRuleActiveAt(const ScheduleRule *rules, int count,
                                   CivilDate date, int minute) {
  for (int i = 0; i < count; i++)
    if (ruleActiveAt(rules[i], date, minute)) return true;
  return false;
}
// Minuti alla prossima variazione di stato (1..8 giorni), -1 se nessuna
// regola abilitata o stato costante per 8 giorni. targetState = stato dopo.
static inline int minutesToNextTransition(const ScheduleRule *rules, int count,
                                          CivilDate date, int minute,
                                          bool &targetState) {
  bool anyEnabled = false;
  for (int i = 0; i < count; i++) if (rules[i].enabled) anyEnabled = true;
  if (!anyEnabled) return -1;
  bool now = anyRuleActiveAt(rules, count, date, minute);
  CivilDate d = date;
  int m = minute;
  for (int step = 1; step <= 8 * 1440; step++) {
    if (++m >= 1440) { m = 0; d = addDays(d, 1); }
    bool s = anyRuleActiveAt(rules, count, d, m);
    if (s != now) { targetState = s; return step; }
  }
  return -1;
}

// Monitoraggio treni: secondi tra refresh RFI, 0 = pausa.
// Tutto il giorno, ma 00:00-05:00 niente controlli inutili salvo fascia
// display attiva in quell'orario o in partenza entro 10 minuti.
// Dentro fascia / 10 min prima: 90 s. Fuori fascia: 15 min.
static inline int trainRefreshSeconds(const ScheduleRule *rules, int count,
                                      CivilDate date, int minute) {
  bool active = anyRuleActiveAt(rules, count, date, minute);
  bool startsSoon = false;
  if (!active) {
    bool target = false;
    int mins = minutesToNextTransition(rules, count, date, minute, target);
    startsSoon = mins >= 0 && mins <= 10 && target;
  }
  if (minute < 5 * 60 && !active && !startsSoon) return 0;
  return (active || startsSoon) ? 90 : 15 * 60;
}
