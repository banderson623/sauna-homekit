#pragma once
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/spi_slave.h>
#include "PanelDecoder.h"

// Listens to the panel's bus (docs/protocol.md) with the SPI slave hardware: STB is chip select,
// data is LSB first and read on CLK's rising edge (mode 3). Listen only (docs/safety.md #4): there
// is no output pin, and all four bus pins stay inputs with no pull-ups or pull-downs.
#ifndef BUS_STB_B
#define BUS_STB_A 4  // the empty panel slot, not used yet
#define BUS_STB_B 5  // the real panel
#define BUS_CLK 6
#define BUS_DIO 7
#endif

const uint32_t BUS_TIMEOUT_MS = 2000;  // the display is resent every ~103 ms

PanelDecoder busPanel;
SemaphoreHandle_t busLock = xSemaphoreCreateMutex();

// Its own task, so HomeSpan being busy doesn't make us miss button presses
void busTask(void *) {
  spi_slave_transaction_t *t;
  while (true) {
    spi_slave_get_trans_result(SPI2_HOST, &t, portMAX_DELAY);
    xSemaphoreTake(busLock, portMAX_DELAY);
    busPanel.frame((uint8_t *)t->rx_buffer, t->trans_len, millis());
    xSemaphoreGive(busLock);
    memset(t->rx_buffer, 0, 16);
    spi_slave_queue_trans(SPI2_HOST, t, portMAX_DELAY);
  }
}

void setupBus() {
  pinMode(BUS_STB_A, INPUT);
  spi_bus_config_t bus = {};
  bus.mosi_io_num = BUS_DIO;
  bus.miso_io_num = -1;  // never drive DIO
  bus.sclk_io_num = BUS_CLK;
  bus.quadwp_io_num = bus.quadhd_io_num = -1;
  bus.data4_io_num = bus.data5_io_num = bus.data6_io_num = bus.data7_io_num = -1;
  spi_slave_interface_config_t slave = {};
  slave.spics_io_num = BUS_STB_B;
  slave.mode = 3;
  slave.flags = SPI_SLAVE_BIT_LSBFIRST;
  slave.queue_size = 8;
  esp_err_t err = spi_slave_initialize(SPI2_HOST, &bus, &slave, SPI_DMA_DISABLED);
  if (err != ESP_OK) {
    Serial.printf("Panel: can't listen, %s\n", esp_err_to_name(err));
    return;
  }
  // The driver leaves the output side of STB and DIO connected to the SPI hardware. Cut it, so
  // nothing in the chip can drive the bus.
  for (int pin : {BUS_STB_A, BUS_STB_B, BUS_CLK, BUS_DIO}) {
    gpio_set_direction((gpio_num_t)pin, GPIO_MODE_INPUT);
    gpio_set_pull_mode((gpio_num_t)pin, GPIO_FLOATING);
  }

  static spi_slave_transaction_t transactions[8];
  static uint32_t buffers[8][4];  // the longest frame is 15 bytes
  for (int i = 0; i < 8; i++) {
    transactions[i].length = 128;
    transactions[i].rx_buffer = buffers[i];
    spi_slave_queue_trans(SPI2_HOST, &transactions[i], portMAX_DELAY);
  }
  xTaskCreatePinnedToCore(busTask, "bus", 4096, NULL, 5, NULL, 0);
}

// A copy of the panel as last heard. `seen` is false when there's no signal.
PanelDecoder readBus() {
  xSemaphoreTake(busLock, portMAX_DELAY);
  if (busPanel.seen && millis() - busPanel.lastMs > BUS_TIMEOUT_MS) {
    busPanel.lost();
  }
  PanelDecoder p = busPanel;
  xSemaphoreGive(busLock);
  return p;
}
