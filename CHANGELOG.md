# Changelog

All notable changes to this repository are listed here. Versions follow [Semantic Versioning](https://semver.org/).
Entries under **Breaking** need source changes in code that used the affected API; any of them calls for a major
version bump (a minor bump before 1.0).

## [Unreleased]

### Breaking

- A `DelayMs()`, `SetBaud()` or `Log()` hook with the wrong parameters is a compile error. It was taken for a
  missing hook and never called. A port with such a member under a hook's name must correct its signature or rename
  it.

### Fixed

- A switch-off in doubt sent the same frame up to five times when the other settings differed only in a field the
  protocol does not carry, and then took longer than the ten seconds every call is bounded by. Each setting that
  differs on the wire is now tried once.

### Added

- Tests of the command, register and unit tables and of the wire validators, reply parsers and configuration, limits
  and edges. Mutation testing is now a check of the CI gate at the standard level (80 % kill rate); mutants that
  cannot change behaviour are listed with their reason in `_config/mutation-equivalents.yml`.
- BASIS 2 driver, first version: the Alicat BASIS 2 gas mass flow meters (B series) and controllers (BC series) over a
  serial line.
- ASCII "BASIS Protocol 2" as the default protocol and Modbus RTU in full behind the same typed API
  (`Config::protocol`); the Modbus flow decimals are a required field with no default.
- `Bus<Port>`: one serial line, one transaction at a time, with the 3.5 character gap, deadlines from the baud rate,
  quarantine after a failed transaction, stray line detection and a non-blocking `Poll()`; `Basis2<Port>`: one
  instrument, up to 26 per line.
- Six guarded commands (`ChangeUnitId`, `SetModbusAddress`, `ChangeBaud`, `SwitchToProtocol1`, `SwitchToProtocol2`,
  `FactoryRestore`), each behind a confirmation token; `Recover()` and the two scans.
- Tests against an independent model instrument with fault injection, four fuzz targets and a corpus, compile-fail
  tests, a host example and ESP-IDF examples (minimal and RS-485 full).
- Declares its hardware level in `driver.yml` (`hardware.level: H0`, host model only) and in the README badge; nothing
  in this driver is verified on a chip.

### Changed

- The ESP32 examples build with espidf-tools v1.1.0, which takes ESP-IDF v5.5.7 (Mbed TLS 3.6.8 security fixes) instead
  of the moving `release/v5.5`; the CI container has the same commit.
- **plan-driver skill: the driver stands on its own.** The plan no longer surveys kb-core or proposes
  concepts to it; section 5 lists what the driver asks of its own port and board instead.
- Takes driver-template #45: `tools/preflight.sh --container` also runs the ESP32 example builds and the MISRA scan, and
  the host tests accept the GCC 10 floor.
- Builds and passes its tests with the declared compiler floor, GCC 10 and Clang 13 (`language.compilers`), as the
  weekly floor job checks.
- Byte and character conversions use `detail::BitCast`, which is `std::bit_cast` where the standard library has it and
  the same-size integer conversion on GCC 10 and Clang 13.
