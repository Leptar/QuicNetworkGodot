//
// Created by leoul on 2026-10-14.
//
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <WS2tcpip.h>
#endif

#include "QuicClient.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/time.hpp>
#include <cstring>
#include "openssl/rand.h"

using namespace godot;


void QuicClient::_bind_methods() {
    ClassDB::bind_method(D_METHOD("connect_to_host", "ip", "port"), &QuicClient::connect_to_host);
    ClassDB::bind_method(D_METHOD("disconnect_from_host"), &QuicClient::disconnect_from_host);
    ClassDB::bind_method(D_METHOD("send_packet", "channel_id", "data", "reliable"), &QuicClient::send_packet);

    ADD_SIGNAL(MethodInfo("connected"));
    ADD_SIGNAL(MethodInfo("disconnected"));
    ADD_SIGNAL(MethodInfo("packet_received",
                          PropertyInfo(Variant::INT, "channel_id"),
                          PropertyInfo(Variant::PACKED_BYTE_ARRAY, "data"),
                          PropertyInfo(Variant::BOOL, "is_reliable")));
}


QuicClient::QuicClient() {
    quicnet::QuicClientCallbacks cb;

    cb.on_connected = [this]() {
        emit_signal("connected");
    };

    cb.on_disconnected = [this]() {
        emit_signal("disconnected");
    };

    cb.on_packet_received = [this](int channel_id, const uint8_t *data, size_t len, bool reliable) {
        PackedByteArray arr;
        arr.resize(static_cast<int64_t>(len));
        if (len > 0) {
            std::memcpy(arr.ptrw(), data, len);
        }
        emit_signal("packet_received", channel_id, arr, reliable);
    };

    cb.on_log = [](bool is_error, const std::string &msg) {
        if (is_error) {
            UtilityFunctions::printerr(String(msg.c_str()));
        } else {
            UtilityFunctions::print(String(msg.c_str()));
        }
    };

    core.set_callbacks(cb);
    /*// debug C++ sous Windows
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
    AllocConsole();
    FILE* fp;
    freopen_s(&fp, "CONOUT$", "w", stdout);
    freopen_s(&fp, "CONOUT$", "w", stderr);
#endif*/
}

QuicClient::~QuicClient() {
    core.disconnect();
}

bool QuicClient::connect_to_host(const String &ip, int port) {
    return core.connect(ip.utf8().get_data(), static_cast<uint16_t>(port));
}

void QuicClient::disconnect_from_host() {
    core.disconnect();
}

void QuicClient::send_packet(int channel_id, const PackedByteArray &data, bool reliable) {
    core.send_packet(channel_id, data.ptr(), static_cast<size_t>(data.size()), reliable);
}

void QuicClient::_process(double delta) {
    core.poll();
}