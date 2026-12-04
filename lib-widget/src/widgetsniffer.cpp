/**
 * @file widgetsniffer.cpp
 */
/* Copyright (C) 2015-2026 by Arjan van Vught mailto:info@gd32-dmx.org
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include <cstdint>
#include <algorithm>
#include <span>

#include "widget.h"
#include "timing.h"
#include "dmx.h" // IWYU pragma: keep// IWYU pragma: keep
#include "rdm.h"
#include "rdm_e120.h"
#include "usb/usb.h"
#ifndef NO_HDMI_OUTPUT
#include "widgetmonitor.h"
#endif // NO_HDMI_OUTPUT

#define SNIFFER_PACKET 0x81     ///< Label
#define SNIFFER_PACKET_SIZE 200 ///< Packet size
#define CONTROL_MASK 0x00       ///< If the high bit is set, this is a data byte, otherwise it's a control byte
#define DATA_MASK 0x80          ///< If the high bit is set, this is a data byte, otherwise it's a control byte

void Widget::UsbSendPackage(std::span<const uint8_t> data) {
    constexpr auto kDataPerPacket = SNIFFER_PACKET_SIZE / 2U;

    for (;;) {
        const auto kLength = std::min(data.size(), static_cast<size_t>(kDataPerPacket));

        SendHeader(SNIFFER_PACKET, SNIFFER_PACKET_SIZE);

        for (const auto kByte : data.first(kLength)) {
            usb::SendByte(DATA_MASK);
            usb::SendByte(kByte);
        }

        for (auto i = kLength; i < kDataPerPacket; ++i) {
            usb::SendByte(CONTROL_MASK);
            usb::SendByte(0x02);
        }

        SendFooter();

        if (kLength < kDataPerPacket) {
            break;
        }

        data = data.subspan(kLength);
    }
}

bool Widget::UsbCanSend() {
    const auto kMicros = timing::Micros();

    while (!usb::CanWrite() && (timing::Micros() - kMicros < 1000)) {
    }

    if (!usb::CanWrite()) {
#ifndef NO_HDMI_OUTPUT
        WidgetMonitor::Line(widgetmonitor::MonitorLine::kInfo, "Failed -> Cannot send to host!");
#endif // NO_HDMI_OUTPUT
        puts("Cannot send to host!");
        return false; // NOLINT
    }

    return true;
}

// This function is called from Run
void Widget::SnifferDmx() {
    if ((GetMode() != widget::Mode::kRdmSniffer) || !UsbCanSend()) {
        return;
    }

    const auto* dmx_data_changed = Dmx::GetDmxChanged(0);

    if (dmx_data_changed == nullptr) {
        return;
    }

    const auto* dmx_statistics = reinterpret_cast<const struct Data*>(dmx_data_changed);
    const auto kDataLength = dmx_statistics->statistics.slots_in_packet + 1;

#ifndef NO_HDMI_OUTPUT
    WidgetMonitor::Line(widgetmonitor::MonitorLine::kInfo, "Send DMX data to HOST -> %d", kDataLength);
#endif // NO_HDMI_OUTPUT
    UsbSendPackage({dmx_data_changed, static_cast<size_t>(kDataLength)});
}

// This function is called from Run
void Widget::SnifferRdm() {
    if ((GetMode() != widget::Mode::kRdmSniffer) || !UsbCanSend()) {
        return;
    }

    const auto kRdmReceived = Rdm::Receive(0);

    if (kRdmReceived.data.empty()) {
        return;
    }

#ifndef NO_HDMI_OUTPUT
    WidgetMonitor::Line(widgetmonitor::MonitorLine::kInfo, "Send RDM data to HOST");
#endif // NO_HDMI_OUTPUT

    UsbSendPackage(kRdmReceived.data);
}

void Widget::SnifferFillTransmitBuffer() {
    if (!UsbCanSend()) {
        return;
    }

    int count = 256;

    while (count-- > 0) {
        if (!UsbCanSend()) {
            return;
        }
        usb::SendByte(0);
    }
}
