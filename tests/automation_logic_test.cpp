#include <cassert>
#include <cstdio>
#include <cstring>
#include "../include/automation_logic.h"

static ScheduleRule rule(uint8_t days, int sh, int sm, int eh, int em,
                         uint8_t hol = HOLIDAY_ALWAYS) {
  ScheduleRule r; r.enabled = true; r.daysMask = days;
  r.startMin = sh * 60 + sm; r.endMin = eh * 60 + em; r.holidayMode = hol;
  return r;
}
int main() {
  // Batteria: soglia 10 inclusa.
  assert(batteryScreenVisible(10));
  assert(batteryScreenVisible(0));
  assert(!batteryScreenVisible(11));
  assert(!batteryScreenVisible(95));
  assert(!batteryScreenVisible(-1));

  // Weekday: 2026-12-30 mercoledi (=2), 2027-01-01 venerdi (=4).
  assert(weekdayMon0({2026,12,30}) == 2);
  assert(weekdayMon0({2027,1,1}) == 4);
  assert(weekdayMon0({2027,1,3}) == 6);  // domenica

  // Festivi fissi e Pasquetta: Pasqua 2026-04-05, 2027-03-28.
  assert(isItalianHoliday({2026,1,1}));
  assert(isItalianHoliday({2026,12,25}));
  assert(isItalianHoliday({2026,12,26}));
  assert(isItalianHoliday({2026,4,6}));   // Pasquetta 2026
  assert(isItalianHoliday({2027,3,29}));  // Pasquetta 2027
  assert(!isItalianHoliday({2026,4,7}));
  assert(!isItalianHoliday({2026,12,30}));
  assert(strcmp(italianHolidayName({2027,3,29}),
                "Lunedi dell'Angelo (Pasquetta)") == 0);
  // addDays attraverso mese/anno/bisestile.
  CivilDate d = addDays({2026,12,31}, 1);
  assert(d.year == 2027 && d.month == 1 && d.day == 1);
  d = addDays({2028,2,28}, 1);
  assert(d.month == 2 && d.day == 29);
  d = addDays({2027,3,1}, -1);
  assert(d.month == 2 && d.day == 28);

  const uint8_t MON_FRI = 0x1F, SAT = 0x20, SUN = 0x40, ALL = 0x7F;
  // Treni default lun-ven 05:45-08:45 escludi festivi.
  ScheduleRule treni = rule(MON_FRI, 5,45, 8,45, HOLIDAY_EXCLUDE);
  assert(ruleActiveAt(treni, {2026,12,30}, 6*60));        // mercoledi
  assert(!ruleActiveAt(treni, {2026,12,30}, 5*60+44));
  assert(!ruleActiveAt(treni, {2026,12,30}, 8*60+45));    // fine esclusa
  assert(!ruleActiveAt(treni, {2027,1,2}, 6*60));         // sabato
  assert(!ruleActiveAt(treni, {2027,1,3}, 6*60));         // domenica
  assert(!ruleActiveAt(treni, {2027,1,1}, 6*60));         // venerdi ma Capodanno
  ScheduleRule treniNoExcl = rule(MON_FRI, 5,45, 8,45, HOLIDAY_ALWAYS);
  assert(ruleActiveAt(treniNoExcl, {2027,1,1}, 6*60));
  // Combinazioni libere: solo sabato, solo domenica.
  assert(ruleActiveAt(rule(SAT, 9,0, 12,0), {2027,1,2}, 10*60));
  assert(!ruleActiveAt(rule(SAT, 9,0, 12,0), {2027,1,3}, 10*60));
  assert(ruleActiveAt(rule(SUN, 9,0, 12,0), {2027,1,3}, 10*60));

  // Oltre mezzanotte: ven 22:00 -> sab 02:00. Giorno = inizio (venerdi).
  ScheduleRule night = rule(0x10, 22,0, 2,0);  // solo venerdi
  assert(ruleActiveAt(night, {2027,1,1}, 23*60));   // ven sera
  assert(ruleActiveAt(night, {2027,1,2}, 1*60));    // sab notte, da venerdi
  assert(!ruleActiveAt(night, {2027,1,2}, 2*60));   // fine esclusa
  assert(!ruleActiveAt(night, {2027,1,2}, 23*60));  // sab sera no
  assert(!ruleActiveAt(night, {2027,1,3}, 1*60));   // dom notte no
  // Oltre mezzanotte con esclusione festivi: inizio festivo escluso anche
  // nella parte dopo mezzanotte.
  ScheduleRule nightExcl = rule(ALL, 22,0, 2,0, HOLIDAY_EXCLUDE);
  assert(!ruleActiveAt(nightExcl, {2026,12,25}, 23*60));
  assert(!ruleActiveAt(nightExcl, {2026,12,26}, 1*60));
  // 27/12 01:00 appartiene a occorrenza iniziata 26/12 (Santo Stefano).
  assert(!ruleActiveAt(nightExcl, {2026,12,27}, 1*60));
  assert(ruleActiveAt(nightExcl, {2026,12,28}, 1*60));  // iniziato 27, non festivo

  // Fascia vuota / disabilitata / nessun giorno.
  ScheduleRule empty = rule(ALL, 8,0, 8,0);
  assert(!ruleActiveAt(empty, {2026,12,30}, 8*60));
  ScheduleRule off = rule(ALL, 0,0, 23,59); off.enabled = false;
  assert(!ruleActiveAt(off, {2026,12,30}, 12*60));

  // Piu regole: OR.
  ScheduleRule two[2] = {rule(MON_FRI, 7,0, 9,0), rule(SAT|SUN, 10,0, 12,0)};
  assert(anyRuleActiveAt(two, 2, {2026,12,30}, 8*60));
  assert(anyRuleActiveAt(two, 2, {2027,1,3}, 11*60));
  assert(!anyRuleActiveAt(two, 2, {2027,1,3}, 8*60));

  // Prossima transizione.
  bool target = false;
  ScheduleRule one[1] = {treni};
  int mins = minutesToNextTransition(one, 1, {2026,12,30}, 5*60, target);
  assert(mins == 45 && target);
  mins = minutesToNextTransition(one, 1, {2026,12,30}, 6*60, target);
  assert(mins == 165 && !target);
  // Da giovedi 31/12 09:00: venerdi festivo escluso, sabato/domenica fuori,
  // prossima accensione lunedi 04/01 05:45.
  mins = minutesToNextTransition(one, 1, {2026,12,31}, 9*60, target);
  assert(target && mins == 5565);  // 31/12 09:00 -> 04/01 05:45
  ScheduleRule none[1] = {off};
  assert(minutesToNextTransition(none, 1, {2026,12,30}, 0, target) == -1);


  // Temporizzatore pannello: feriali / solo festivi / inclusi sempre.
  // 2027-01-01 venerdi Capodanno; 2026-12-30 mercoledi feriale.
  ScheduleRule feriali = rule(MON_FRI, 7,0, 23,0, HOLIDAY_EXCLUDE);
  assert(ruleActiveAt(feriali, {2026,12,30}, 12*60));
  assert(!ruleActiveAt(feriali, {2027,1,1}, 12*60));       // festivo escluso
  assert(!ruleActiveAt(feriali, {2027,1,2}, 12*60));       // sabato fuori
  ScheduleRule soloFestivi = rule(ALL, 9,0, 22,0, HOLIDAY_ONLY);
  assert(ruleActiveAt(soloFestivi, {2027,1,1}, 12*60));    // Capodanno
  assert(ruleActiveAt(soloFestivi, {2026,4,6}, 12*60));    // Pasquetta lunedi
  assert(!ruleActiveAt(soloFestivi, {2026,12,30}, 12*60)); // feriale no
  ScheduleRule weekendFestivo = rule(SAT|SUN, 9,0, 22,0, HOLIDAY_ONLY);
  assert(ruleActiveAt(weekendFestivo, {2026,12,26}, 12*60));  // sabato Santo Stefano
  assert(!ruleActiveAt(weekendFestivo, {2027,1,1}, 12*60));   // festivo ma venerdi
  ScheduleRule sempre = rule(ALL, 7,0, 23,0, HOLIDAY_ALWAYS);
  assert(ruleActiveAt(sempre, {2027,1,1}, 12*60));
  // Solo festivi oltre mezzanotte: parte dopo mezzanotte dal giorno festivo.
  ScheduleRule notteFestiva = rule(ALL, 22,0, 2,0, HOLIDAY_ONLY);
  assert(ruleActiveAt(notteFestiva, {2026,12,25}, 23*60));
  assert(ruleActiveAt(notteFestiva, {2026,12,26}, 1*60));   // iniziato Natale
  assert(!ruleActiveAt(notteFestiva, {2026,12,28}, 1*60));  // iniziato 27 feriale
  // Transizione con solo festivi: da 30/12 12:00 prossima accensione
  // Capodanno 01/01 09:00 (31/12 feriale saltato).
  ScheduleRule sf[1] = {soloFestivi};
  mins = minutesToNextTransition(sf, 1, {2026,12,30}, 12*60, target);
  assert(target && mins == 2700);  // 30/12 12:00 -> 01/01 09:00

  // Treni mattina+sera, pomeriggio escluso (esempio).
  ScheduleRule treniMS[2] = {rule(MON_FRI, 5,45, 8,45, HOLIDAY_EXCLUDE),
                             rule(MON_FRI, 17,0, 20,0, HOLIDAY_EXCLUDE)};
  assert(anyRuleActiveAt(treniMS, 2, {2026,12,30}, 7*60));    // mattina
  assert(!anyRuleActiveAt(treniMS, 2, {2026,12,30}, 15*60));  // pomeriggio no
  assert(anyRuleActiveAt(treniMS, 2, {2026,12,30}, 18*60));   // sera
  assert(!anyRuleActiveAt(treniMS, 2, {2027,1,1}, 7*60));     // festivo
  // Pausa monitoraggio 00:00-05:00.
  assert(trainRefreshSeconds(treniMS, 2, {2026,12,30}, 2*60) == 0);
  assert(trainRefreshSeconds(treniMS, 2, {2026,12,30}, 4*60+59) == 0);
  assert(trainRefreshSeconds(treniMS, 2, {2026,12,30}, 5*60) == 900);   // fuori, rado
  assert(trainRefreshSeconds(treniMS, 2, {2026,12,30}, 5*60+36) == 90); // 9 min prima
  assert(trainRefreshSeconds(treniMS, 2, {2026,12,30}, 7*60) == 90);    // in fascia
  assert(trainRefreshSeconds(treniMS, 2, {2026,12,30}, 15*60) == 900);  // pomeriggio rado
  assert(trainRefreshSeconds(treniMS, 2, {2026,12,30}, 16*60+55) == 90);// pre-sera
  assert(trainRefreshSeconds(treniMS, 2, {2026,12,30}, 23*60) == 900);  // sera tardi rado
  // Fascia programmata di notte: niente pausa.
  ScheduleRule notte[1] = {rule(ALL, 3,0, 5,0)};
  assert(trainRefreshSeconds(notte, 1, {2026,12,30}, 2*60+55) == 90);  // 5 min prima
  assert(trainRefreshSeconds(notte, 1, {2026,12,30}, 4*60) == 90);     // in fascia notte
  assert(trainRefreshSeconds(notte, 1, {2026,12,30}, 2*60) == 0);      // prima: pausa
  assert(trainRefreshSeconds(notte, 1, {2026,12,30}, 5*60+30) == 900); // dopo: rado

  // Interruttori schermate: default tutti attivi, pack/unpack, fallback.
  ScreenToggles def;
  assert(anyScreenEnabled(def) && packScreenToggles(def) == 31);
  assert(anyScreenEnabled(unpackScreenToggles(-1)));
  ScreenToggles noneScr = unpackScreenToggles(0);
  assert(!anyScreenEnabled(noneScr));  // fallback ora in buildPhases
  ScreenToggles some; some.weather = false; some.trains = false;
  ScreenToggles back = unpackScreenToggles(packScreenToggles(some));
  assert(back.dateTime && !back.weather && back.homeTemp &&
         back.homeHumidity && !back.trains);

  printf("automation_logic_test OK\n");
  return 0;
}
