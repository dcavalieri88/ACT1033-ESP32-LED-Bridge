#include "../include/ble_logic.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <cmath>

int main() {
  BleDeviceInfo devices[BLE_DEVICE_CAP] = {};
  bleUpsertDevice(devices, BLE_DEVICE_CAP, 1, "Telefono", "A1B2", -40, 1000,
                  BLE_TYPE_OTHER, 0x004C, false);
  bleUpsertDevice(devices, BLE_DEVICE_CAP, 2, "GVH5075_XXXX", "XXXX", -70, 1100,
                  BLE_TYPE_GOVEE, 0xEC88, false);
  bleUpsertDevice(devices, BLE_DEVICE_CAP, 3, "LED_BLE_1234", "1234", -80, 1200,
                  BLE_TYPE_PANEL, -1, true);
  // Deduplica per indirizzo e conserva nome/tipo se il nuovo adv e' anonimo.
  bleUpsertDevice(devices, BLE_DEVICE_CAP, 3, "", "1234", -60, 1300,
                  BLE_TYPE_OTHER, -1, false);
  assert(bleCountDevices(devices, BLE_DEVICE_CAP) == 3);

  BleDeviceInfo out[BLE_DEVICE_CAP];
  int n = bleSnapshotDevices(devices, BLE_DEVICE_CAP, out, BLE_DEVICE_CAP, 1400);
  assert(n == 3);
  assert(out[0].type == BLE_TYPE_PANEL && out[0].rssi == -60);
  assert(std::strcmp(out[0].name, "LED_BLE_1234") == 0 && out[0].serviceFa01);
  assert(out[1].type == BLE_TYPE_GOVEE && out[1].companyId == 0xEC88);
  assert(out[2].type == BLE_TYPE_OTHER);

  // Cap 30: il pannello e il Govee non vengono espulsi da altri dispositivi.
  for (int i = 0; i < 40; i++) {
    bleUpsertDevice(devices, BLE_DEVICE_CAP, 100 + i, "", "FFFF", -90,
                    2000 + i, BLE_TYPE_OTHER, -1, false);
  }
  assert(bleCountDevices(devices, BLE_DEVICE_CAP) == BLE_DEVICE_CAP);
  n = bleSnapshotDevices(devices, BLE_DEVICE_CAP, out, BLE_DEVICE_CAP, 3000);
  assert(n == BLE_DEVICE_CAP);
  assert(out[0].type == BLE_TYPE_PANEL);
  assert(out[1].type == BLE_TYPE_GOVEE);

  // Scarto oltre 2 minuti.
  assert(blePruneDevices(devices, BLE_DEVICE_CAP, 2100 + 120001) == 0);
  // Govee: vettori noti Android.
  auto checkGovee = [](const uint8_t *payload, size_t len, float temp, float hum, int batt) {
    GoveeReading r = decodeGoveeH5075(payload, len);
    assert(r.valid);
    assert(std::fabs(r.temp - temp) < 0.001f);
    assert(std::fabs(r.humidity - hum) < 0.001f);
    assert(r.battery == batt);
  };
  const uint8_t g1[] = {0, 0x03, 0x21, 0x5D, 88, 0};
  checkGovee(g1, sizeof(g1), 20.5f, 14.9f, 88);
  const uint8_t g2[] = {0, 0x03, 0xBA, 0xA0, 75, 0};
  checkGovee(g2, sizeof(g2), 24.4f, 38.4f, 75);
  const uint8_t gNeg[] = {0, 0x80, 0xCC, 0xB0, 50, 0};
  checkGovee(gNeg, sizeof(gNeg), -5.2f, 40.0f, 50);
  // Bug reale 2026-12-26: company + padding. Il vecchio decoder accettava
  // offset 2 e produceva circa 0C/batteria falsa; deve vincere offset 3.
  const uint8_t gBug[] = {0x88, 0xEC, 0, 0x03, 0x21, 0x5D, 88, 0};
  checkGovee(gBug, sizeof(gBug), 20.5f, 14.9f, 88);
  const uint8_t gBugBe[] = {0xEC, 0x88, 0, 0x03, 0xBA, 0xA0, 75, 0};
  checkGovee(gBugBe, sizeof(gBugBe), 24.4f, 38.4f, 75);
  const uint8_t gNoPad[] = {0x03, 0x21, 0x5D, 88};
  checkGovee(gNoPad, sizeof(gNoPad), 20.5f, 14.9f, 88);
  const uint8_t gCompanyNoPad[] = {0x88, 0xEC, 0x03, 0x21, 0x5D, 88, 0};
  checkGovee(gCompanyNoPad, sizeof(gCompanyNoPad), 20.5f, 14.9f, 88);
  const uint8_t gRaw[] = {2,1,6, 9,0xFF,0x88,0xEC,0,0x03,0x21,0x5D,88,0,
                          13,9,'G','V','H','5','0','7','5','_','A','B','C','D'};
  GoveeReading rawReading = decodeGoveeRawAdvertisement(gRaw, sizeof(gRaw));
  assert(rawReading.valid && std::fabs(rawReading.temp - 20.5f) < 0.001f &&
         rawReading.battery == 88);
  const uint8_t gBadBatt[] = {0, 0x03, 0x21, 0x5D, 200, 0};
  assert(!decodeGoveeH5075(gBadBatt, sizeof(gBadBatt)).valid);

  // Backoff: cresce, ha jitter deterministico limitato e tetto.
  assert(panelRetryDelayMs(1, 1234) >= 5000 && panelRetryDelayMs(1, 1234) < 7000);
  assert(panelRetryDelayMs(2, 1234) >= 10000 && panelRetryDelayMs(2, 1234) < 12000);
  assert(panelRetryDelayMs(3, 1234) >= 20000 && panelRetryDelayMs(3, 1234) < 22000);
  assert(panelRetryDelayMs(99, 1234) >= 120000 && panelRetryDelayMs(99, 1234) < 122000);
  assert(panelRetryDelayMs(4, 1234) == panelRetryDelayMs(4, 1234));
  assert(std::strstr(panelDisconnectReasonText(534), "chiesta dal modulo") != nullptr);


  // Discovery iPixel: UUID breve e completo Bluetooth base equivalgono.
  assert(bleUuidShortCode("0xfa01") == 0xFA01);
  assert(bleUuidShortCode("FA02") == 0xFA02);
  assert(bleUuidShortCode("0000fa03-0000-1000-8000-00805f9b34fb") == 0xFA03);
  assert(bleUuidShortCode("{0000FA01-0000-1000-8000-00805F9B34FB}") == 0xFA01);
  assert(bleUuidShortCode("12345678-0000-1000-8000-00805f9b34fb") == -1);
  assert(bleUuidShortCode("not-a-uuid") == -1);
  const PanelServiceCandidate split[] = {
      {"0000fa01-0000-1000-8000-00805f9b34fb", "0xfa02", nullptr},
      {"0x1800", nullptr, "0000fa03-0000-1000-8000-00805f9b34fb"},
  };
  assert(!selectPanelService(split, 2).valid);
  const PanelServiceCandidate coherentOther[] = {
      {"0x1800", "0x2a00", "0x2a01"},
      {"0xfff0", "0000fa02-0000-1000-8000-00805f9b34fb", "0xfa03"},
  };
  PanelServiceSelection sel = selectPanelService(coherentOther, 2);
  assert(sel.valid && sel.serviceIndex == 1 && !sel.serviceIsFa01);
  const PanelServiceCandidate coherentFa01[] = {
      {"0xfff0", "0xfa02", "0xfa03"},
      {"0000fa01-0000-1000-8000-00805f9b34fb", "0xfa02",
       "0000fa03-0000-1000-8000-00805f9b34fb"},
  };
  sel = selectPanelService(coherentFa01, 2);
  assert(sel.valid && sel.serviceIndex == 1 && sel.serviceIsFa01);

  std::cout << "ALL BLE LOGIC TESTS PASSED\n";
}
