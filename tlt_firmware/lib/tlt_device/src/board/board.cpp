// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/board.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>
#include <ArduinoLog.h>
#include <class/hid/hid.h>
#include <hardware/irq.h>          // shared USBCTRL_IRQ handler for ack stamps
#include <hardware/structs/usb.h>  // usb_hw->buf_status, usb_hw->sof_rd
#include <hardware/timer.h>        // timer_hw->timerawl
#include <pico/time.h>  // time_us_64, sleep_us: 64-bit-native clock and delay

#include <array>
#include <charconv>
#include <cstring>
#include <system_error>
#include <tuple>

#include "adc/stream.h"
#include "board/pins.h"
#include "data_types.h"

namespace typing_latency_tester {
namespace {

//
// === Constants ===
//

/// HID polling. 1 kHz default = 1. Slower = 8 for hardware testing.
constexpr uint8_t kHidPollingIntervalMs{1};

/// HID report descriptor, which might vary in length.
// NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
constexpr uint8_t kHidReportDescriptor[] = {TUD_HID_REPORT_DESC_KEYBOARD()};

/// HID report ID, for Tiny USB API.
constexpr uint8_t kHidReportId = 0;

/// Conversion table from ASCII to HID keycode and modifier.
///
/// First byte is 0 for no shift, 1 for shift, second byte is the base keycode.
constexpr std::array<std::array<uint8_t, 2>, 128> kAsciiToHid = {
    {HID_ASCII_TO_KEYCODE}};

//
// === Typing shared state ===
//

/// C buffer for TinyUSB HID to read from.
// NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
constinit uint8_t keycode[6] = {0};

/// BUFF_STATUS bit for HID IN endpoint transfer complete, set by Setup().
constinit uint32_t hid_in_mask{0};  // unchanged after set

/// Stamp of the latest HID ack, from the tester's early USB interrupt handler.
///
/// Its only writer is `StampHidAck`.
struct HidIrqAck {
  /// Timer low word when the host ACKed a HID report.
  volatile uint32_t stamp_us{0};
  /// Count of stamped HID acks, to tell if the ISR timestamped an ack.
  volatile uint32_t count{0};
  /// USB frame number when the host ACKed a HID report.
  ///
  /// It's the number from the last start-of-frame (SOF) packet received.
  volatile uint16_t frame{0};
  /// Whether the ISR read `frame` for the latest stamped ack.
  ///
  /// False when it left the frame number to the callback, see `StampHidAck`.
  volatile bool frame_read{false};
};
constinit HidIrqAck irq_ack;

/// Stamp of TinyUSB finishing the latest HID ack processing, from its callback.
///
/// Written in `tud_task()` context, so it trails `irq_ack`.
/// `Type(Key)` waits on `done`, and uses the rest as the fallback
/// if the IRQ didn't stamp the ack.
/// The callback is the only writer of `time_us` and `frame`.
/// `done` is set by the callback and cleared by the typing functions.
struct TinyUsbAck {
  /// Time of the report ack, if `done` is set.
  volatile uint32_t time_us{0};
  // Arduino's micros() fills it, and is 32 bits on these boards.
  static_assert(sizeof(::micros()) == sizeof(uint32_t));
  /// USB frame of the report ack, if `done` is set.
  ///
  /// It can be a frame past the ack's own.
  volatile uint16_t frame{0};
  /// Whether TinyUSB finished a new host-acknowledged report transfer.
  volatile bool done{false};
};
constinit TinyUsbAck tinyusb_ack;

/// HID object.
Adafruit_USBD_HID usb_hid;

//
// === Callbacks and Helpers
//

/// USB ISR: Stamps the host's ACK of a HID report.
///
/// Registered on USBCTRL_IRQ ahead of TinyUSB's handler,
/// which clears the BUFF_STATUS bit; this one only reads it.
/// Kept in RAM so an XIP cache miss doesn't delay the stamp.
void __not_in_flash_func(StampHidAck)() {
  // If it's an HID IN complete, grab the time and increment irq_ack.count.
  // Skipped if TinyUSB's handler ran first.
  if (usb_hw->buf_status & hid_in_mask) {
    // One 32-bit register read, cheaper than time_us_64()'s hi/lo loop.
    irq_ack.stamp_us = timer_hw->timerawl;
    // The ack lands within the 1 ms frame its SOF opened, so the last SOF
    // number the controller latched is the ack's frame.
    //
    // Reading SOF_RD clears the SOF interrupt, which TinyUSB's handler needs
    // for its RP2040-E15 bulk IN workaround. So skip the read when that
    // interrupt is enabled and still pending, and let the callback's read,
    // after TinyUSB has handled the SOF, supply the frame.
    // TinyUSB enables it only while a bulk IN transfer is active, so the
    // skip likely happens only if a CDC send is still active when this runs.
    irq_ack.frame_read = !(usb_hw->ints & USB_INTS_DEV_SOF_BITS);
    if (irq_ack.frame_read) {
      irq_ack.frame = static_cast<uint16_t>(usb_hw->sof_rd & USB_SOF_RD_BITS);
    }
    irq_ack.count = irq_ack.count + 1;  // volatile: this is its only writer
  }
}

/// Returns the HID interface's IN endpoint number, or 0 if there's none.
///
/// Searches the configuration descriptor.
/// Use: Utility for `Setup()`.
uint8_t FindHidInEndpoint() {
  const uint8_t* desc = tud_descriptor_configuration_cb(0);
  const uint8_t* const end =
      desc + tu_le16toh(reinterpret_cast<const tusb_desc_configuration_t*>(desc)
                            ->wTotalLength);

  // Walk the descriptors, taking the first IN endpoint inside a HID interface
  bool in_hid = false;
  for (; desc < end; desc = tu_desc_next(desc)) {
    if (tu_desc_type(desc) == TUSB_DESC_INTERFACE) {
      in_hid = reinterpret_cast<const tusb_desc_interface_t*>(desc)
                   ->bInterfaceClass == TUSB_CLASS_HID;
    } else if (in_hid && tu_desc_type(desc) == TUSB_DESC_ENDPOINT) {
      const uint8_t addr =
          reinterpret_cast<const tusb_desc_endpoint_t*>(desc)->bEndpointAddress;
      if (tu_edpt_dir(addr) == TUSB_DIR_IN) {
        return tu_edpt_number(addr);
      }
    }
  }
  return 0;
}

}  // namespace
}  // namespace typing_latency_tester

//
// === Callback from TinyUSB HID ===
//

extern "C" {
/// Callback sets ack flag. Invoked when sent report is acknowledged by host.
void tud_hid_report_complete_cb(uint8_t /*instance*/, uint8_t const* /*report*/,
                                uint16_t /*len*/) {
  using typing_latency_tester::tinyusb_ack;
  tinyusb_ack.time_us = micros();
  tinyusb_ack.frame = static_cast<uint16_t>(usb_hw->sof_rd & USB_SOF_RD_BITS);
  tinyusb_ack.done = true;
}
}

namespace typing_latency_tester {

//
// === Typing ===
//

std::string_view BoardArduino::Name() const { return kBoardName; }

bool BoardArduino::Setup() {
  // Setup USB HID keyboard
  //
  // Advertise boot protocol support, HID subclass 1, protocol 1.
  // It's a fixed protocol that BIOS, bootloaders, and Embassy's stock
  // host keyboard class (KbdHandler) look for;
  // the project's fake computer uses Embassy.
  // The tester's report protocol is already identical to the boot protocol
  // on the wire.
  // TinyUSB starts and stays in the report protocol unless the host asks it
  // to switch to the boot protocol, with SET_PROTOCOL.
  usb_hid.setBootProtocol(HID_ITF_PROTOCOL_KEYBOARD);
  // Set polling interval
  usb_hid.setPollInterval(kHidPollingIntervalMs);
  // Set tester's report protocol description to match the above boot protocol.
  usb_hid.setReportDescriptor(kHidReportDescriptor,
                              sizeof(kHidReportDescriptor));
  usb_hid.setStringDescriptor("Typing Latency Tester");
  usb_hid.begin();

  // USB re-enumerate: If already enumerated, re-enumerate so HID is added
  if (TinyUSBDevice.mounted()) {
    TinyUSBDevice.detach();
    ::delay(10);
    TinyUSBDevice.attach();
  }

  // Timestamp HID acks in a USB ISR (earlier than waiting on tud_task())
  const uint8_t hid_ep_in = FindHidInEndpoint();
  if (hid_ep_in == 0) {
    Log.errorln("HID IN endpoint not found. Ack times fall back to callback.");
  } else {
    // Save which buf_status bit is the HID IN transfer (two bits/endpoint)
    hid_in_mask = 1U << (2U * hid_ep_in);
    // Register USB ISR
    // At equal order priority, the SDK puts the newest handler at the chain
    // head, so this one runs before TinyUSB's clears the bit.
    // The SDK order is undefined, so AckDelayFromPress checks it.
    irq_add_shared_handler(USBCTRL_IRQ, StampHidAck,
                           PICO_SHARED_IRQ_HANDLER_HIGHEST_ORDER_PRIORITY);
    // Top NVIC priority, so other ISRs don't delay the stamp.
    // The sensor's reads are DMA-timed, so this costs them nothing.
    // The stream's own lap IRQ sits at the lowest priority for the same
    // reason, see adc/stream.cpp.
    irq_set_priority(USBCTRL_IRQ, 0);
  }

  return true;
}

namespace {

/// Logs a prior HID ack which we never cleared.
void log_missed_ack() {
  Log.warningln("The ack flag from a prior HID typing report is still set.");
  Log.warningln(
      "  The buffer keycodes in the prior report were: %d %d %d %d %d %d",
      keycode[0], keycode[1], keycode[2], keycode[3], keycode[4], keycode[5]);
}

/// Delay from press queue time to the latest ack, ideally the USB IRQ stamp.
///
/// Falls back to the callback's stamp if the IRQ didn't stamp this ack.
impl::SpanUs AckDelayFromPress(uint32_t acks_before, uint32_t press_us_low) {
  // The stamps are 32-bit, so the delta is done modulo 2^32 against the low
  // half of press_us.
  // Safe as the ack lands microseconds after the press.
  uint32_t ack_us = irq_ack.stamp_us;
  if (irq_ack.count == acks_before) {
    Log.warningln("HID ack had no USB IRQ stamp. Using the callback's time.");
    ack_us = tinyusb_ack.time_us;
  }
  return impl::SpanUs{ack_us - press_us_low};
}

/// USB frame number of the latest ack, ideally the USB IRQ stamp.
///
/// Falls back to the callback's frame if the IRQ didn't stamp this ack,
/// or stamped it but left the frame unread.
/// AckDelayFromPress logs the first case, so this one stays quiet.
uint16_t AckFrame(uint32_t acks_before) {
  if (irq_ack.count == acks_before || !irq_ack.frame_read) {
    return tinyusb_ack.frame;
  }
  return irq_ack.frame;
}

/// Press and release key for char, waiting for ack of each.
///
/// Maps ASCII to its keycode and sends it, if the mapping is an allowed key.
void TypeFromAscii(char ascii) {
  // Early return past 7-bit ASCII
  if (uint8_t{ascii} >= 0x80) return;

  // Map ASCII to keycode and a possible left shift,
  // so we can screen the keycode before any USB work.
  const uint8_t code = kAsciiToHid[uint8_t{ascii}][1];
  const uint8_t modifier =
      (kAsciiToHid[uint8_t{ascii}][0] ? KEYBOARD_MODIFIER_LEFTSHIFT : 0);

  // Safety guard: the tester only types allowed keys.
  // If the mapped keycode isn't one of them, drop it and log.
  // Bail before the handshake, which would hang on an ack we never trigger.
  if (!key::IsAllowed(Key{.modifier = modifier, .keycode = code})) {
    Log.errorln("BLOCKED type of 0x%02X: keycode %d isn't an allowed key.",
                uint8_t{ascii}, code);
    return;
  }

  // Log if we missed clearing a prior typing ack, and clear flag
  if (tinyusb_ack.done) {
    log_missed_ack();
    Log.warningln("Clearing flag and proceeding with trying '%c'.", ascii);
    tinyusb_ack.done = false;
  }

  // Set keycode
  memset(keycode, 0, sizeof(keycode));
  keycode[0] = code;

  // Press
  // Should be redundant with tinyusb_ack.done, once started.
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardReport(kHidReportId, modifier, keycode);

  // Wait for ack, then clear flag
  while (!tinyusb_ack.done) {
    TinyUSBDevice.task();
  }
  tinyusb_ack.done = false;

  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardRelease(0);

  // Wait for ack, then clear flag
  while (!tinyusb_ack.done) {
    TinyUSBDevice.task();
  }
  tinyusb_ack.done = false;
}
}  // namespace

size_t BoardArduino::Type(char character) {
  TypeFromAscii(character);
  return 1;
}

size_t BoardArduino::Type(std::string_view characters) {
  for (const char character : characters) {
    TypeFromAscii(character);
  }
  return characters.size();
}

size_t BoardArduino::FormatAndType(int32_t val) {
  std::array<char, 11> buf;  // sign and the 10 digits of -2^31
  // The only failure is a short buffer, which the size above rules out.
  auto result = std::to_chars(buf.data(), buf.data() + buf.size(), val);
  return Type(std::string_view{buf.data(), result.ptr});
}

size_t BoardArduino::FormatFloatAndType(float val) {
  std::array<char, 24> buf;
  auto result = std::to_chars(buf.data(), buf.data() + buf.size(), val,
                              std::chars_format::fixed);
  // If conversion failed, log and type an error message
  if (result.ec != std::errc()) {
    Log.warningln("Float conversion error for value: %f", val);
    return Type(R"("float formatting error")");
  }
  // The text ends where `to_chars` stopped, so no terminator marks it.
  return Type(std::string_view{buf.data(), result.ptr});
}

HidTimes BoardArduino::Type(const Key& key) {
  // Store queue and ack times for press and release
  HidTimes times;

  // Safety guard: the tester only types allowed key modifier combinations.
  // If the key isn't one of them, drop it and log.
  // Return empty times.
  // Bail before the handshake, which would hang on an ack we never trigger.
  if (!key::IsAllowed(key)) {
    Log.errorln(
        "BLOCKED key: modifier 0x%02X keycode %d "
        "isn't an allowed key and modifier.",
        key.modifier, key.keycode);
    return times;
  }

  // Log if we missed clearing a prior typing ack, and clear flag
  if (tinyusb_ack.done) {
    log_missed_ack();
    Log.warningln("Clearing flag and proceeding with trying key %d.",
                  key.keycode);
    tinyusb_ack.done = false;
  }

  // Set keycode
  memset(keycode, 0, sizeof(keycode));
  keycode[0] = key.keycode;

  // HID should be ready because we passed tinyusb_ack.done check.
  // But wait if it is not.
  bool press_pre_waited = false;
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
    if (!press_pre_waited) {
      Log.warningln("USB HID not ready to send key %d. Waiting...",
                    key.keycode);
      press_pre_waited = true;
    }
  }

  // Press: Queue the press report and save queue time
  const uint32_t press_acks_before = irq_ack.count;
  times.press_us = micros();
  usb_hid.keyboardReport(kHidReportId, key.modifier, keycode);
  const auto press_us_low = static_cast<uint32_t>(times.press_us.count());

  // Wait for TinyUSB to finish the transfer, then take the IRQ's ack stamp
  while (!tinyusb_ack.done) {
    TinyUSBDevice.task();
  }
  times.press_ack_delay_us = AckDelayFromPress(press_acks_before, press_us_low);
  times.press_ack_frame = AckFrame(press_acks_before);
  tinyusb_ack.done = false;

  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  const uint32_t release_acks_before = irq_ack.count;
  // The same 32-bit modular delta as the acks, against the press's low half
  times.release_delay_us =
      impl::SpanUs{static_cast<uint32_t>(micros().count()) - press_us_low};
  usb_hid.keyboardRelease(0);

  // Wait for TinyUSB to finish the transfer, then take the IRQ's ack stamp
  while (!tinyusb_ack.done) {
    TinyUSBDevice.task();
  }
  times.release_ack_delay_us =
      AckDelayFromPress(release_acks_before, press_us_low);
  tinyusb_ack.done = false;

  return times;
}

size_t BoardArduino::Type(const KeySeq& keys) {
  // Type each key
  for (auto k : keys) {
    std::ignore = Type(k);
  }
  return keys.size();
}

//
// === Sensor stream and Timing ===
//

/// How long `CopyReads` waits for a read before calling the stream stalled.
///
/// Counted from the read's time.
/// The stream's own slack is its FIFO's 16 μs.
constexpr impl::SpanUs kStreamStallWait{1'000};

// The PAL promises the stream's rate
static_assert(adc::stream::kReadPeriod == kReadPeriod,
              "The ADC stream's read period must be the PAL's.");

std::expected<impl::Microseconds, ReadsError> BoardArduino::CopyReads(
    impl::Microseconds at, std::span<uint16_t> out) {
  namespace stream = adc::stream;
  if (!stream::Started()) {
    return std::unexpected(ReadsError::kStalled);
  }
  const stream::Index first = stream::IndexAt(at);
  if (out.empty()) {
    return stream::TimeOf(first);
  }

  // Wait for the last read to land: by the clock first, spinning rather
  // than `sleep_us`, whose alarm path is a suspect in a 16 ms stall seen
  // once on a Tiny 2040; then on the index, bounded so a stalled stream
  // is an error, not a hang.
  const stream::Index last = first + out.size() - 1;
  const impl::Microseconds last_at = stream::TimeOf(last);
  while (micros() < last_at) {
  }
  const impl::Microseconds give_up = last_at + kStreamStallWait;
  while (stream::Newest() < last) {
    if (micros() > give_up) {
      return std::unexpected(ReadsError::kStalled);
    }
  }

  // All of `out` has landed, so a short copy can't happen; a lap can
  if (!stream::Copy(first, out)) {
    return std::unexpected(ReadsError::kLapped);
  }
  // A lost read shifted every later index against time: re-base and say so
  if (stream::Overflowed()) {
    stream::Repair();
    return std::unexpected(ReadsError::kOverflowed);
  }
  return stream::TimeOf(first);
}

impl::Microseconds BoardArduino::micros() const {
  // 64-bit hardware counter (low 32 bits are Arduino's wrapping ::micros()).
  return impl::Microseconds(time_us_64());
}
impl::Milliseconds BoardArduino::millis() const {
  // Recompute from the 64-bit base so ms is wrap-free too, rather than the
  // 32-bit Arduino ::millis() that wraps at ~49 days.
  return impl::Milliseconds(time_us_64() / 1'000);
}
void BoardArduino::delayMicroseconds(impl::SpanUs us) {
  // sleep_us takes uint64_t, so the span's count widens into it.
  sleep_us(us.count());
}
void BoardArduino::delay(impl::SpanMs ms) { ::delay(ms.count()); }

}  // namespace typing_latency_tester
