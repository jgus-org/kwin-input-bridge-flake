// classify() over the capability masks a live Sunshine session publishes. The five sunshine_* fixtures are the EVIOCGBIT masks evtest reported for `libvirtualhid Keyboard|Mouse|Mouse (Absolute)|Touchscreen|Pen Tablet` in a streaming session; sunshine_gamepad follows the x360 profile in libvirtualhid's src/platform/linux/uhid_backend.cpp, which no session published during the capture because no controller was connected. No /dev/input, no Sunshine, no KWin.

#include <gtest/gtest.h>
#include <linux/input-event-codes.h>
#include <linux/input.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>

#include "kwin-input-bridge.hpp"

using kib::Caps;
using kib::classify;
using kib::Role;
using kib::test_bit;

namespace {

template<std::size_t N> void set_bits(std::array<std::uint64_t, N>& words, std::initializer_list<unsigned> codes) {
  for (unsigned code : codes) words[code / 64] |= 1ULL << (code % 64);
}

Caps sunshine_keyboard() {
  Caps c;
  c.ev[0] = (1ULL << EV_SYN) | (1ULL << EV_KEY);
  c.key[0] = 0x7fffffffffffffffULL;
  for (std::size_t i = 1; i < 11; ++i) c.key[i] = ~0ULL;
  c.key[11] = 0xfffffffeULL;
  return c;
}

Caps sunshine_relative_mouse() {
  Caps c;
  c.ev[0] = (1ULL << EV_SYN) | (1ULL << EV_KEY) | (1ULL << EV_REL);
  set_bits(c.key, {BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA});
  set_bits(c.rel, {REL_X, REL_Y, REL_HWHEEL, REL_WHEEL, REL_WHEEL_HI_RES, REL_HWHEEL_HI_RES});
  return c;
}

Caps sunshine_absolute_mouse() {
  Caps c;
  c.ev[0] = (1ULL << EV_SYN) | (1ULL << EV_KEY) | (1ULL << EV_ABS);
  set_bits(c.key, {BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA});
  set_bits(c.abs, {ABS_X, ABS_Y});
  return c;
}

Caps sunshine_touchscreen() {
  Caps c;
  c.ev[0] = (1ULL << EV_SYN) | (1ULL << EV_KEY) | (1ULL << EV_ABS);
  set_bits(c.key, {BTN_TOUCH});
  set_bits(
      c.abs,
      {ABS_X,
       ABS_Y,
       ABS_PRESSURE,
       ABS_MT_SLOT,
       ABS_MT_ORIENTATION,
       ABS_MT_POSITION_X,
       ABS_MT_POSITION_Y,
       ABS_MT_TRACKING_ID,
       ABS_MT_PRESSURE});
  return c;
}

Caps sunshine_pen_tablet() {
  Caps c;
  c.ev[0] = (1ULL << EV_SYN) | (1ULL << EV_KEY) | (1ULL << EV_ABS);
  set_bits(
      c.key,
      {BTN_TOOL_PEN,
       BTN_TOOL_RUBBER,
       BTN_TOOL_BRUSH,
       BTN_TOOL_PENCIL,
       BTN_TOOL_AIRBRUSH,
       BTN_STYLUS3,
       BTN_TOUCH,
       BTN_STYLUS,
       BTN_STYLUS2});
  set_bits(c.abs, {ABS_X, ABS_Y, ABS_PRESSURE, ABS_DISTANCE, ABS_TILT_X, ABS_TILT_Y});
  return c;
}

Caps sunshine_gamepad() {
  Caps c;
  c.ev[0] = (1ULL << EV_SYN) | (1ULL << EV_KEY) | (1ULL << EV_ABS);
  set_bits(
      c.key,
      {BTN_SOUTH,
       BTN_EAST,
       BTN_C,
       BTN_NORTH,
       BTN_WEST,
       BTN_Z,
       BTN_TL,
       BTN_TR,
       BTN_TL2,
       BTN_TR2,
       BTN_SELECT,
       BTN_START,
       BTN_MODE,
       BTN_THUMBL,
       BTN_THUMBR});
  set_bits(c.abs, {ABS_X, ABS_Y, ABS_RX, ABS_RY, ABS_Z, ABS_RZ, ABS_HAT0X, ABS_HAT0Y});
  return c;
}

Caps power_button() {
  Caps c;
  c.ev[0] = (1ULL << EV_SYN) | (1ULL << EV_KEY);
  set_bits(c.key, {KEY_POWER});
  return c;
}

TEST(Classify, SunshineKeyboard) { EXPECT_EQ(classify(sunshine_keyboard()), Role::keyboard); }

TEST(Classify, SunshineRelativeMouse) { EXPECT_EQ(classify(sunshine_relative_mouse()), Role::relative); }

TEST(Classify, SunshineAbsoluteMouse) { EXPECT_EQ(classify(sunshine_absolute_mouse()), Role::absolute); }

TEST(Classify, DeclinesAxisDevicesThatAreNotPointers) {
  for (const Caps& c : {sunshine_touchscreen(), sunshine_pen_tablet(), sunshine_gamepad()}) {
    ASSERT_TRUE(test_bit(c.abs, ABS_X)) << "the fixture stopped carrying the axis that makes it a hazard";
    EXPECT_EQ(classify(c), std::nullopt);
  }
}

TEST(Classify, DeclinesKeyDeviceThatIsNotALayout) { EXPECT_EQ(classify(power_button()), std::nullopt); }

}  // namespace
