// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_tables.cpp
 * @brief The command and register tables against the manual (M pp.10 to 27), the numbers the
 * enumerations carry on the wire, the documented defaults and the documented timing.
 */
#include <array>
#include <string>

#include "rig.hpp"

using namespace alicat_basis2;
using ascii::ArgKind;
using reg::Access;

namespace {

struct CommandRow {
  Command id;
  const char* token;
  ArgKind arg;
  bool space;
  bool controller_only;
  uint16_t min_firmware;
  uint16_t reply_max;
  bool slow;
  bool guarded;
  int64_t lo;
  int64_t hi;
  const char* letters;
};

inline constexpr bool Y = true;
inline constexpr bool N = false;

// One row per command of the manual: text after the unit ID, argument form and range, gates.
constexpr CommandRow kWant[] = {
    {Command::Poll, "", ArgKind::None, N, N, 0, 96, N, N, 0, 0, ""},
    {Command::ReadData, "DV", ArgKind::Int, Y, N, 0, 96, N, N, 1, 255, ""},
    {Command::SetSetpoint, "S", ArgKind::Milli, Y, Y, 0, 96, N, N, 0, 999999999999, ""},
    {Command::ReadSetpointSource, "LSS", ArgKind::None, N, Y, 0, 64, N, N, 0, 0, ""},
    {Command::SetSetpointSource, "LSS", ArgKind::Letter, Y, Y, 0, 64, Y, N, 0, 0, "ASU"},
    {Command::ReadRamp, "SR", ArgKind::None, N, Y, 0, 64, N, N, 0, 0, ""},
    {Command::SetRamp, "SR", ArgKind::Ramp, Y, Y, 0, 64, Y, N, 1, 999999999999, ""},
    {Command::DisableRamp, "SR", ArgKind::Int, Y, Y, 0, 64, Y, N, 0, 0, ""},
    {Command::ReadWatchdog, "WD", ArgKind::None, N, Y, 0, 64, N, N, 0, 0, ""},
    {Command::SetWatchdog, "WD", ArgKind::Int, Y, Y, 0, 64, Y, N, 0, 5000, ""},
    {Command::HoldValve, "HPUR", ArgKind::Milli, Y, Y, 0, 96, N, N, 0, 100000, ""},
    {Command::ResumeControl, "C", ArgKind::None, N, Y, 0, 96, N, N, 0, 0, ""},
    {Command::ReadGains, "LCG", ArgKind::None, N, Y, 0, 64, N, N, 0, 0, ""},
    {Command::SetGains, "LCG", ArgKind::IntPair, Y, Y, 0, 64, Y, N, 0, 65535, ""},
    {Command::ReadReferenceTemperature, "RT", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::SetReferenceTemperature, "RT", ArgKind::Milli, Y, N, 0, 64, Y, N, 0, 30000, ""},
    {Command::ReadAveraging, "DCA", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::SetAveraging, "DCA", ArgKind::Int, Y, N, 0, 64, N, N, 0, 2500, ""},
    {Command::ReadTrigger, "MT", ArgKind::None, N, Y, 0, 64, N, N, 0, 0, ""},
    {Command::SetTrigger, "MT", ArgKind::Int, Y, Y, 0, 64, N, N, 0, 7, ""},
    {Command::StartMeasurement, "DVAS", ArgKind::Int, Y, N, 0, 64, N, N, 1, 163837, ""},
    {Command::ReadAverages, "DVAA", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::ReadRanges, "DVAR", ArgKind::None, N, N, 0, 96, N, N, 0, 0, ""},
    {Command::Tare, "V", ArgKind::Int, Y, N, 0, 64, N, N, 1, 32767, ""},
    {Command::ReadAutotare, "ZCA", ArgKind::None, N, Y, 0, 64, N, N, 0, 0, ""},
    {Command::SetAutotare, "ZCA", ArgKind::Int, Y, Y, 0, 64, N, N, 0, 1, ""},
    {Command::ReadGas, "GS", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::ReadGasList, "GS", ArgKind::Star, Y, N, 0x305, 256, N, N, 0, 0, ""},
    {Command::SetGas, "GS", ArgKind::Int, Y, N, 0, 64, N, N, 0, 255, ""},
    {Command::ResetTotal, "T", ArgKind::None, N, N, 0, 96, N, N, 0, 0, ""},
    {Command::SetBatch, "TB", ArgKind::Milli, Y, Y, 0, 64, N, N, 1, 999999999999, ""},
    {Command::DisableBatch, "TB", ArgKind::Int, Y, Y, 0, 64, N, N, 0, 0, ""},
    {Command::ReadTotalizerLimit, "TC", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::SetTotalizerLimit, "TC", ArgKind::Int, Y, N, 0, 64, Y, N, 0, 3, ""},
    {Command::ReadFullScale, "FPF", ArgKind::Int, Y, N, 0, 64, N, N, 0, 2, ""},
    {Command::ChangeUnitId, "@=", ArgKind::Letter, N, N, 0, 96, Y, Y, 0, 0,
     "ABCDEFGHIJKLMNOPQRSTUVWXYZ"},
    {Command::ReadSerialNumber, "SN", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::ReadFirmware, "VE", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::ReadModbusAddress, "MA", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::SetModbusAddress, "MA", ArgKind::Int, Y, N, 0, 64, Y, Y, 1, 247, ""},
    {Command::ReadBaud, "NCB", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::ChangeBaud, "NCB", ArgKind::Int, Y, N, 0, 64, Y, Y, 4800, 115200, ""},
    {Command::ReadProtocol, "P", ArgKind::None, N, N, 0, 64, N, N, 0, 0, ""},
    {Command::SwitchToProtocol1, "P", ArgKind::Int, Y, N, 0, 64, Y, Y, 1, 1, ""},
    {Command::SwitchToProtocol2, "P2", ArgKind::None, N, N, 0, 64, Y, Y, 0, 0, ""},
    {Command::FactoryRestore, "FACTORY RESTORE", ArgKind::None, N, N, 0, 64, Y, Y, 0, 0, ""},
};

struct RegisterRow {
  uint16_t address;
  uint16_t count;
  Access access;
  uint16_t min_fw;
  uint32_t min_value;
  uint32_t max_value;
  uint32_t magic;
};

inline constexpr uint32_t kNone = 0xFFFF'FFFFU;

// The registers of M pp.18 to 27 with the firmware that added each.
constexpr RegisterRow kWantRegisters[] = {
    {21, 1, Access::ReadWrite, 0, 0, 5, kNone},
    {25, 1, Access::Read, 0, 0, 0, kNone},
    {26, 6, Access::Read, 0, 0, 0, kNone},
    {32, 1, Access::Read, 0, 0, 0, kNone},
    {35, 2, Access::Read, 0, 0, 0, kNone},
    {39, 1, Access::Write, 0, 0, 0xAA55, 0xAA55},
    {45, 1, Access::ReadWrite, 0x240, 1, 247, kNone},
    {46, 1, Access::ReadWrite, 0x240, 65, 90, kNone},
    {47, 2, Access::Read, 0x240, 0, 0, kNone},
    {49, 1, Access::Read, 0, 0, 0, kNone},
    {51, 1, Access::ReadWrite, 0x240, 1, 65535, kNone},
    {52, 1, Access::ReadWrite, 0x240, 0, 3000, kNone},
    {53, 1, Access::Write, 0x255, 0, 0xAA55, 0xAA55},
    {54, 1, Access::ReadWrite, 0x300, 0, 3, kNone},
    {55, 1, Access::ReadWrite, 0x300, 0, 2500, kNone},
    {56, 1, Access::ReadWrite, 0x300, 0, 1, kNone},
    {80, 1, Access::Write, 0, 0, 0x5214, 0x5214},
    {81, 60, Access::Read, 0x305, 0, 0, kNone},
    {514, 1, Access::ReadWrite, 0, 0, 5000, kNone},
    {515, 1, Access::ReadWrite, 0, 0, 1, kNone},
    {516, 1, Access::ReadWrite, 0, 0, 2, kNone},
    {519, 1, Access::ReadWrite, 0x240, 0, 65535, kNone},
    {520, 1, Access::ReadWrite, 0x240, 0, 65535, kNone},
    {521, 2, Access::ReadWrite, 0x300, 0, 0xFFFF'FFFFU, kNone},
    {524, 2, Access::ReadWrite, 0x300, 0, 1'000'000'000U, kNone},
    {2053, 2, Access::ReadWrite, 0x210, 0, 0x7FFF'FFFFU, kNone},
    {2100, 1, Access::ReadWrite, 0x300, 0, 255, kNone},
    {2101, 1, Access::Read, 0x300, 0, 0, kNone},
    {2102, 1, Access::Read, 0x300, 0, 0, kNone},
    {2103, 1, Access::Read, 0x300, 0, 0, kNone},
    {2104, 2, Access::Read, 0x300, 0, 0, kNone},
    {2106, 1, Access::Read, 0x300, 0, 0, kNone},
    {2107, 1, Access::Read, 0x300, 0, 0, kNone},
    {2108, 2, Access::Read, 0x300, 0, 0, kNone},
    {4200, 1, Access::ReadWrite, 0x300, 0, 7, kNone},
    {4201, 1, Access::ReadWrite, 0x300, 1, 65535, kNone},
    {4202, 8, Access::Read, 0x300, 0, 0, kNone},
    {4210, 4, Access::Read, 0x300, 0, 0, kNone},
    {4214, 2, Access::Read, 0x300, 0, 0, kNone},
};

} // namespace

TEST_CASE("each command row matches the manual") {
  std::size_t rows = 0U;
  for (const CommandRow& w : kWant) {
    const ascii::CommandSpec& s = ascii::kCommands[rows];
    CHECK_EQ(static_cast<int>(s.id), static_cast<int>(w.id));
    CHECK_EQ(static_cast<int>(w.id), static_cast<int>(rows));
    CHECK_STR(s.token, w.token);
    CHECK_STR(s.letters, w.letters);
    CHECK_EQ(static_cast<int>(s.arg), static_cast<int>(w.arg));
    CHECK_EQ(s.space, w.space);
    CHECK_EQ(s.controller_only, w.controller_only);
    CHECK_EQ(s.min_firmware, w.min_firmware);
    CHECK_EQ(s.reply_max, w.reply_max);
    CHECK_EQ(s.slow, w.slow);
    CHECK_EQ(s.guarded, w.guarded);
    CHECK_EQ(s.lo, w.lo);
    CHECK_EQ(s.hi, w.hi);
    ++rows;
  }
  CHECK_EQ(rows, ascii::kCommandRows);
}

TEST_CASE("each register row matches the manual") {
  std::size_t rows = 0U;
  for (const RegisterRow& w : kWantRegisters) {
    const reg::RegisterSpec& s = reg::kRegisters[rows];
    CHECK_EQ(s.address, w.address);
    CHECK_EQ(s.count, w.count);
    CHECK_EQ(static_cast<int>(s.access), static_cast<int>(w.access));
    CHECK_EQ(s.min_fw, w.min_fw);
    CHECK_EQ(s.min_value, w.min_value);
    CHECK_EQ(s.max_value, w.max_value);
    CHECK_EQ(s.magic, w.magic);
    ++rows;
  }
  CHECK_EQ(rows, reg::kRegisterRows);
}

TEST_CASE("register addresses and magic values match the manual") {
  const std::array<uint16_t, 39> got{
      reg::kBaud,           reg::kFirmware,       reg::kSerial,
      reg::kSensorOffset,   reg::kFullScaleSccm,  reg::kTare,
      reg::kModbusAddress,  reg::kUnitId,         reg::kFullScale,
      reg::kFlowUnit,       reg::kTareSamples,    reg::kRefTemperature,
      reg::kTotalReset,     reg::kTotalLimit,     reg::kAveraging,
      reg::kProtocol,       reg::kFactoryRestore, reg::kGasTable,
      reg::kWatchdog,       reg::kAutotare,       reg::kSetpointType,
      reg::kGainP,          reg::kGainI,          reg::kBatch,
      reg::kRamp,           reg::kSetpoint,       reg::kGas,
      reg::kStatus,         reg::kTemperature,    reg::kFlow,
      reg::kTotal,          reg::kSetpointRead,   reg::kValveDrive,
      reg::kBatchRemaining, reg::kTrigger,        reg::kSamples,
      reg::kMeasureBlock,   reg::kPreviousBlock,  reg::kPreviousAvgFlow};
  const std::array<uint16_t, 39> want{21,   25,   26,   32,   35,   39,   45,   46,   47,   49,
                                      51,   52,   53,   54,   55,   56,   80,   81,   514,  515,
                                      516,  519,  520,  521,  524,  2053, 2100, 2101, 2102, 2103,
                                      2104, 2106, 2107, 2108, 4200, 4201, 4202, 4210, 4214};
  for (std::size_t i = 0U; i < got.size(); ++i) {
    CHECK_EQ(got[i], want[i]);
  }
  CHECK_EQ(reg::kMagicAction, 0xAA55);
  CHECK_EQ(reg::kMagicRestore, 0x5214);
  CHECK_EQ(reg::kMaxRead, 60);
  CHECK_EQ(reg::kFw210, 0x210);
  CHECK_EQ(reg::kFw222, 0x222);
  CHECK_EQ(reg::kFw240, 0x240);
  CHECK_EQ(reg::kFw255, 0x255);
  CHECK_EQ(reg::kFw300, 0x300);
  CHECK_EQ(reg::kFw305, 0x305);
}

TEST_CASE("flow unit codes and labels follow the manual's table") {
  const std::array<const char*, 20> want{
      "SCCM", "NCCM", "SLPM",  "NLPM",  "SmL/s", "NmL/s", "SmL/m", "NmL/m", "SL/h", "NL/h",
      "SCCS", "NCCS", "Sm3/h", "Nm3/h", "Sm3/d", "Nm3/d", "SCIM",  "SCFM",  "SCFH", "SCFD"};
  for (std::size_t i = 0U; i < want.size(); ++i) {
    CHECK_STR(reg::kFlowUnitLabels[i], want[i]);
    CHECK_EQ(static_cast<int>(reg::FlowUnitFromCode(static_cast<uint16_t>(i))),
             static_cast<int>(i));
  }
  CHECK_EQ(static_cast<int>(reg::FlowUnitFromCode(19)), static_cast<int>(FlowUnit::Scfd));
  CHECK_EQ(static_cast<int>(reg::FlowUnitFromCode(20)), static_cast<int>(FlowUnit::Other));
  CHECK_EQ(static_cast<int>(FlowUnit::Other), 20);
}

TEST_CASE("the enumerations carry the numbers of the manual") {
  CHECK_EQ(static_cast<int>(gas::kAir.number), 0);
  CHECK_EQ(static_cast<int>(gas::kArgon.number), 1);
  CHECK_EQ(static_cast<int>(gas::kCarbonDioxide.number), 2);
  CHECK_EQ(static_cast<int>(gas::kNitrogen.number), 3);
  CHECK_EQ(static_cast<int>(gas::kOxygen.number), 4);
  CHECK_EQ(static_cast<int>(gas::kNitrousOxide.number), 5);
  CHECK_EQ(static_cast<int>(gas::kHydrogen.number), 6);
  CHECK_EQ(static_cast<int>(gas::kHelium.number), 7);
  CHECK_EQ(static_cast<int>(gas::kMethane.number), 8);
  CHECK_EQ(static_cast<int>(SetpointSource::Analog), 0);
  CHECK_EQ(static_cast<int>(TimeUnit::Millisecond), 3);
  CHECK_EQ(static_cast<int>(TimeUnit::Second), 4);
  CHECK_EQ(static_cast<int>(TimeUnit::Minute), 5);
  CHECK_EQ(static_cast<int>(TotalizerLimit::HoldNoError), 0);
  CHECK_EQ(static_cast<int>(TotalizerLimit::ResetNoError), 1);
  CHECK_EQ(static_cast<int>(TotalizerLimit::HoldWithError), 2);
  CHECK_EQ(static_cast<int>(TotalizerLimit::ResetWithError), 3);
  CHECK_EQ(static_cast<int>(FullScaleItem::MaxTemperature), 2);
  CHECK_EQ(static_cast<int>(DataItem::Temperature), 4);
  CHECK_EQ(static_cast<int>(DataItem::ValveDrive), 8);
  CHECK_EQ(static_cast<int>(DataItem::Gas), 16);
  CHECK_EQ(static_cast<int>(DataItem::TotalVolume), 32);
  CHECK_EQ(static_cast<int>(DataItem::BatchRemaining), 64);
  CHECK_EQ(static_cast<int>(TriggerMode::OnSetpointChange), 1);
  CHECK_EQ(static_cast<int>(TriggerMode::OnHoldChange), 2);
  CHECK_EQ(static_cast<int>(TriggerMode::OnAverageRead), 4);
  CHECK_EQ(static_cast<int>(CommandProtocol::BasisProtocol2), 0);
  CHECK_EQ(static_cast<int>(CommandProtocol::BasisProtocol1), 1);
  CHECK_EQ(static_cast<int>(LogLevel::Error), 0);
  CHECK_EQ(static_cast<int>(DeviceKind::Controller), 2);
  CHECK_EQ(static_cast<int>(FrameLayout::Controller), 2);
  CHECK_EQ(static_cast<int>(Error::GuardNotConfirmed), 24);
}

TEST_CASE("each status bit sets its own flag") {
  for (uint32_t bit = 0U; bit < 8U; ++bit) {
    const StatusFlags s = StatusFromBits(1U << bit);
    CHECK_EQ(s.mass_flow_over, bit == 0U);
    CHECK_EQ(s.temperature_over, bit == 1U);
    CHECK_EQ(s.totalizer_over, bit == 2U);
    CHECK_EQ(s.valve_hold, bit == 3U);
    CHECK_EQ(s.valve_thermal, bit == 4U);
    CHECK_EQ(s.unknown_count, (bit > 4U) ? 1U : 0U);
  }
}

TEST_CASE("a default configuration holds the documented values") {
  const Config c{};
  CHECK_EQ(c.modbus_address, 1);
  CHECK_EQ(c.baud, 38400U);
  CHECK_EQ(c.processing_ms, 50);
  CHECK_EQ(c.slow_command_ms, 1000);
  CHECK_EQ(c.restore_holdoff_ms, 3000);
  CHECK_EQ(c.read_retries, 1);
  CHECK_EQ(c.flow_margin_permille, 1100);
  CHECK_EQ(c.temperature_min_c, -50);
  CHECK_EQ(c.temperature_max_c, 150);
  CHECK_EQ(c.setpoint_decimals, 3);
  CHECK_EQ(c.verify_tolerance_permille, 5);
  CHECK_EQ(c.saved_setpoint_min_interval_ms, 180000U);
  CHECK_EQ(c.assume_firmware, 0);
  CHECK_EQ(c.full_scale_override_milli, 0U);
}

TEST_CASE("the waits follow the character times of the manual") {
  // 3.5 characters of 10 bits, whole milliseconds, never 0 (docs/protocols.md, Timing).
  const std::array<uint32_t, 6> baud{4800U, 9600U, 19200U, 38400U, 57600U, 115200U};
  const std::array<uint32_t, 6> t35{8U, 4U, 2U, 1U, 1U, 1U};
  for (std::size_t i = 0U; i < baud.size(); ++i) {
    CHECK_EQ(alicat_basis2::detail::T35Ms(baud[i]), t35[i]);
    CHECK_EQ(alicat_basis2::detail::LineMs(96U, baud[i]), (96U * 10000U + baud[i] - 1U) / baud[i]);
    CHECK_EQ(alicat_basis2::detail::ModbusFrameMs(8U, baud[i]), (88000U + baud[i] - 1U) / baud[i]);
  }
  CHECK_EQ(alicat_basis2::detail::ModbusGapMs(4800U), 9U);
  CHECK_EQ(alicat_basis2::detail::ModbusGapMs(9600U), 5U);
  CHECK_EQ(alicat_basis2::detail::ModbusGapMs(19200U), 3U);
  CHECK_EQ(alicat_basis2::detail::ModbusGapMs(19201U), 2U);
  CHECK_EQ(alicat_basis2::detail::T35Ms(35000U), 1U);
  CHECK_EQ(alicat_basis2::detail::T35Ms(100000000U), 1U);
}
