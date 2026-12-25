/**
 * @file widgetparamsconst.h
 *
 */
/* Copyright (C) 2020-2026 by Arjan van Vught mailto:info@gd32-dmx.org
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

#ifndef LIB_WIDGET_INCLUDE_WIDGETPARAMSCONST_H_
#define LIB_WIDGET_INCLUDE_WIDGETPARAMSCONST_H_

struct WidgetParamsConst {
	 static inline const char kFileName[] = "params.txt";
	 static inline const char kDmxusbproBreakTime[] = "dmxusbpro_break_time";
	 static inline const char kDmxusbproMabTime[] = "dmxusbpro_mab_time";
	 static inline const char kDmxusbproRefreshRate[] = "dmxusbpro_refresh_rate";
	 static inline const char kWidgetMode[] = "widget_mode";
	 static inline const char kDmxSendToHostThrottle[] = "dmx_send_to_host_throttle";
};

#endif // LIB_WIDGET_INCLUDE_WIDGETPARAMSCONST_H_
