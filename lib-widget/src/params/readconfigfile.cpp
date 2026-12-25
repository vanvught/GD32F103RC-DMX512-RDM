/**
 * @file readconfigfile.cpp
 */
/* Copyright (C) 2017-2026 by Arjan van Vught mailto:info@gd32-dmx.org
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

#include <cstdio>
#include <cassert>

#include "params/readconfigfile.h"
#include "../debug.h"
#include "firmware/debug/debug_dump.h"
#include "widget.h"

constexpr auto kMaxLineLength = 128; // Including '\0'

ReadConfigFile::ReadConfigFile(CallbackFunctionPtr call_back, void* p) {
    assert(call_back != nullptr);
    assert(p != nullptr);

    callback_ = call_back;
    m_p = p;
}

ReadConfigFile::~ReadConfigFile() {
    callback_ = nullptr;
    m_p = nullptr;
}

bool ReadConfigFile::Read(const char* file_name) {
    if constexpr (!widget::kHaveFilesystem) {
        return false;
    }
    assert(file_name != nullptr);

    char buffer[kMaxLineLength];

    FILE* file = fopen(file_name, "r");

    if (file != nullptr) {
        for (;;) {
            if (fgets(buffer, static_cast<int>(sizeof(buffer)) - 1, file) != buffer) {
                break; // Error or end of file
            }

            if (buffer[0] >= 'a') {
                char* q = buffer;

                for (unsigned i = 0; (i < sizeof(buffer) - 1) && (*q != '\0'); i++) {
                    if ((*q == '\r') || (*q == '\n')) {
                        *q = '\0';
                    }
                    q++;
                }

                callback_(m_p, buffer);
            }
        }

        fclose(file);
    } else {
        return false;
    }

    return true;
}

void ReadConfigFile::Read(const char* p_buffer, uint32_t length) {
    WIDGET_DEBUG_ENTRY();

    assert(p_buffer != nullptr);
    assert(length != 0);

    const auto* src = const_cast<char*>(p_buffer);
    char buffer[kMaxLineLength];
    buffer[0] = '\n';

    debug::Dump(p_buffer, length);

    while (length != 0) {
        char* pLine = &buffer[0];

        while ((length != 0) && (*src != '\r') && (*src != '\n')) {
            *pLine++ = *src++;

            if ((pLine - buffer) >= kMaxLineLength) {
                WIDGET_DEBUG_PRINTF("%128s", &buffer[0]);
                assert(0);
                return;
            }

            length--;
        }

        while ((length != 0) && ((*src == '\r') || (*src == '\n'))) {
            src++;
            length--;
        }

        if (buffer[0] >= '0') {
            *pLine = '\0';
            WIDGET_DEBUG_PUTS(&buffer[0]);
            callback_(m_p, &buffer[0]);
        }
    }

    WIDGET_DEBUG_EXIT();
}
