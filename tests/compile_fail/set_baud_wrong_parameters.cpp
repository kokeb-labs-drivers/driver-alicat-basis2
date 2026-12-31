// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file set_baud_wrong_parameters.cpp
 * @brief Must NOT compile: a `SetBaud` hook with the wrong parameters is a mistake, not "no hook"
 * (handbook KB-CPP20-007).
 *
 * EXPECT: SetBaud hook must be
 */
#include <cstddef>
#include <cstdint>

#include "alicat_basis2.hpp"

class WrongHookPort : public alicat_basis2::UartInterface<WrongHookPort> {
public:
  bool EnsureInitialized() noexcept {
    return true;
  }
  bool Write(const uint8_t*, std::size_t) noexcept {
    return true;
  }
  std::size_t Read(uint8_t*, std::size_t, uint32_t) noexcept {
    return 0U;
  }
  bool FlushInput() noexcept {
    return true;
  }
  uint32_t NowMs() noexcept {
    return 0U;
  }
  bool SetBaud() noexcept {
    return true;
  }
};

int main() {
  WrongHookPort port;
  alicat_basis2::Bus<WrongHookPort> bus(port);
  return static_cast<int>(bus.State());
}
