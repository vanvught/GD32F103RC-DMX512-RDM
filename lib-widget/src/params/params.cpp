/**
 * @file params.cpp
 */
/* Copyright (C) 2019-2026 by Arjan van Vught mailto:info@gd32-dmx.org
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
#include <cstdio>
#include <cassert>

#include "widgetparams.h"
#include "configurationstore.h"
#include "widgetparamsconst.h"
#include "widgetconfiguration.h"
#include "params/readconfigfile.h"
#include "params/sscan.h"
#include "configstore.h"
#include "../debug.h"

struct WidgetParamsMask {
    static constexpr uint32_t kBreakTime = (1U << 0);
    static constexpr uint32_t kMabTime = (1U << 1);
    static constexpr uint32_t kRefreshRate = (1U << 2);
    static constexpr uint32_t kMode = (1U << 3);
    static constexpr uint32_t kThrottle = (1U << 4);
};

#ifndef DISABLE_FS
static void Update(const common::store::Widget* store) {
    ConfigStore::Instance().Store(store, &ConfigurationStore::widget);
}
#endif // DISABLE_FS

static void Copy(struct ::common::store::Widget* store) {
    ConfigStore::Instance().Copy(store, &ConfigurationStore::widget);
}

WidgetParams::WidgetParams() {
    store_widget_.break_time = kWidgetDefaultBreakTime;
    store_widget_.mab_time = kWidgetDefaultMabTime;
    store_widget_.refresh_rate = kWidgetDefaultRefreshRate;

#ifdef WIDGET_CONFIG_MODE
    static constexpr auto kWidgetMode = static_cast<widget::Mode>(WIDGET_CONFIG_MODE);

    static_assert((kWidgetMode == widget::Mode::kDmxRdm) || //
                  (kWidgetMode == widget::Mode::kDmx) ||    //
                  (kWidgetMode == widget::Mode::kRdm) ||    //
                  (kWidgetMode == widget::Mode::kRdmSniffer));

    store_widget_.mode = static_cast<uint8_t>(kWidgetMode);
#else
    store_widget_.mode = static_cast<uint8_t>(widget::Mode::kDmxRdm);
#endif // WIDGET_CONFIG_MODE
    store_widget_.throttle = 0;
}

void WidgetParams::Load() {
    DEBUG_ENTRY();

    ReadConfigFile configfile(WidgetParams::StaticCallbackFunction, this);

#ifdef WIDGET_HAVE_FLASHROM
#ifndef DISABLE_FS
    if (configfile.Read(WidgetParamsConst::kFileName)) {
        Update(&store_widget_);
    } else
#endif // DISABLE_FS
        Copy(&store_widget_);
#else
    configfile.Read(WidgetParamsConst::kFileName);
#endif // WIDGET_HAVE_FLASHROM

    Dump();

    DEBUG_EXIT();
}

void WidgetParams::CallbackFunction(const char* line) {
    assert(line != nullptr);

    uint8_t value8;

    if (Sscan::Uint8(line, WidgetParamsConst::kDmxusbproBreakTime, value8) == Sscan::OK) {
        if ((value8 >= kWidgetMinBreakTime) && (value8 <= kWidgetMaxBreakTime)) {
            store_widget_.break_time = value8;
            store_widget_.set_list |= WidgetParamsMask::kBreakTime;
            return;
        }
    }

    if (Sscan::Uint8(line, WidgetParamsConst::kDmxusbproMabTime, value8) == Sscan::OK) {
        if ((value8 >= kWidgetMinMabTime) && (value8 <= kWidgetMaxMabTime)) {
            store_widget_.mab_time = value8;
            store_widget_.set_list |= WidgetParamsMask::kMabTime;
            return;
        }
    }

    if (Sscan::Uint8(line, WidgetParamsConst::kDmxusbproRefreshRate, value8) == Sscan::OK) {
        store_widget_.refresh_rate = value8;
        store_widget_.set_list |= WidgetParamsMask::kRefreshRate;
        return;
    }

    if (Sscan::Uint8(line, WidgetParamsConst::kWidgetMode, value8) == Sscan::OK) {
        if (value8 <= static_cast<uint8_t>(widget::Mode::kRdmSniffer)) {
            store_widget_.mode = value8;
            store_widget_.set_list |= WidgetParamsMask::kMode;
            return;
        }
    }

    if (Sscan::Uint8(line, WidgetParamsConst::kDmxSendToHostThrottle, value8) == Sscan::OK) {
        store_widget_.throttle = value8;
        store_widget_.set_list |= WidgetParamsMask::kThrottle;
        return;
    }
}

void WidgetParams::Set() {
    if (IsMaskSet(WidgetParamsMask::kRefreshRate)) {
        WidgetConfiguration::SetRefreshRate(store_widget_.refresh_rate);
    }

    if (IsMaskSet(WidgetParamsMask::kBreakTime)) {
        WidgetConfiguration::SetBreakTime(store_widget_.break_time);
    }

    if (IsMaskSet(WidgetParamsMask::kMabTime)) {
        WidgetConfiguration::SetMabTime(store_widget_.mab_time);
    }

    if (IsMaskSet(WidgetParamsMask::kThrottle)) {
        WidgetConfiguration::SetThrottle(store_widget_.throttle);
    }

    if (IsMaskSet(WidgetParamsMask::kMode)) {
        WidgetConfiguration::SetMode(static_cast<widget::Mode>(store_widget_.mode));
    }
}

void WidgetParams::StaticCallbackFunction(void* p, const char* s) {
    assert(p != nullptr);
    assert(s != nullptr);

    (static_cast<WidgetParams*>(p))->CallbackFunction(s);
}

void WidgetParams::Dump() const {
    if constexpr (widget::kDebugEnabled) {
        printf("%s::%s \'%s\':\n", __FILE__, __FUNCTION__, WidgetParamsConst::kFileName);
        printf(" %s=%d\n", WidgetParamsConst::kDmxusbproBreakTime, static_cast<int>(store_widget_.break_time));
        printf(" %s=%d\n", WidgetParamsConst::kDmxusbproMabTime, static_cast<int>(store_widget_.mab_time));
        printf(" %s=%d\n", WidgetParamsConst::kDmxusbproRefreshRate, static_cast<int>(store_widget_.refresh_rate));
        printf(" %s=%d\n", WidgetParamsConst::kWidgetMode, static_cast<int>(store_widget_.mode));
        printf(" %s=%d\n", WidgetParamsConst::kDmxSendToHostThrottle, static_cast<int>(store_widget_.throttle));
    }
}
