//
// Created by leoul on 2026-10-14.
//
#pragma once

#ifndef NETWORK_RAN_QUICCLIENT_H
#define NETWORK_RAN_QUICCLIENT_H

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <memory>
#include <string>

#include "QuicClientCore.h"
#include "QuicConnection.h"
#include "../network/Socket.h"

namespace godot {
    class QuicClient : public Node {
        GDCLASS(QuicClient, Node)

        quicnet::QuicClientCore core;

    protected:
        static void _bind_methods();

    public:
        QuicClient();
        ~QuicClient();

        // API publique simplifiée pour le GDScript
        bool connect_to_host(const String &ip, int port);
        void disconnect_from_host();
        void send_packet(int channel_id, const PackedByteArray &data, bool reliable);

        void _process(double delta) override;
    };
} // godot

#endif //NETWORK_RAN_QUICCLIENT_H
