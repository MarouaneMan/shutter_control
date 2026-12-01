#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <esp_timer.h>
#include <soc/gpio_struct.h>

namespace shutter {

constexpr uint32_t kEndMarker = 0xffffffff;

// Single producer (GPIO interrupt), single consumer (main loop).
// This is a queue for in-flight samples, not a limit on capture length.
class EdgeStream {
 public:
  void reset() {
    written_.store(0, std::memory_order_relaxed);
    read_.store(0, std::memory_order_relaxed);
    dropped_.store(0, std::memory_order_relaxed);
    start_ = esp_timer_get_time();
  }

  __attribute__((always_inline)) void record(int pin) {
    const uint32_t write = written_.load(std::memory_order_relaxed);
    if (write - read_.load(std::memory_order_acquire) == kSlots) {
      dropped_.store(dropped_.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
      return;
    }

    // Two-bit word type: 0/1 are edge levels, 3 is reserved for the end marker.
    const uint32_t elapsed = static_cast<uint32_t>(esp_timer_get_time() - start_);
    samples_[write % kSlots] = (elapsed << 2) | ((GPIO.in >> pin) & 1);
    written_.store(write + 1, std::memory_order_release);
  }

  template<typename Write>
  void drain(Write write) {
    const uint32_t read = read_.load(std::memory_order_relaxed);
    const uint32_t available = written_.load(std::memory_order_acquire) - read;
    const uint32_t position = read % kSlots;
    const uint32_t contiguous = kSlots - position;
    const uint32_t count = available < contiguous ? available : contiguous;
    if (count != 0) {
      write(reinterpret_cast<const uint8_t*>(samples_ + position), count * sizeof(uint32_t));
      read_.store(read + count, std::memory_order_release);
    }
  }

  template<typename Write>
  void finish(Write write) {
    while (read_.load(std::memory_order_relaxed) != written_.load(std::memory_order_acquire)) {
      drain(write);
    }
    const uint32_t end[] = {kEndMarker, dropped_.load(std::memory_order_relaxed)};
    write(reinterpret_cast<const uint8_t*>(end), sizeof(end));
  }

 private:
  static constexpr uint32_t kSlots = 8192;
  uint32_t samples_[kSlots];
  int64_t start_ = 0;
  std::atomic<uint32_t> written_{0};
  std::atomic<uint32_t> read_{0};
  std::atomic<uint32_t> dropped_{0};
};

}  // namespace shutter
