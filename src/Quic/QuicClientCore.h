//
// Created by leoul on 2026-12-07.
//

#ifndef SCONSTRUCT_QUICCLIENTCORE_H
#define SCONSTRUCT_QUICCLIENTCORE_H
#include <cstdint>
#include <memory>
#include <string>
#include <functional>
#include "QuicConnection.h"
#include "../network/Socket.h"

namespace quicnet {

    struct QuicClientCallbacks {
        std::function<void()> on_connected;
        std::function<void()> on_disconnected;
        std::function<void(int channel_id, const uint8_t* data, size_t len, bool reliable)> on_packet_received;
        LogCallback on_log;
    };

    class QuicClientCore {
        Socket socket;
        std::string target_ip;
        uint16_t target_port = 0;

        // Le contexte TLS client réutilisable
        SSL_CTX *ssl_ctx = nullptr;

        std::shared_ptr<QuicConnection> connection;

        bool init_ssl_ctx();

        QuicClientCallbacks callbacks;

        void log(bool is_error, const std::string &msg) const {
            if (callbacks.on_log) {
                callbacks.on_log(is_error, msg);
            } else if (is_error) {
                std::cerr << msg << "\n";
            }
        }

        // Les fonctions qui seront passées en délégués à QuicConnection
        void on_transmit(const uint8_t *data, size_t len, const ngtcp2_path &path);
        void on_packet_received(int channel_id, const uint8_t *data, size_t len, bool reliable);
        void on_handshake_completed();

    public:
        QuicClientCore();
        ~QuicClientCore();

        void poll();
        size_t get_max_datagram_payload() const;

        void set_callbacks(QuicClientCallbacks cb);

        bool connect(const std::string &ip, uint16_t port);
        void disconnect();
        void send_packet(int channel_id, const uint8_t *data, size_t len, bool reliable);
    };
} // quicnet

#endif //SCONSTRUCT_QUICCLIENTCORE_H
