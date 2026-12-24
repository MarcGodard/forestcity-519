// What PlayStation and Switch pads send over USB and Bluetooth, for systems without a driver that says it in plain words (Windows).
// Report layouts as in the Linux drivers hid-playstation and hid-nintendo, and SDL's for the short reports over Bluetooth.
#pragma once
#include <algorithm>

#include "../src/plat_pad.h"

enum PadHid { PH_NONE, PH_DS4, PH_DS5, PH_SWITCH };
static PadHid padHidOf(int maker, int model) {
  if (maker == 0x054c) return model == 0x05c4 || model == 0x09cc || model == 0x0ba0 ? PH_DS4 : model == 0x0ce6 || model == 0x0df2 ? PH_DS5 : PH_NONE;
  return maker == 0x057e && model == 0x2009 ? PH_SWITCH : PH_NONE;
}
// Sony's radio stick for the DualShock 4 is there without a pad too, and sends zeros then, which would be sticks pushed into a corner.
static bool padHidEmpty(int model, const uint8_t *d, int n) { return model == 0x0ba0 && n > 31 && d[0] == 0x01 && d[31] & 4; }
// Reads one report into p, the axes and down only. usb: came over the cable. False: not a report about buttons.
static bool padHidRead(PadHid kind, bool usb, const uint8_t *d, int n, PlatPad &p) {
  uint32_t b = 0;
  auto on = [&](bool q, int k) { b |= q ? 1u << k : 0; };
  auto hat = [&](int h) { on(h == 7 || h == 0 || h == 1, PB_UP), on(h >= 1 && h <= 3, PB_RIGHT), on(h >= 3 && h <= 5, PB_DOWN), on(h >= 5 && h <= 7, PB_LEFT); };
  auto side = [](float v) { return std::max(-1.f, std::min(1.f, v)); };
  if (n < 1) return false;
  if (kind == PH_DS4 || kind == PH_DS5) {
    const uint8_t *q, *k, *t;  // sticks, buttons, triggers
    if (kind == PH_DS5 && ((d[0] == 0x01 && usb && n >= 11) || (d[0] == 0x31 && n >= 12)))
      q = d + (d[0] == 0x31 ? 2 : 1), k = q + 7, t = q + 4;
    else if ((d[0] == 0x01 && n >= 10) || (kind == PH_DS4 && d[0] == 0x11 && n >= 12))
      q = d + (d[0] == 0x11 ? 3 : 1), k = q + 4, t = q + 7;
    else
      return false;
    auto s = [&](int i) { return side((q[i] - 127.5f) / 127.5f); };
    p.lx = s(0), p.ly = -s(1), p.rx = s(2), p.ry = -s(3), p.lt = t[0] / 255.f, p.rt = t[1] / 255.f;
    hat(k[0] & 15);
    on(k[0] & 0x10, PB_X), on(k[0] & 0x20, PB_A), on(k[0] & 0x40, PB_B), on(k[0] & 0x80, PB_Y);
    on(k[1] & 1, PB_LB), on(k[1] & 2, PB_RB), on(k[1] & 0x10, PB_VIEW), on(k[1] & 0x20, PB_MENU), on(k[1] & 0x40, PB_L3), on(k[1] & 0x80, PB_R3);
  } else if (kind == PH_SWITCH && d[0] == 0x30 && n >= 12) {
    const uint8_t *k = d + 3, *q = d + 6;
    auto s = [&](const uint8_t *r, bool y) { return side(((y ? r[1] >> 4 | r[2] << 4 : r[0] | (r[1] & 15) << 8) - 2048) / 1450.f); };  // each stick differs a little; its own figures are not asked for
    p.lx = s(q, false), p.ly = s(q, true), p.rx = s(q + 3, false), p.ry = s(q + 3, true);
    on(k[0] & 1, PB_X), on(k[0] & 2, PB_Y), on(k[0] & 4, PB_A), on(k[0] & 8, PB_B), on(k[0] & 0x40, PB_RB);
    on(k[1] & 1, PB_VIEW), on(k[1] & 2, PB_MENU), on(k[1] & 4, PB_R3), on(k[1] & 8, PB_L3);
    on(k[2] & 1, PB_DOWN), on(k[2] & 2, PB_UP), on(k[2] & 4, PB_RIGHT), on(k[2] & 8, PB_LEFT), on(k[2] & 0x40, PB_LB);
    p.lt = (float)(k[2] >> 7 & 1), p.rt = (float)(k[0] >> 7 & 1);
  } else if (kind == PH_SWITCH && d[0] == 0x3f && n >= 12) {
    auto s = [&](int i) { return side(((d[i] | d[i + 1] << 8) - 32768) / 23000.f); };
    p.lx = s(4), p.ly = -s(6), p.rx = s(8), p.ry = -s(10);
    on(d[1] & 1, PB_A), on(d[1] & 2, PB_B), on(d[1] & 4, PB_X), on(d[1] & 8, PB_Y), on(d[1] & 0x10, PB_LB), on(d[1] & 0x20, PB_RB);
    on(d[2] & 1, PB_VIEW), on(d[2] & 2, PB_MENU), on(d[2] & 4, PB_L3), on(d[2] & 8, PB_R3);
    hat(d[3]);
    p.lt = (float)(d[1] >> 6 & 1), p.rt = (float)(d[1] >> 7 & 1);
  } else
    return false;
  on(p.lt > (p.down >> PB_LT & 1 ? .15f : .3f), PB_LT), on(p.rt > (p.down >> PB_RT & 1 ? .15f : .3f), PB_RT);
  p.down = b;
  return true;
}
