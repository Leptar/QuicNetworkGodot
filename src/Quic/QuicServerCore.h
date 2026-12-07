//
// Created by leoul on 2026-12-07.
//

#ifndef SCONSTRUCT_QUICSERVERCORE_H
#define SCONSTRUCT_QUICSERVERCORE_H
#include <memory>
#include <unordered_map>
#include <functional>
#include <string>
#include "../network/Socket.h"
#include "QuicConnection.h"


namespace quicnet {

    struct QuicServerCallbacks {
        std::function<void(int peer_id)> peer_connected;
        std::function<void(int peer_id)> peer_disconnected;
        std::function<void(int peer_id, int channel_id, const uint8_t* data, size_t len, bool reliable)> on_packet_received;
        LogCallback on_log;
    };

    class QuicServerCore {
        Socket socket;
        SSL_CTX *ssl_ctx = nullptr;

        uint16_t local_port = 0;

        // Les deux tables de routage croisées
        // Peer ID -> Machine à états QUIC
        std::unordered_map<int, std::shared_ptr<QuicConnection>> peers;

        // réseau UDP : Connection ID (converti en std::string) -> Peer ID
        std::unordered_map<std::string, int> cid_to_peer;

        QuicServerCallbacks callbacks;

        // générateur d'identifiants
        int next_peer_id = 2;

        bool init_ssl_ctx(const std::string &cert_path, const std::string &key_path);
        bool extract_dcid(const uint8_t *data, size_t datalen, ngtcp2_cid &dest_cid);

        void on_transmit(const uint8_t *data, size_t len, const ngtcp2_path &path);
        void on_packet_received(int peer_id, int channel_id, const uint8_t *data, size_t len, bool reliable);
        void on_handshake_completed(int peer_id);

        // si un joueur timeout
        void remove_peer(int peer_id);

        void log(bool is_error, const std::string &msg) const {
            if (callbacks.on_log) {
                callbacks.on_log(is_error, msg);
            } else if (is_error) {
                std::cerr << msg << "\n";
            }
        }

    public:
        QuicServerCore();
        ~QuicServerCore();

        void set_callbacks(QuicServerCallbacks cb);

        bool start(int port, const std::string &cert_path, const std::string &key_path);
        void stop();
        void send_packet(int peer_id, int channel_id, const uint8_t *data, size_t len, bool reliable);
        void poll();

        size_t get_max_datagram_payload() const;

        void broadcast_packet(int channel_id, const uint8_t *data, size_t len, bool reliable);
    };
} // quicnet

#endif //SCONSTRUCT_QUICSERVERCORE_H
