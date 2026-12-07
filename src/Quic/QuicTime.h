//
// Created by leoul on 2026-12-07.
//

#ifndef SCONSTRUCT_QUICTIME_H
#define SCONSTRUCT_QUICTIME_H
#include <chrono>
#include <ngtcp2/ngtcp2.h>

namespace quicnet {
    inline ngtcp2_tstamp now_ns() {
        auto now = std::chrono::steady_clock::now().time_since_epoch();
        return static_cast<ngtcp2_tstamp>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(now).count()
        );
    }
} // quicnet

#endif //SCONSTRUCT_QUICTIME_H
