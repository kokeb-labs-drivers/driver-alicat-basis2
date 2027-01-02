// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_grammar_limits.cpp
 * @brief The first and last value the independent request validators, the reply parsers, the number
 * formatting and the configuration checks accept, and the first value they refuse.
 */
#include <array>
#include <span>
#include <string>
#include <vector>

#include "rig.hpp"

using namespace alicat_basis2;

namespace {

std::span<const char> Chars(const std::string& s) {
  return {s.data(), s.size()};
}

bool Legal(const std::string& body) {
  std::vector<uint8_t> b;
  for (const char c : body + "\r") {
    b.push_back(model::ByteOf(c));
  }
  return ascii::IsLegalRequest(b);
}

std::string Wire(Command c, ascii::Args a) {
  const auto r = ascii::Make(c, 'A', a, true);
  if (!r.ok()) {
    return "refused";
  }
  std::string s;
  for (const uint8_t b : r.value.Bytes()) {
    s.push_back(model::CharOf(b));
  }
  return s.substr(0, s.size() - 1U);
}

bool LegalFrame(std::vector<uint8_t> b) {
  const uint16_t crc = modbus::Crc16(std::span<const uint8_t>{b.data(), b.size()});
  b.push_back(static_cast<uint8_t>(crc & 0xFFU));
  b.push_back(static_cast<uint8_t>(crc >> 8U));
  return modbus::IsLegalModbusRequest(b);
}

} // namespace

TEST_CASE("validator: each integer command accepts its range and nothing beside it") {
  struct Form {
    const char* prefix;
    long long lo;
    long long hi;
  };
  const std::array<Form, 12> forms{{{"DV ", 1, 255},
                                    {"DVAS ", 1, 163837},
                                    {"WD ", 0, 5000},
                                    {"DCA ", 0, 2500},
                                    {"MT ", 0, 7},
                                    {"V ", 1, 32767},
                                    {"ZCA ", 0, 1},
                                    {"GS ", 0, 255},
                                    {"TC ", 0, 3},
                                    {"FPF ", 0, 2},
                                    {"MA ", 1, 247},
                                    {"P ", 1, 1}}};
  for (const Form& f : forms) {
    const std::string p = std::string("A") + f.prefix;
    CHECK(Legal(p + std::to_string(f.lo)));
    CHECK(Legal(p + std::to_string(f.hi)));
    CHECK(!Legal(p + std::to_string(f.hi + 1)));
    if (f.lo > 0) {
      CHECK(!Legal(p + std::to_string(f.lo - 1)));
    }
  }
  CHECK(Legal("ASR 0"));
  CHECK(Legal("ATB 0"));
  CHECK(!Legal("ASR 1"));
  CHECK(!Legal("AWD 05")); // a leading zero
  CHECK(!Legal("AWD 0000000000005"));
}

TEST_CASE("validator: each decimal command accepts its range in thousandths") {
  CHECK(Legal("AS 0"));
  CHECK(Legal("AS 999999999.999"));
  CHECK(!Legal("AS 1000000000"));
  CHECK(Legal("AHPUR 100"));
  CHECK(!Legal("AHPUR 100.001"));
  CHECK(Legal("ART 30"));
  CHECK(!Legal("ART 30.001"));
  CHECK(Legal("ATB 0.001"));
  CHECK(!Legal("ATB 0.0004"));
  CHECK(Legal("ATB 0.0005"));                           // rounds up to one thousandth
  CHECK(!Legal("ART 29.9999995")) /* seven decimals */; // seven decimals
  CHECK(Legal("ART 29.999999"));
  CHECK(!Legal("ART 30.0005"));
  CHECK(Legal("ART 30.000499"));
  CHECK(!Legal("AS 1."));
  CHECK(!Legal("AS 1.x"));
  CHECK(!Legal("AS x"));
}

TEST_CASE("validator: ramps, gains, letters and baud rates") {
  CHECK(Legal("ASR 0.001 3"));
  CHECK(Legal("ASR 999999999.999 5"));
  CHECK(!Legal("ASR 0 3"));
  CHECK(!Legal("ASR 1 2"));
  CHECK(!Legal("ASR 1 6"));
  CHECK(!Legal("ASR 1"));
  CHECK(!Legal("ASR 1 "));
  CHECK(Legal("ALCG 0 0"));
  CHECK(Legal("ALCG 65535 65535"));
  CHECK(!Legal("ALCG 65536 0"));
  CHECK(!Legal("ALCG 0 65536"));
  CHECK(!Legal("ALCG 1"));
  for (const char* b : {"4800", "9600", "19200", "38400", "57600", "115200"}) {
    CHECK(Legal(std::string("ANCB ") + b));
  }
  CHECK(!Legal("ANCB 1200"));
  CHECK(Legal("ALSS A"));
  CHECK(Legal("ALSS S"));
  CHECK(Legal("ALSS U"));
  CHECK(!Legal("ALSS B"));
  CHECK(!Legal("ALSS AA"));
  CHECK(Legal("A@=Z"));
  CHECK(!Legal("A@=1"));
  CHECK(Legal("AGS *"));
  CHECK(!Legal("a"));
  CHECK(!Legal("1"));
  CHECK(Legal("A"));
  CHECK(!Legal(std::string("A") + std::string(46U, '1')));
}

TEST_CASE("format: the argument of a command is printed to its decimals, rounded half away") {
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 12345}), "AS 12.345");
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 12000}), "AS 12");
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 12000, .dec = 3, .trim = false}), "AS 12.000");
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 12345, .dec = 2}), "AS 12.35");
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 12344, .dec = 2}), "AS 12.34");
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 12500, .dec = 0}), "AS 13");
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 5, .dec = 6}), "AS 0.005");
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 5, .dec = 6, .trim = false}), "AS 0.005000");
  CHECK_STR(Wire(Command::SetSetpoint, {.a = 1, .dec = 7}), "refused");
  CHECK_STR(Wire(Command::SetRamp, {.a = 1500, .b = 3}), "ASR 1.5 3");
  CHECK_STR(Wire(Command::SetRamp, {.a = 1500, .b = 5}), "ASR 1.5 5");
  CHECK_STR(Wire(Command::SetRamp, {.a = 1500, .b = 6}), "refused");
  CHECK_STR(Wire(Command::SetRamp, {.a = 1500, .b = 2}), "refused");
  CHECK_STR(Wire(Command::SetRamp, {.a = 1500, .b = 4, .dec = 7}), "refused");
  CHECK_STR(Wire(Command::SetGains, {.a = 0, .b = 65535}), "ALCG 0 65535");
  CHECK_STR(Wire(Command::SetGains, {.a = 0, .b = 65536}), "refused");
  CHECK_STR(Wire(Command::ReadData, {.a = 255}), "ADV 255");
  CHECK_STR(Wire(Command::SetSetpointSource, {.c = 'S'}), "ALSS S");
  CHECK_STR(Wire(Command::SetSetpointSource, {.c = '\0'}), "refused");
  CHECK(ascii::detail::WireMilli(1499, 0) == 1000);
  CHECK(ascii::detail::WireMilli(-1500, 0) == -2000);
  CHECK(ascii::detail::WireMilli(1234, 4) == 1234);
}

TEST_CASE("tokens: the printable range, the longest token and the most tokens") {
  ascii::Tokens t{};
  CHECK(ascii::Tokenize(Chars("! ~"), t) == Error::Ok);
  CHECK_EQ(t.count, 2);
  CHECK_EQ(t.items[1].offset, 2);
  CHECK_EQ(t.items[1].length, 1);
  CHECK(ascii::Tokenize(Chars(std::string("A\x7f")), t) == Error::BadReply);
  CHECK(ascii::Tokenize(Chars(std::string("\x7f")), t) == Error::BadReply);
  CHECK(ascii::Tokenize(Chars(std::string("\x1f")), t) == Error::BadReply);
  CHECK(ascii::Tokenize(Chars(std::string("A\x1f")), t) == Error::BadReply);
  CHECK(ascii::Tokenize(Chars(std::string(32U, 'x')), t) == Error::Ok);
  CHECK(ascii::Tokenize(Chars(std::string(33U, 'x')), t) == Error::BadReply);
  std::string many;
  for (int i = 0; i < 26; ++i) {
    many += "x ";
  }
  CHECK(ascii::Tokenize(Chars(many), t) == Error::Ok);
  CHECK_EQ(t.count, 26);
  CHECK(ascii::Tokenize(Chars(many + "x"), t) == Error::BadReply);
  CHECK(ascii::Tokenize(Chars(""), t) == Error::BadReply);
}

TEST_CASE("reply values: gas names, valve drive, flow and temperature limits") {
  ascii::FrameRules r{};
  r.full_scale_known = true;
  r.full_scale_milli = 100000;
  Frame f{};
  const auto data = [&](const std::string& line, DataItem item) {
    return ascii::DecodeData(Chars(line), static_cast<uint8_t>(item), r, f);
  };
  CHECK(data("A -50", DataItem::Temperature) == Error::Ok);
  CHECK(data("A -50.001", DataItem::Temperature) == Error::OutOfRange);
  CHECK(data("A 150", DataItem::Temperature) == Error::Ok);
  CHECK(data("A 150.001", DataItem::Temperature) == Error::OutOfRange);
  CHECK(data("A 110", DataItem::Flow) == Error::Ok);
  CHECK(data("A -110", DataItem::Flow) == Error::Ok);
  CHECK(data("A 110.001", DataItem::Flow) == Error::OutOfRange);
  CHECK(data("A -110.001", DataItem::Flow) == Error::OutOfRange);
  CHECK(data("A 102.5", DataItem::Setpoint) == Error::Ok);
  CHECK(data("A 102.501", DataItem::Setpoint) == Error::OutOfRange);
  CHECK(data("A -0.001", DataItem::Setpoint) == Error::OutOfRange);
  CHECK(data("A -0.5", DataItem::ValveDrive) == Error::Ok);
  CHECK(data("A -0.501", DataItem::ValveDrive) == Error::OutOfRange);
  CHECK(data("A 100.5", DataItem::ValveDrive) == Error::Ok);
  CHECK(data("A 100.501", DataItem::ValveDrive) == Error::OutOfRange);
  CHECK(data("A CH4", DataItem::Gas) == Error::Ok);
  CHECK(f.gas_known && (f.gas.number == 8));
  CHECK(data("A Mix12345", DataItem::Gas) == Error::Ok);
  CHECK(!f.gas_known);
  CHECK(data("A Mix123456", DataItem::Gas) == Error::BadReply);
  CHECK(data("A Mix!", DataItem::Gas) == Error::BadReply);
  CHECK(data("A 0", DataItem::Status) == Error::Ok);
  CHECK(data("A 255", DataItem::Status) == Error::Ok);
  CHECK_EQ(f.status.unknown_count, 1);
  CHECK(data("A 256", DataItem::Status) == Error::Ok); // not a byte: one unknown flag token
  CHECK_EQ(f.status.unknown_count, 1);
  CHECK(data("A", DataItem::Flow) == Error::BadReply);
  CHECK(data("A 1 2", DataItem::Flow) == Error::BadReply);
}

TEST_CASE("numbers: sign, point and digit limits") {
  Decimal d{};
  CHECK(ascii::ParseDecimal(Chars("123456789012.123456"), d));
  CHECK_EQ(d.decimals, 6);
  CHECK(!ascii::ParseDecimal(Chars("1234567890123"), d));
  CHECK(!ascii::ParseDecimal(Chars("1.1234567"), d));
  CHECK(!ascii::ParseDecimal(Chars("."), d));
  CHECK(!ascii::ParseDecimal(Chars("+"), d));
  CHECK(!ascii::ParseDecimal(Chars(""), d));
  CHECK(ascii::ParseDecimal(Chars("-2.5"), d));
  CHECK_EQ(d.ToMilli(), -2500);
  CHECK(ascii::ParseDecimal(Chars("0.0005"), d));
  CHECK_EQ(d.ToMilli(), 1);
  CHECK(ascii::ParseDecimal(Chars("-0.0005"), d));
  CHECK_EQ(d.ToMilli(), -1);
  CHECK(ascii::EqualsNoCase(Chars("co2"), "CO2"));
  CHECK(!ascii::EqualsNoCase(Chars("co"), "CO2"));
  CHECK(!ascii::EqualsNoCase(Chars("co22"), "CO2"));
  CHECK_EQ(static_cast<int>(model::ByteOf(ascii::Upper('z'))),
           static_cast<int>(model::ByteOf('Z')));
  CHECK_EQ(static_cast<int>(model::ByteOf(ascii::Upper('1'))),
           static_cast<int>(model::ByteOf('1')));
}

TEST_CASE("window replies: the time is a whole number of milliseconds that fits 31 bits") {
  uint32_t ms = 0U;
  ascii::Values v{};
  CHECK(ascii::DecodeWindow(Chars("A 2147483647 1 2"), 'A', 2, ms, v) == Error::Ok);
  CHECK_EQ(ms, 2147483647U);
  CHECK(ascii::DecodeWindow(Chars("A 2147483648 1 2"), 'A', 2, ms, v) == Error::BadReply);
  CHECK(ascii::DecodeWindow(Chars("A 0 1 2"), 'A', 2, ms, v) == Error::Ok);
  CHECK(ascii::DecodeWindow(Chars("A -1 1 2"), 'A', 2, ms, v) == Error::BadReply);
  CHECK(ascii::DecodeWindow(Chars("A 1.5 1 2"), 'A', 2, ms, v) == Error::BadReply);
  CHECK(ascii::IsErrorToken(Chars("?"), 'A'));
  CHECK(ascii::IsErrorToken(Chars("A ?"), 'A'));
  CHECK(!ascii::IsErrorToken(Chars("B ?"), 'A'));
  CHECK(!ascii::IsErrorToken(Chars("A ??"), 'A'));
  CHECK(!ascii::IsErrorToken(Chars("??"), 'A'));
}

TEST_CASE("modbus validator: address, length, function, CRC and value limits") {
  CHECK(LegalFrame({1, 3, 0, 21, 0, 1}));
  CHECK(LegalFrame({247, 3, 0, 21, 0, 1}));
  CHECK(!LegalFrame({0, 3, 0, 21, 0, 1}));
  CHECK(!LegalFrame({248, 3, 0, 21, 0, 1}));
  CHECK(!LegalFrame({1, 4, 0, 21, 0, 1}));
  CHECK(!LegalFrame({1, 3, 0, 21, 0, 0}));
  CHECK(LegalFrame({1, 6, 0, 21, 0, 5}));
  CHECK(!LegalFrame({1, 6, 0, 21, 0, 6}));
  CHECK(LegalFrame({1, 16, 8, 5, 0, 2, 4, 0x7F, 0xFF, 0xFF, 0xFF}));
  CHECK(!LegalFrame({1, 16, 8, 5, 0, 2, 4, 0x80, 0x00, 0x00, 0x00}));
  CHECK(!LegalFrame({1, 16, 8, 5, 0, 1, 4, 0, 0, 0, 0}));
  CHECK(!LegalFrame({1, 16, 8, 5, 0, 2, 2, 0, 0, 0, 0}));
  CHECK(LegalFrame({1, 16, 2, 12, 0, 2, 4, 0x3B, 0x9A, 0xCA, 0x00}));
  CHECK(!LegalFrame({1, 16, 2, 12, 0, 2, 4, 0x3B, 0x9A, 0xCA, 0x01}));
  CHECK(!modbus::BuildRead(0, 21, 1).ok());
  CHECK(!modbus::BuildRead(248, 21, 1).ok());
  CHECK(modbus::BuildRead(247, 81, 60).ok());
  CHECK(!modbus::BuildRead(1, 81, 61).ok());
  CHECK(!modbus::BuildWriteSingle(248, 21, 1).ok());
  CHECK(!modbus::BuildWriteMultiple(0, 2053, 1).ok());
  CHECK(!modbus::BuildWriteMultiple(248, 2053, 1).ok());
  CHECK(modbus::BuildWriteMultiple(247, 2053, 1).ok());
  CHECK(!modbus::BuildWriteSingle(1, 39, 0xAA54).ok());
  CHECK(modbus::BuildWriteSingle(1, 39, 0xAA55).ok());
  CHECK_EQ(modbus::detail::MinFirmwareOver(2100, 1), reg::kFw300);
  CHECK_EQ(modbus::detail::MinFirmwareOver(21, 1), 0);
  CHECK_EQ(modbus::detail::MinFirmwareOver(49, 4), reg::kFw240);
  CHECK_EQ(modbus::detail::MinFirmwareOver(52, 2), reg::kFw255);
}

TEST_CASE("modbus replies: length prediction, echo and read body") {
  const auto len = [](const std::vector<uint8_t>& b) {
    std::string s;
    for (const uint8_t v : b) {
      s.push_back(model::CharOf(v));
    }
    return modbus::ReplyLength(Chars(s));
  };
  CHECK_EQ(len({1}), 0U);
  CHECK_EQ(len({1, 3}), 0U);
  CHECK_EQ(len({1, 3, 4}), 9U);
  CHECK_EQ(len({1, 0x83}), 5U);
  CHECK_EQ(len({1, 6}), 8U);
  CHECK_EQ(len({1, 16}), 8U);
  CHECK_EQ(len({1, 4}), kMaxLine + 1U);
  const auto parse = [](std::vector<uint8_t> body, std::vector<uint8_t> req, uint8_t fn) {
    const uint16_t crc = modbus::Crc16(std::span<const uint8_t>{body.data(), body.size()});
    body.push_back(static_cast<uint8_t>(crc & 0xFFU));
    body.push_back(static_cast<uint8_t>(crc >> 8U));
    std::string s;
    for (const uint8_t v : body) {
      s.push_back(model::CharOf(v));
    }
    modbus::Response out{};
    return modbus::ParseResponse(Chars(s), 1, fn, req, out);
  };
  const std::vector<uint8_t> req{1, 6, 0, 21, 0, 3};
  CHECK(parse({1, 6, 0, 21, 0, 3}, req, 6) == Error::Ok);
  CHECK(parse({1, 6, 0, 21, 0, 4}, req, 6) == Error::BadReply);
  CHECK(parse({1, 6, 0, 21, 0, 3}, {1, 6, 0, 21, 0}, 6) == Error::BadReply);
  CHECK(parse({1, 6, 0, 21, 0, 3, 0}, req, 6) == Error::BadReply);
  CHECK(parse({1, 3, 2, 0, 5}, req, 3) == Error::Ok);
  CHECK(parse({1, 3, 1, 5}, req, 3) == Error::BadReply);
  CHECK(parse({1, 3, 0}, req, 3) == Error::BadReply);
  CHECK(parse({1, 0x83, 2}, req, 3) == Error::Rejected);
  CHECK(parse({1, 0x83, 2, 0}, req, 3) == Error::BadReply);
}

TEST_CASE("configuration: each field accepts its limits and refuses the next value") {
  const auto ok = [](auto set) {
    Config c{};
    set(c);
    return Validate(c) == Error::Ok;
  };
  CHECK(ok([](Config&) {}));
  CHECK(ok([](Config& c) { c.modbus_address = 247; }));
  CHECK(!ok([](Config& c) { c.modbus_address = 248; }));
  CHECK(!ok([](Config& c) { c.modbus_address = 0; }));
  CHECK(ok([](Config& c) { c.setpoint_decimals = 6; }));
  CHECK(!ok([](Config& c) { c.setpoint_decimals = 7; }));
  CHECK(ok([](Config& c) { c.modbus_flow_decimals = 6; }));
  CHECK(!ok([](Config& c) { c.modbus_flow_decimals = 7; }));
  CHECK(!ok([](Config& c) { c.temperature_min_c = c.temperature_max_c; }));
  CHECK(ok([](Config& c) { c.processing_ms = 1; }));
  CHECK(!ok([](Config& c) { c.processing_ms = 0; }));
  CHECK(ok([](Config& c) { c.slow_command_ms = c.processing_ms; }));
  CHECK(!ok([](Config& c) { c.slow_command_ms = static_cast<uint16_t>(c.processing_ms - 1U); }));
  CHECK(ok([](Config& c) { c.restore_holdoff_ms = 1; }));
  CHECK(!ok([](Config& c) { c.restore_holdoff_ms = 0; }));
  CHECK(ok([](Config& c) { c.flow_margin_permille = 1000; }));
  CHECK(!ok([](Config& c) { c.flow_margin_permille = 999; }));
  CHECK(ok([](Config& c) { c.protocol = static_cast<Protocol>(1); }));
  CHECK(!ok([](Config& c) { c.protocol = static_cast<Protocol>(2); }));
  CHECK(!ok([](Config& c) { c.kind = static_cast<DeviceKind>(3); }));
  CHECK(!ok([](Config& c) { c.frame_layout = static_cast<FrameLayout>(3); }));
  CHECK(!ok([](Config& c) { c.unknown_flags = static_cast<UnknownFlagPolicy>(2); }));
  CHECK(!ok([](Config& c) { c.echo = static_cast<EchoMode>(2); }));
  CHECK(!ok([](Config& c) { c.verify_setpoint = static_cast<VerifyPolicy>(2); }));
  CHECK(!ok([](Config& c) { c.firmware_gate = static_cast<FirmwareGate>(2); }));
}
