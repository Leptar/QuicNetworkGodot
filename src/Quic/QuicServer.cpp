//
// Created by leoul on 2026-10-14.
//

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <WS2tcpip.h>
#endif

#include "QuicServer.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <vector>

#include "ngtcp2/ngtcp2_crypto_boringssl.h"
#include "openssl/rand.h"

using namespace godot;

void QuicServer::_bind_methods() {
    ClassDB::bind_method(D_METHOD("start", "port", "cert_path", "key_path"), &QuicServer::start);
    ClassDB::bind_method(D_METHOD("stop"), &QuicServer::stop);
    ClassDB::bind_method(D_METHOD("send_packet", "peer_id", "channel_id", "data", "reliable"), &QuicServer::send_packet);
    ClassDB::bind_method(D_METHOD("broadcast_packet", "channel_id", "data", "reliable"), &QuicServer::broadcast_packet);

    ADD_SIGNAL(MethodInfo("peer_connected", PropertyInfo(Variant::INT, "peer_id")));
    ADD_SIGNAL(MethodInfo("peer_disconnected", PropertyInfo(Variant::INT, "peer_id")));
    ADD_SIGNAL(MethodInfo("packet_received",
                          PropertyInfo(Variant::INT, "peer_id"),
                          PropertyInfo(Variant::INT, "channel_id"),
                          PropertyInfo(Variant::PACKED_BYTE_ARRAY, "data"),
                          PropertyInfo(Variant::BOOL, "is_reliable")));
}

QuicServer::QuicServer() {
    quicnet::QuicServerCallbacks cb;

    cb.peer_connected = [this](int peer_id) {
        emit_signal("peer_connected", peer_id);
    };

    cb.peer_disconnected = [this](int peer_id) {
        emit_signal("peer_disconnected", peer_id);
    };

    cb.on_packet_received = [this](int peer_id, int channel_id, const uint8_t *data, size_t len, bool reliable) {
        PackedByteArray arr;
        arr.resize(static_cast<int64_t>(len));
        if (len > 0) {
            std::memcpy(arr.ptrw(), data, len);
        }
        emit_signal("packet_received", peer_id, channel_id, arr, reliable);
    };

    cb.on_log = [](bool is_error, const std::string &msg) {
        if (is_error) {
            UtilityFunctions::printerr(String(msg.c_str()));
        } else {
            UtilityFunctions::print(String(msg.c_str()));
        }
    };

    core.set_callbacks(std::move(cb));
}

QuicServer::~QuicServer() {
    stop();
}

void QuicServer::start(int port, const String &cert_path, const String &key_path) {
    String global_cert = ProjectSettings::get_singleton()->globalize_path(cert_path);
    String global_key = ProjectSettings::get_singleton()->globalize_path(key_path);
    core.start(port, global_cert.utf8().get_data(), global_key.utf8().get_data());
}

void QuicServer::stop() {
    core.stop();
}

void QuicServer::send_packet(int peer_id, int channel_id, const PackedByteArray &data, bool reliable) {
    core.send_packet(peer_id, channel_id, data.ptr(), static_cast<size_t>(data.size()), reliable);
}

void QuicServer::broadcast_packet(int channel_id, const PackedByteArray &data, bool reliable) {
    core.broadcast_packet(channel_id, data.ptr(), static_cast<size_t>(data.size()), reliable);
}

void QuicServer::_process(double delta) {
    core.poll();
}
