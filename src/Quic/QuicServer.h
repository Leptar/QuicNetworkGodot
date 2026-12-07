//
// Created by leoul on 2026-10-14.
//
#pragma once

#ifndef NETWORK_RAN_QUICSERVER_H
#define NETWORK_RAN_QUICSERVER_H

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <unordered_map>
#include <memory>
#include <string>

#include "QuicConnection.h"
#include "QuicServerCore.h"
#include "../network/Socket.h"

namespace godot {
    class QuicServer : public Node {
        GDCLASS(QuicServer, Node)
        quicnet::QuicServerCore core;

    protected:
        static void _bind_methods();

    public:
        QuicServer();
        ~QuicServer();

        // API Publique GDScript
        void start(int port, const String &cert_path, const String &key_path);
        void stop();
        void send_packet(int peer_id, int channel_id, const PackedByteArray &data, bool reliable);

        void broadcast_packet(int channel_id, const PackedByteArray &data, bool reliable);

        void _process(double delta) override;
    };
} // godot

#endif //NETWORK_RAN_QUICSERVER_H
