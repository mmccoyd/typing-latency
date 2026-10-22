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

#include "adc/stream.h"
#include "config.h"

///
/// === Typing shared data ===
///

namespace {
/// HID object
Adafruit_USBD_HID usb_hid;

/// HID report descriptor, which might vary in length
// NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
uint8_t constexpr desc_hid_report[] = {TUD_HID_REPORT_DESC_KEYBOARD()};

/// HID report ID, for Tiny USB API.
uint8_t constexpr report_id = 0;

/// Conversion table from ASCII to HID keycode and modifier
std::array<std::array<uint8_t, 2>, 128> constexpr conv_table = {
    {HID_ASCII_TO_KEYCODE}};

/// C buffer for TinyUSB HID to read from
// NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
uint8_t keycode[6] = {0};

/// Callback flag that TinyUSB finished the host-acknowledged report transfer.
/// Used by Type(Key)
volatile bool tinyusb_report_ack{false};

/// Callback time of the report ack, if tinyusb_report_ack is set.
/// Taken in tud_task() context, so it trails the USB IRQ stamp.
/// Used by Type(Key), as the fallback if the IRQ didn't stamp an ack.
volatile unsigned long tinyusb_report_ack_time_us{0};

/// Callback USB frame number of the report ack, if tinyusb_report_ack is set.
/// Taken in tud_task() context, so it can be a frame past the ack's own.
/// Used by Type(Key), as the fallback if the IRQ didn't read the frame.
volatile uint16_t tinyusb_report_ack_frame{0};

/// BUFF_STATUS bit for HID IN endpoint transfer complete, set by Setup()
uint32_t hid_in_mask{0};  // unchanged after set

/// Timer low word when the host ACKed a HID report, stamped in USBCTRL_IRQ.
volatile uint32_t hid_ack_stamp_us{0};

/// USB frame number when the host ACKed a HID report, stamped in USBCTRL_IRQ.
/// It's the number from the last start-of-frame (SOF) packet received.
volatile uint16_t hid_ack_frame{0};

/// Whether the ISR read hid_ack_frame for the latest stamped ack.
/// False when it left the frame number to the callback, see StampHidAck.
volatile bool hid_ack_frame_read{false};

/// Count of stamped HID acks, to tell if our ISR timestamped the ack
volatile uint32_t hid_ack_count{0};

/// How long past a read's time `CopyReads` waits for it before calling the
/// stream stalled. The stream's own slack is its FIFO's 16 µs.
constexpr typing_latency_tester::impl::Microseconds kStreamStallWait{1'000};

/// USB ISR: Stamp the host's ACK of a HID report
///
/// Registered on USBCTRL_IRQ ahead of TinyUSB's handler,
/// which clears the BUFF_STATUS bit; this one only reads it.
/// Kept in RAM so an XIP cache miss doesn't delay the stamp.
void __not_in_flash_func(StampHidAck)() {
  // If it's an HID IN complete, grab the time and increment hid_ack_count.
  // Skipped if TinyUSB's handler ran first.
  if (usb_hw->buf_status & hid_in_mask) {
    // One 32-bit register read, cheaper than time_us_64()'s hi/lo loop.
    hid_ack_stamp_us = timer_hw->timerawl;
    // The ack lands within the 1 ms frame its SOF opened, so the last SOF
    // number the controller latched is the ack's frame.
    //
    // Reading SOF_RD clears the SOF interrupt, which TinyUSB's handler needs
    // for its RP2040-E15 bulk IN workaround. So skip the read when that
    // interrupt is enabled and still pending, and let the callback's read,
    // after TinyUSB has handled the SOF, supply the frame.
    // TinyUSB enables it only while a bulk IN transfer is active, so the
    // skip likely happens only if a CDC send is still active when this runs.
    hid_ack_frame_read = !(usb_hw->ints & USB_INTS_DEV_SOF_BITS);
    if (hid_ack_frame_read) {
      hid_ack_frame = static_cast<uint16_t>(usb_hw->sof_rd & USB_SOF_RD_BITS);
    }
    hid_ack_count++;
  }
}

/// Return the HID interface's IN endpoint number in the configuration
/// descriptor, or 0 if there's none.
/// Use: Utility for Setup()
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

///
/// === Callback from TinyUSB HID ===
///

extern "C" {
/// Callback sets ack flag. Invoked when sent report is acknowledged by host.
void tud_hid_report_complete_cb(uint8_t, uint8_t const*, uint16_t) {
  tinyusb_report_ack_time_us = micros();
  tinyusb_report_ack_frame =
      static_cast<uint16_t>(usb_hw->sof_rd & USB_SOF_RD_BITS);
  tinyusb_report_ack = true;
}
}

namespace typing_latency_tester {

//
// === Typing ===
//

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
  // 1 KHz polling interval
  usb_hid.setPollInterval(1);
  // Set tester's report protocol description to match the above boot protocol.
  usb_hid.setReportDescriptor(desc_hid_report, sizeof(desc_hid_report));
  usb_hid.setStringDescriptor("Typing latency tester");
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
    // Shouldn't affect brightness measures, done in the main loop, not an ISR.
    irq_set_priority(USBCTRL_IRQ, 0);
  }

  return true;
}

namespace {

/// Log a prior HID ack which we never cleared
void log_missed_ack() {
  Log.warningln("The ack flag from a prior HID typing report is still set.");
  Log.warningln(
      "  The buffer keycodes in the prior report were: %d %d %d %d %d %d",
      keycode[0], keycode[1], keycode[2], keycode[3], keycode[4], keycode[5]);
}

/// Delay from press queue time to the latest ack, ideally the USB IRQ stamp.
///
/// Falls back to the callback's stamp if the IRQ didn't stamp this ack.
impl::Microseconds AckDelayFromPress(uint32_t acks_before,
                                     uint32_t press_us_low) {
  // The stamps are 32-bit, so the delta is done modulo 2^32 against the low
  // half of press_us.
  // Safe as the ack lands microseconds after the press.
  uint32_t ack_us = hid_ack_stamp_us;
  if (hid_ack_count == acks_before) {
    Log.warningln("HID ack had no USB IRQ stamp. Using the callback's time.");
    ack_us = static_cast<uint32_t>(tinyusb_report_ack_time_us);
  }
  return impl::Microseconds(ack_us - press_us_low);
}

/// USB frame number of the latest ack, ideally the USB IRQ stamp.
///
/// Falls back to the callback's frame if the IRQ didn't stamp this ack,
/// or stamped it but left the frame unread.
/// AckDelayFromPress logs the first case, so this one stays quiet.
uint16_t AckFrame(uint32_t acks_before) {
  if (hid_ack_count == acks_before || !hid_ack_frame_read) {
    return tinyusb_report_ack_frame;
  }
  return hid_ack_frame;
}

/// Press and release key for char, waiting for ack of each.
///
/// Maps ASCII to its keycode and sends it, unless the mapping is a blocked
/// key (enter or tab, for example from '\n' or '\t'), which is dropped.
void TypeFromAscii(char ascii) {
  // Map ASCII to keycode up front, so we can screen it before any USB work.
  const uint8_t code = conv_table[uint8_t{ascii}][1];

  // Safety guard: the tester never presses enter or tab.
  // If the char maps to one (for example '\n' -> enter, '\t' -> tab),
  // drop it and log. Bail before the handshake below, which would otherwise
  // wait forever on an ack for a report we never send.
  if (key::IsBlocked(code)) {
    Log.errorln("BLOCKED type of 0x%02X: keycode %d is enter or tab.",
                uint8_t{ascii}, code);
    return;
  }

  // Log if we missed clearing a prior typing ack, and clear flag
  if (tinyusb_report_ack) {
    log_missed_ack();
    Log.warningln("Clearing flag and proceeding with trying '%c'.", ascii);
    tinyusb_report_ack = false;
  }

  // Set keycode and modifier
  memset(keycode, 0, sizeof(keycode));
  keycode[0] = code;
  const uint8_t modifier =
      (conv_table[uint8_t{ascii}][0] ? KEYBOARD_MODIFIER_LEFTSHIFT : 0);

  // Press
  // Should be redundant with tinyusb_report_ack, once started.
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardReport(report_id, modifier, keycode);

  // Wait for ack, then clear flag
  while (!tinyusb_report_ack) {
    TinyUSBDevice.task();
  }
  tinyusb_report_ack = false;

  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardRelease(0);

  // Wait for ack, then clear flag
  while (!tinyusb_report_ack) {
    TinyUSBDevice.task();
  }
  tinyusb_report_ack = false;
}
}  // namespace

size_t BoardArduino::Type(char character) {
  TypeFromAscii(character);
  return 1;
}

size_t BoardArduino::Type(const char* characters) {
  const char* ptr = characters;
  for (; *ptr != '\0'; ++ptr) {
    TypeFromAscii(*ptr);
  }
  return ptr - characters;
}

size_t BoardArduino::FormatAndType(int32_t val) {
  std::array<char, 15> buf;  // sign, 10 digits, 3 commas, and null terminator
  snprintf(buf.data(), buf.size(), "%d", static_cast<int>(val));
  return Type(buf.data());
}

size_t BoardArduino::FormatFloatAndType(float val) {
  std::array<char, 25> buf{0};
  auto result = std::to_chars(buf.data(), buf.data() + buf.size() - 1, val,
                              std::chars_format::fixed);
  // If conversion failed, log and type an error message
  if (result.ec != std::errc()) {
    Log.warningln("Float conversion error for value: %f", val);
    return Type(R"("float formatting error")");
  }
  return Type(buf.data());
}

HidTimes BoardArduino::Type(const Key& key) {
  // Store queue and ack times for press and release
  HidTimes times;

  // Safety guard: the tester never presses enter or tab.
  // Skip a blocked key and return empty times.
  // Bail before the handshake, which would hang on an ack we never trigger.
  if (key::IsBlocked(key.keycode)) {
    Log.errorln("BLOCKED key: keycode %d is enter or tab.", key.keycode);
    return times;
  }

  // Log if we missed clearing a prior typing ack, and clear flag
  if (tinyusb_report_ack) {
    log_missed_ack();
    Log.warningln("Clearing flag and proceeding with trying key %d.",
                  key.keycode);
    tinyusb_report_ack = false;
  }

  // Set keycode
  memset(keycode, 0, sizeof(keycode));
  keycode[0] = key.keycode;

  // HID should be ready because we passed tinyusb_report_ack check.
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

  // Press
  const uint32_t press_acks_before = hid_ack_count;
  times.press_us = micros();
  const auto press_us_low = static_cast<uint32_t>(times.press_us.count());
  usb_hid.keyboardReport(report_id, key.modifier, keycode);

  // Wait for TinyUSB to finish the transfer, then take the IRQ's ack stamp
  while (!tinyusb_report_ack) {
    TinyUSBDevice.task();
  }
  times.press_ack_delay_us = AckDelayFromPress(press_acks_before, press_us_low);
  times.press_ack_frame = AckFrame(press_acks_before);
  tinyusb_report_ack = false;

  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  const uint32_t release_acks_before = hid_ack_count;
  times.release_delay_us = micros() - times.press_us;
  usb_hid.keyboardRelease(0);

  // Wait for TinyUSB to finish the transfer, then take the IRQ's ack stamp
  while (!tinyusb_report_ack) {
    TinyUSBDevice.task();
  }
  times.release_ack_delay_us =
      AckDelayFromPress(release_acks_before, press_us_low);
  tinyusb_report_ack = false;

  return times;
}

size_t BoardArduino::Type(const KeySeq& keys) {
  // Type each key
  for (auto k : keys) {
    Type(k);
  }
  return keys.size();
}

///
/// === Brightness and Timing ===
///

Brightness BoardArduino::Read() const {
  // Once the stream owns the ADC, analogRead()'s wait on READY never ends
  // under free-running conversions.
  // So serve the stream's newest read, masked of ERR and at analogRead()'s
  // 10-bit scale, until phase 4 moves sampling onto the stream.
  // Before the stream starts, the hardware metrics read the pin directly.
  if (adc::stream::Started()) {
    return Brightness{(adc::stream::Latest() & 0x0fff) >> 2};
  }
  return Brightness{analogRead(pin_)};
}

// The PAL promises the stream's rate
static_assert(adc::stream::kReadPeriod == kReadPeriod,
              "The ADC stream's read period must be the PAL's.");

tl::expected<impl::Microseconds, ReadsError> BoardArduino::CopyReads(
    impl::Microseconds at, size_t count, uint16_t* out) {
  namespace stream = adc::stream;
  if (!stream::Started()) {
    return tl::unexpected(ReadsError::kStalled);
  }
  const stream::Index first = stream::IndexAt(at);
  if (count == 0) {
    return stream::TimeOf(first);
  }

  // Wait for the last read to land: by the clock first, spinning rather
  // than `sleep_us`, whose alarm path is a suspect in a 16 ms stall seen
  // once on a Tiny 2040; then on the index, bounded so a stalled stream
  // is an error, not a hang.
  const stream::Index last = first + count - 1;
  const impl::Microseconds last_at = stream::TimeOf(last);
  while (micros() < last_at) {
  }
  const impl::Microseconds give_up = last_at + kStreamStallWait;
  while (stream::Newest() < last) {
    if (micros() > give_up) {
      return tl::unexpected(ReadsError::kStalled);
    }
  }

  // All `count` have landed, so a short copy can't happen; a lap can
  if (!stream::Copy(first, count, out)) {
    return tl::unexpected(ReadsError::kLapped);
  }
  // A lost read shifted every later index against time: re-base and say so
  if (stream::Overflowed()) {
    stream::Repair();
    return tl::unexpected(ReadsError::kOverflowed);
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
void BoardArduino::delayMicroseconds(impl::Microseconds us) {
  // sleep_us takes uint64_t natively, so no narrowing of the 64-bit count.
  sleep_us(us.count());
}
void BoardArduino::delay(impl::Milliseconds ms) { ::delay(ms.count()); }

void BoardArduino::DelayRandomMicros(impl::Microseconds max) {
  // A hardware ring-oscillator RNG gives a fresh value each run. jitter is a
  // small sub-interval decorrelation delay and hwrand32() is 32-bit, so keep
  // the span and jitter 32-bit.
  const uint32_t span = static_cast<uint32_t>(max.count());
  const uint32_t jitter = (span == 0) ? 0 : rp2040.hwrand32() % span;
  sleep_us(jitter);
}

}  // namespace typing_latency_tester
