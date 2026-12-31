// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_limits.cpp
 * @brief The first and last value each call takes, which calls work before `Begin()`, the reply
 * values that are refused as malformed, and the firmware text and sign conversions.
 */
#include <array>
#include <string>

#include "rig.hpp"

using alicat_basis2::Error;
using alicat_basis2::Text;
using rig::E;
using rig::Start;
namespace detail = alicat_basis2::detail;

namespace {

/// `call` fails with `error` and nothing is written.
template <typename R, typename Call>
bool Unsent(R& r, Error error, Call call) {
  const std::size_t n = r.inst.writes.size();
  return (call().error == error) && (r.inst.writes.size() == n);
}

/// The instrument answers the next command with `reply`.
template <typename R>
void Answer(R& r, const std::string& reply) {
  r.inst.faults = model::Faults{};
  r.inst.faults.count = 1;
  r.inst.faults.replace = reply;
}

Text TextOf(const std::string& s) {
  Text t{};
  for (std::size_t i = 0U; (i < s.size()) && (i < t.chars.size()); ++i) {
    t.chars[i] = s[i];
    t.length = static_cast<uint8_t>(i + 1U);
  }
  return t;
}

/// Calls that need the port up but not the identity: each reaches the instrument without `Begin()`.
template <typename R>
void ExpectSendsWithoutBegin(R& r) {
  REQUIRE(r.drv.EnsureInitialized().ok());
  const auto sends = [&r](auto call) {
    const std::size_t n = r.inst.writes.size();
    const Error e = call().error;
    return (e != Error::NotInitialized) && (r.inst.writes.size() > n);
  };
  CHECK(sends([&] { return r.drv.SetWatchdog(10); }));
  CHECK(sends([&] { return r.drv.SetGains(100, 200); }));
  CHECK(sends([&] { return r.drv.ReadGains(); }));
  CHECK(sends([&] { return r.drv.DisableRamp(); }));
  CHECK(sends([&] { return r.drv.StartMeasurement(100); }));
  CHECK(sends([&] { return r.drv.ReadAverages(); }));
  CHECK(sends([&] { return r.drv.ReadRanges(); }));
  CHECK(sends([&] { return r.drv.Tare(100); }));
  CHECK(sends([&] { return r.drv.SetGas(alicat_basis2::GasId{1}); }));
  CHECK(sends([&] { return r.drv.ReadGasList(); }));
  CHECK(sends([&] { return r.drv.ResetTotal(); }));
  CHECK(sends([&] { return r.drv.DisableBatch(); }));
  CHECK(sends([&] { return r.drv.SetReferenceTemperature(21.0); }));
  CHECK(sends([&] { return r.drv.SetSetpointSource(alicat_basis2::SetpointSource::Analog); }));
}

} // namespace

TEST_CASE("limits: calls that need no identity work before Begin, on ASCII") {
  model::FullRig r;
  ExpectSendsWithoutBegin(r);
}

TEST_CASE("limits: calls that need no identity work before Begin, on Modbus") {
  model::FullRig r(model::ModbusConfig());
  ExpectSendsWithoutBegin(r);
  const auto sends = [&r](auto call) {
    const std::size_t n = r.inst.writes.size();
    return (call().error != Error::NotInitialized) && (r.inst.writes.size() > n);
  };
  CHECK(sends([&] { return r.drv.ReadPreviousMeasurement(); }));
  CHECK(sends([&] { return r.drv.ReadFullScaleSccm(); }));
  CHECK(sends([&] { return r.drv.ReadSensorOffset(); }));
}

TEST_CASE("limits: before EnsureInitialized nothing is sent") {
  model::FullRig r;
  CHECK(Unsent(r, Error::NotInitialized, [&] { return r.drv.SetWatchdog(10); }));
  CHECK(Unsent(r, Error::NotInitialized, [&] { return r.drv.SetGains(1, 1); }));
  CHECK(Unsent(r, Error::NotInitialized, [&] { return r.drv.ResetTotal(); }));
  CHECK(Unsent(r, Error::NotInitialized, [&] { return r.drv.ScanUnitIds(); }));
}

TEST_CASE("limits: the watchdog is 0 to 5000 ms, a gain 0 to 65535") {
  for (const bool modbus : {false, true}) {
    model::FullRig r(modbus ? model::ModbusConfig() : alicat_basis2::Config{});
    REQUIRE(Start(r));
    const auto unsent = [&r](auto call) { return Unsent(r, Error::InvalidArgument, call); };
    CHECK(r.drv.SetWatchdog(5000).ok());
    CHECK(unsent([&] { return r.drv.SetWatchdog(5001); }));
    CHECK(r.drv.SetGains(65535, 0).error != Error::InvalidArgument);
    CHECK(r.drv.SetGains(0, 65535).error != Error::InvalidArgument);
    CHECK(unsent([&] { return r.drv.SetGains(65536, 0); }));
    CHECK(unsent([&] { return r.drv.SetGains(0, 65536); }));
  }
}

TEST_CASE("limits: tare, measurement and ramp arguments") {
  model::FullRig r;
  REQUIRE(Start(r));
  const auto unsent = [&r](auto call) { return Unsent(r, Error::InvalidArgument, call); };
  CHECK(unsent([&] { return r.drv.Tare(0); }));
  CHECK(unsent([&] { return r.drv.Tare(32768); }));
  CHECK(r.drv.Tare(32767).error != Error::InvalidArgument);
  CHECK(r.drv.Tare(1).error != Error::InvalidArgument);
  CHECK(unsent([&] { return r.drv.StartMeasurement(0); }));
  CHECK(r.drv.StartMeasurement(1).ok());
  CHECK(unsent([&] { return r.drv.SetRamp(0.0, alicat_basis2::TimeUnit::Second); }));
  CHECK(unsent([&] { return r.drv.SetRamp(1.0, static_cast<alicat_basis2::TimeUnit>(2U)); }));
  CHECK(unsent([&] { return r.drv.SetRamp(1.0, static_cast<alicat_basis2::TimeUnit>(6U)); }));
  CHECK(r.drv.SetRamp(0.001, alicat_basis2::TimeUnit::Millisecond).ok());
  CHECK(r.drv.SetRamp(1.0, alicat_basis2::TimeUnit::Minute).ok());
}

TEST_CASE("limits: Modbus addresses are 1 to 247") {
  model::FullRig r(model::ModbusConfig());
  REQUIRE(Start(r));
  const auto unsent = [&r](auto call) { return Unsent(r, Error::InvalidArgument, call); };
  const alicat_basis2::ConfirmAddressChange yes{};
  CHECK(unsent([&] { return r.drv.SetModbusAddress(0, yes); }));
  CHECK(unsent([&] { return r.drv.SetModbusAddress(248, yes); }));
  CHECK(unsent([&] { return r.drv.ScanModbusAddresses(0, 1); }));
  CHECK(unsent([&] { return r.drv.ScanModbusAddresses(1, 248); }));
  CHECK(unsent([&] { return r.drv.ScanModbusAddresses(9, 8); }));
  CHECK(r.drv.SetModbusAddress(247, yes).ok());
  CHECK(r.inst.modbus_address == 247U);
  const auto scan = r.drv.ScanModbusAddresses(247, 247);
  REQUIRE(scan.ok());
  CHECK_EQ(scan.value.found[247 / 8], 1U << (247 % 8));
  CHECK_EQ(scan.value.found[247U / 8U], 1U << (247U % 8U));
}

TEST_CASE("limits: a ramp or gain reply outside its range is a bad reply") {
  model::FullRig r;
  REQUIRE(Start(r));
  Answer(r, "A 65535 65535");
  CHECK(r.drv.ReadGains().ok());
  for (const char* bad : {"A 65536 1", "A 1 65536", "A -1 1", "A 1 -1", "A 1.5 1", "A 1 1.5"}) {
    r.inst.faults = model::Faults{};
    r.inst.Advance(1'000'000);
    Answer(r, bad);
    CHECK_EQ(E(r.drv.ReadGains().error), E(Error::BadReply));
  }
  for (const char* bad : {"A 1.0 2", "A 1.0 6", "A -1.0 4", "A 1.0 4.5"}) {
    r.inst.faults = model::Faults{};
    r.inst.Advance(1'000'000);
    Answer(r, bad);
    CHECK_EQ(E(r.drv.ReadRamp().error), E(Error::BadReply));
  }
}

TEST_CASE("limits: firmware text is three parts of 0 to 15, with an optional leading V") {
  CHECK_EQ(detail::ParseFirmware(TextOf("3.0.5")), 0x305U);
  CHECK_EQ(detail::ParseFirmware(TextOf("3v0v5")), 0x305U);
  CHECK_EQ(detail::ParseFirmware(TextOf("V3.0.5")), 0x305U);
  CHECK_EQ(detail::ParseFirmware(TextOf("v15V15v15")), 0xFFFU);
  CHECK_EQ(detail::ParseFirmware(TextOf("10.11.12")), 0xABCU);
  for (const char* bad : {"16.0.0", "0.16.0", "0.0.16", "003.0.5", "3.0", "3.0.", "3..5", ".3.0.5",
                          "3.0.5.1", "3.0.5v", "x3.0.5", "3-0-5", ""}) {
    CHECK_EQ(detail::ParseFirmware(TextOf(bad)), 0U);
  }
}

TEST_CASE("limits: registers are two's complement from the top bit") {
  CHECK_EQ(detail::Signed16(0x7FFFU), 32767);
  CHECK_EQ(detail::Signed16(0x8000U), -32768);
  CHECK_EQ(detail::Signed16(0xFFFFU), -1);
  CHECK_EQ(detail::Signed32(0x7FFF'FFFFU), 2147483647);
  CHECK_EQ(detail::Signed32(0x8000'0000U), -2147483648LL);
  CHECK_EQ(detail::Signed32(0xFFFF'FFFFU), -1);
}

TEST_CASE("limits: a ramp time unit in milliseconds") {
  CHECK(detail::RampUnitMs(3U) == 1.0);
  CHECK(detail::RampUnitMs(4U) == 1000.0);
  CHECK(detail::RampUnitMs(5U) == 60000.0);
}

TEST_CASE("limits: scaling rounds half up and refuses what does not fit") {
  int64_t out = 0;
  CHECK(detail::ScaleNonNegative(0.0, 1000.0, 5, out));
  CHECK_EQ(out, 0);
  CHECK(detail::ScaleNonNegative(2.5, 1.0, 5, out));
  CHECK_EQ(out, 3);
  CHECK(detail::ScaleNonNegative(2.25, 1.0, 5, out));
  CHECK_EQ(out, 2);
  CHECK(detail::ScaleNonNegative(5.0, 1.0, 5, out));
  CHECK(!detail::ScaleNonNegative(5.5, 1.0, 5, out));
  CHECK(!detail::ScaleNonNegative(-0.001, 1000.0, 5, out));
}
