#include "syscfg/syscfg.h"
// ESP
#include "esp_log.h"
#include "os/os_mbuf.h"
#include <stdint.h>
// BLE
#include "host/ble_att.h"
#include "host/ble_gatt.h"
#include "host/ble_hs.h"
#include "host/ble_uuid.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
// GPIO
#include "driver/gpio.h"

static const char *TAG = "GATT_SVR";
static uint8_t led_state = 0;

#define TRAIN_SERVICE_UUID 0x1100
// #define MOTOR_CHAR_UUID 0x1101
#define LED_CHAR_UUID 0x1102

static int led_write(uint16_t conn_handle,
  uint16_t attr_handle,
  struct ble_gatt_access_ctxt *ctxt,
  void *arg) {

  switch (ctxt->op) {

  case BLE_GATT_ACCESS_OP_WRITE_CHR:
    led_state = ctxt->om->om_data[0];
    gpio_set_level(GPIO_NUM_2, led_state ? 1 : 0);
    ESP_LOGI(TAG, "LED set to: %d", led_state);
    return 0;

  case BLE_GATT_ACCESS_OP_READ_CHR:
    os_mbuf_append(ctxt->om, &led_state, sizeof(led_state));
    return 0;
  }

  return BLE_ATT_ERR_UNLIKELY;
}

// static int motor_write(uint16_t conn_handle,
//   uint16_t attr_handle,
//   struct ble_gatt_access_ctxt *ctxt,
//   void *arg) {
//   if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
//     uint8_t value = ctxt->om->om_data[0];
//     ESP_LOGI(TAG, "Motor control write: %d", value);

// TODO: control motor

//     return 0;
//   }
//   return BLE_ATT_ERR_UNLIKELY;
// }

static const struct ble_gatt_chr_def train_characteristics[] = {
  // {
  //   .uuid = BLE_UUID16_DECLARE(MOTOR_CHAR_UUID),
  //   .access_cb = motor_write,
  //   .flags = BLE_GATT_CHR_F_WRITE,
  // },
  {
    .uuid = BLE_UUID16_DECLARE(LED_CHAR_UUID),
    .access_cb = led_write,
    .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_READ,
  },
  {0}};

static const struct ble_gatt_svc_def train_services[] = {
  {
    .type = BLE_GATT_SVC_TYPE_PRIMARY,
    .uuid = BLE_UUID16_DECLARE(TRAIN_SERVICE_UUID),
    .characteristics = train_characteristics,
  },
  {0}};

int gatt_svr_init(void) {
  int nimble_err;

  ble_svc_gap_init();
  ble_svc_gatt_init();

  nimble_err = ble_gatts_count_cfg(train_services);
  if (nimble_err != 0) {
    return nimble_err;
  }

  nimble_err = ble_gatts_add_svcs(train_services);
  if (nimble_err != 0) {
    return nimble_err;
  }

  return 0;
}