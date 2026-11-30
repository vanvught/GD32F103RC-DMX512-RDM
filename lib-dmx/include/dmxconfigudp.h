/**
 * @file dmxconfigudp.h
 *
 */
/* Copyright (C) 2021-2026 by Arjan van Vught mailto:info@gd32-dmx.org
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

#ifndef DMXCONFIGUDP_H_
#define DMXCONFIGUDP_H_

#include <cstdint>
#include <cstring>
#include <cassert>

#include "common/utils/utils_string.h"
#include "dmxconst.h"
#include "network_udp.h"
#include "dmx.h" // IWYU pragma: keep
#include "firmware/debug/debug_debug.h"

class DmxConfigUdp {
    static constexpr uint32_t kMinSize = 10;   ///< Minimum valid size for a UDP packet.
    static constexpr uint32_t kMaxSize = 16;   ///< Maximum valid size for a UDP packet.
    static constexpr uint16_t kUdpPort = 5120; ///< UDP port used for receiving DMX configuration messages.

    static constexpr const char kCmdBreak[] = "break#";
    static constexpr uint32_t kCmdBreakLength = sizeof(kCmdBreak) - 1U; // Exclude null terminator

    static constexpr const char kCmdMab[] = "mab#";
    static constexpr uint32_t kCmdMabLength = sizeof(kCmdMab) - 1U;

    static constexpr const char kCmdRefresh[] = "refresh#";
    static constexpr uint32_t kCmdRefreshLength = sizeof(kCmdRefresh) - 1U;

    static constexpr const char kCmdSlots[] = "slots#";
    static constexpr uint32_t kCmdSlotsLength = sizeof(kCmdSlots) - 1U;

    template <class T>
    static constexpr bool Validate(const T& n, const T& min, const T& max) {
        return (n >= min) && (n <= max);
    }

   public:
    DmxConfigUdp() {
        DEBUG_ENTRY();

        assert(s_this == nullptr);
        s_this = this;

        assert(handle_ == -1);
        handle_ = network::udp::Begin(kUdpPort, DmxConfigUdp::StaticCallbackFunction);

        DEBUG_EXIT();
    }

    ~DmxConfigUdp() {
        DEBUG_ENTRY();

        assert(handle_ != -1);
        network::udp::End(kUdpPort);
        handle_ = -1;

        s_this = nullptr;

        DEBUG_EXIT();
    }

    void Input(const uint8_t* buffer, uint32_t size, [[maybe_unused]] uint32_t from_ip, [[maybe_unused]] uint16_t from_port) {
        DEBUG_ENTRY();

        if (!Validate(size, kMinSize, kMaxSize)) {
            DEBUG_EXIT();
            return;
        }

        if (memcmp("dmx!", buffer, 4) != 0) {
            DEBUG_EXIT();
            return;
        }

        if (buffer[size - 1] == '\n') {
            size--;
        }

        DEBUG_PRINTF("size=%u", size);

        struct CommandHandler {
            const char* command;
            const uint32_t kCommandLength;
            void (DmxConfigUdp::*handler)(const uint8_t*, uint32_t);
        };

        constexpr CommandHandler kCommandHandlers[] = {{.command = kCmdBreak, .kCommandLength = kCmdBreakLength, .handler = &DmxConfigUdp::HandleBreak},
                                                       {.command = kCmdMab, .kCommandLength = kCmdMabLength, .handler = &DmxConfigUdp::HandleMab},
                                                       {.command = kCmdRefresh, .kCommandLength = kCmdRefreshLength, .handler = &DmxConfigUdp::HandleRefresh},
                                                       {.command = kCmdSlots, .kCommandLength = kCmdSlotsLength, .handler = &DmxConfigUdp::HandleSlots}};

        for (const auto& handler : kCommandHandlers) {
            if (memcmp(handler.command, &buffer[4], handler.kCommandLength) == 0) {
                (this->*handler.handler)(buffer, size);

                DEBUG_EXIT();
                return;
            }
        }

        DEBUG_EXIT();
    }

   private:
    void HandleBreak(const uint8_t* buffer, uint32_t size) {
        static constexpr auto kOffset = kCmdBreakLength + 4;
        const auto kBreakTime = common::Atoi({reinterpret_cast<const char*>(&buffer[kOffset]), size - kOffset});
        if (kBreakTime >= dmx::transmit::kBreakTimeMin) {
            Dmx::Get()->SetTransmitBreakTime(kBreakTime);
            DEBUG_PRINTF("kBreakTime=%u", kBreakTime);
        }
    }

    void HandleMab(const uint8_t* buffer, uint32_t size) {
        static constexpr auto kOffset = kCmdMabLength + 4;
        const uint32_t kMabTime = common::Atoi({reinterpret_cast<const char*>(&buffer[kOffset]), size - kOffset});
        if (Validate(kMabTime, dmx::transmit::kMabTimeMin, dmx::transmit::kMabTimeMax)) {
            Dmx::Get()->SetTransmitMabTime(kMabTime);
            DEBUG_PRINTF("kMabTime=%u", kMabTime);
        }
    }

    void HandleRefresh(const uint8_t* buffer, uint32_t size) {
        static constexpr auto kOffset = kCmdRefreshLength + 4;
        const auto kRefreshRate = common::Atoi({reinterpret_cast<const char*>(&buffer[kOffset]), size - kOffset});
        const auto kPeriodTime = (kRefreshRate != 0) ? 1000000U / kRefreshRate : 0;
        Dmx::Get()->SetTransmitPeriodTime(kPeriodTime);
        DEBUG_PRINTF("kPeriodTime=%u", kPeriodTime);
    }

    void HandleSlots(const uint8_t* buffer, uint32_t size) {
        static constexpr auto kOffset = kCmdSlotsLength + 4;
        const uint32_t kSlots = common::Atoi({reinterpret_cast<const char*>(&buffer[kOffset]), size - kOffset});
        if (Validate(kSlots, dmx::kChannelsMin, dmx::kChannelsMax)) {
            Dmx::Get()->SetTransmitSlots(static_cast<uint16_t>(kSlots));
            DEBUG_PRINTF("kSlots=%u", kSlots);
        }
    }

    void static StaticCallbackFunction(const uint8_t* buffer, uint32_t size, uint32_t from_ip, uint16_t from_port) { s_this->Input(buffer, size, from_ip, from_port); }

    int32_t handle_{-1};
    static inline DmxConfigUdp* s_this;
};

#endif // DMXCONFIGUDP_H_
