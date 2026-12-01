#include "radio.h"

#include <Arduino.h>
#include <RadioLib.h>

#include <vector>

namespace radio {
namespace {

constexpr int kChipSelect = 5;
constexpr int kTransmitPin = 27;  // CC1101 GDO0, driven by the ESP32 RMT peripheral
constexpr uint32_t kFrequencyHz = 434150000;
constexpr uint32_t kReceiveBitRate = 4800;
constexpr uint32_t kTransmitBitRate = 38400;
constexpr uint32_t kReceiveBandwidthHz = 406000;  // wide: DUO remotes sit slightly off 434.15 MHz
constexpr int8_t kTransmitPowerDbm = 10;  // CC1101 maximum, and the EU limit for this band (10 mW)
constexpr uint32_t kRmtClockHz = 1000000;  // 1 tick = 1 us, the unit of the waveforms
constexpr uint32_t kTransmitTimeoutMs = 2000;

Module module(kChipSelect, kTransmitPin, RADIOLIB_NC, kReceivePin);
CC1101 cc1101(&module);
bool isReady = false;

// Prints "ERROR <step>: <code>", which the USB tool reports as a failure.
bool succeeded(const char *step, int16_t state) {
  if (state == RADIOLIB_ERR_NONE) {
    return true;
  }
  Serial.printf("ERROR %s: %d\n", step, state);
  return false;
}

bool listen() {
  return succeeded("RX bit rate", cc1101.setBitRate(kReceiveBitRate)) &&
         succeeded("receiveDirectAsync", cc1101.receiveDirectAsync()) &&
         succeeded("GDO2 receive mapping", cc1101.setDIOMapping(2, RADIOLIB_CC1101_GDOX_SERIAL_DATA_ASYNC)) &&
         // Leave GDO0 to the ESP32, which drives it when transmitting.
         succeeded("release GDO0", cc1101.setDIOMapping(0, RADIOLIB_CC1101_GDOX_HIGH_Z));
}

bool play(const rmt_data_t *symbols, size_t count) {
  if (!succeeded("standby", cc1101.standby()) ||
      !succeeded("TX bit rate", cc1101.setBitRate(kTransmitBitRate)) ||
      !rmtInit(kTransmitPin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_4, kRmtClockHz)) {
    return false;
  }
  bool sent = false;
  if (succeeded("transmitDirectAsync", cc1101.transmitDirectAsync())) {
    // rmtWrite() needs a writable copy in RAM; the waveforms stay in flash.
    std::vector<rmt_data_t> copy(symbols, symbols + count);
    sent = rmtWrite(kTransmitPin, copy.data(), copy.size(), kTransmitTimeoutMs);
  }
  succeeded("standby after TX", cc1101.standby());
  rmtDeinit(kTransmitPin);
  pinMode(kTransmitPin, INPUT);
  return sent;
}

}  // namespace

bool begin() {
  pinMode(kReceivePin, INPUT);
  ConfigFSK_t config;
  config.frequency = kFrequencyHz;
  config.bitRate = kReceiveBitRate;
  config.receiverBandwidth = kReceiveBandwidthHz;
  config.power = kTransmitPowerDbm;
  isReady = succeeded("RadioLib begin", cc1101.begin(config)) &&
            succeeded("enable OOK", cc1101.setOOK(true)) && listen();
  return isReady;
}

bool ready() {
  return isReady;
}

bool transmit(const rmt_data_t *symbols, size_t count) {
  const bool sent = play(symbols, count);
  isReady = listen();
  return sent && isReady;
}

}  // namespace radio
