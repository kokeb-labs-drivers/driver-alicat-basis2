// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The driver-alicat-basis2 authors
/**
 * @file test_version.cpp
 * @brief The version getters follow the generated alicat_basis2_version.h, so they cannot drift
 * from CMake.
 *
 * Built twice by tests/CMakeLists.txt: against the real generated header (the getters must equal
 * the CMake project version, passed as EXPECTED_*), and against a probe header generated from the
 * same template with version 9.8.7 (a getter that returns a literal instead of reading the header
 * fails there).
 */
#include <cstdio>
#include <cstring>

#include "alicat_basis2_types.hpp"

static_assert(alicat_basis2::GetDriverVersionMajor() == static_cast<uint32_t>(EXPECTED_MAJOR),
              "major version differs from CMake");
static_assert(alicat_basis2::GetDriverVersionMinor() == static_cast<uint32_t>(EXPECTED_MINOR),
              "minor version differs from CMake");
static_assert(alicat_basis2::GetDriverVersionPatch() == static_cast<uint32_t>(EXPECTED_PATCH),
              "patch version differs from CMake");

int main() {
  if (std::strcmp(alicat_basis2::GetDriverVersion(), EXPECTED_STRING) != 0) {
    std::printf("version string %s, expected %s\n", alicat_basis2::GetDriverVersion(),
                EXPECTED_STRING);
    return 1;
  }
  std::printf("version %s: PASS\n", alicat_basis2::GetDriverVersion());
  return 0;
}
