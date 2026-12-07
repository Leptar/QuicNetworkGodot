//
// Created by leoul on 2026-12-07.
//

#include "QuicClientCore.h"

#include "QuicTime.h"
#include <ngtcp2/ngtcp2.h>
#include "ngtcp2/ngtcp2_crypto_boringssl.h"
#include "openssl/rand.h"

namespace quicnet {
    bool QuicClientCore::init_ssl_ctx() {
        if (ssl_ctx) return true;

        ssl_ctx = SSL_CTX_new(TLS_client_method());
        if (!ssl_ctx) return false;

        SSL_CTX_set_min_proto_version(ssl_ctx, TLS1_3_VERSION);
        SSL_CTX_set_max_proto_version(ssl_ctx, TLS1_3_VERSION);
        SSL_CTX_set_verify(ssl_ctx, SSL_VERIFY_NONE, nullptr);
        SSL_CTX_set1_curves_list(ssl_ctx, "X25519:P-256");

        if (ngtcp2_crypto_boringssl_configure_client_context(ssl_ctx) != 0) {
            log(true,"[QuicClient] Impossible de configurer le contexte QUIC BoringSSL.");
            return false;
        }
        return true;
    }

    void QuicClientCore::on_transmit(const uint8_t *data, size_t len, const ngtcp2_path &path) {
        if (socket.is_valid() && !target_ip.empty()) {
            char ip_str[NI_MAXHOST];
            char port_str[NI_MAXSERV];

            // Traduit le pointeur polymorphe (IPv4 ou IPv6) en chaîne de caractères
            if (getnameinfo(reinterpret_cast<const sockaddr*>(path.remote.addr),
                            static_cast<socklen_t>(path.remote.addrlen),
                            ip_str, sizeof(ip_str), port_str, sizeof(port_str),
                            NI_NUMERICHOST | NI_NUMERICSERV) == 0) {
                uint16_t port = static_cast<uint16_t>(std::stoi(port_str));
                socket.send_packet(data, len, std::string(ip_str), port);
                            }
        }
    }

    void QuicClientCore::on_packet_received(int channel_id, const uint8_t *data, size_t len, bool reliable) {
        if (callbacks.on_packet_received) {
            callbacks.on_packet_received(channel_id, data, len, reliable);
        }
    }

    void QuicClientCore::on_handshake_completed() {
        log(false, "[QuicClient] Connecte au serveur !");
        if (callbacks.on_connected) {
            callbacks.on_connected();
        }
    }

    QuicClientCore::QuicClientCore() {
    }

    QuicClientCore::~QuicClientCore() {
        disconnect();
        if (ssl_ctx) {
            SSL_CTX_free(ssl_ctx);
            ssl_ctx = nullptr;
        }
    }

    void QuicClientCore::poll() {
        if (!socket.is_valid() || !connection) return;

        uint8_t buffer[65536];
        std::string sender_ip;
        uint16_t sender_port = 0;
        ngtcp2_tstamp ts = now_ns();

        // Dépilage complet des paquets UDP entrants
        while (true) {
            int bytes_received = socket.receive_packet(buffer, sizeof(buffer), sender_ip, sender_port);
            if (bytes_received <= 0) break;

            ts = now_ns();

            sockaddr_storage client_addr{}, local_addr{};
            socklen_t client_len = 0, local_len = 0;

            if (!Socket::resolve_address(sender_ip, sender_port, client_addr, client_len) ||
                !Socket::resolve_address("::", 0, local_addr, local_len)) {
                continue;
                }

            ngtcp2_path path;
            ngtcp2_addr_init(&path.local, reinterpret_cast<const sockaddr*>(&local_addr), local_len);
            ngtcp2_addr_init(&path.remote, reinterpret_cast<const sockaddr*>(&client_addr), client_len);

            // On injecte les octets aveuglément dans la machine à états
            connection->process_datagram(path, buffer, bytes_received, ts);
        }

        if (connection->is_closed()) {
            disconnect();
            return;
        }

        ts = now_ns();

        // Gestion des retransmissions et génération des accusés de réception
        connection->handle_expiry(ts);

        // Si des choses ont bougé ou si l'horloge a expiré, on écrit sur le réseau
        connection->write_packets(ts);
    }

    size_t QuicClientCore::get_max_datagram_payload() const {
        return connection ? connection->get_max_datagram_payload()
                     : QuicConnection::MAX_DATAGRAM_PAYLOAD;
    }

    void QuicClientCore::set_callbacks(QuicClientCallbacks cb) {
        callbacks = std::move(cb);

    }

    bool QuicClientCore::connect(const std::string &ip, uint16_t port) {
        target_ip = ip;
        target_port = port;

        if (!socket.initialize(0)) {
            log(true, "[QuicClient] Impossible d'initialiser le socket local.");
            return false;
        }

        if (!init_ssl_ctx()) return false;

        // Génération des IDs de connexion
        ngtcp2_cid dcid, scid;
        dcid.datalen = 16;
        scid.datalen = 16;
        RAND_bytes(dcid.data, dcid.datalen);
        RAND_bytes(scid.data, scid.datalen);

        // Configuration des adresses
        sockaddr_storage remote_addr{}, local_addr{};
        socklen_t remote_len = 0, local_len = 0;

        if (!Socket::resolve_address(ip, port, remote_addr, remote_len) ||
            !Socket::resolve_address("::", 0, local_addr, local_len)) {
            log(true,"[QuicClient] Résolution impossible de la cible.");
            return false;
            }

        ngtcp2_path path;
        ngtcp2_addr_init(&path.local, reinterpret_cast<const sockaddr*>(&local_addr), local_len);
        ngtcp2_addr_init(&path.remote, reinterpret_cast<const sockaddr*>(&remote_addr), remote_len);

        ngtcp2_tstamp ts = now_ns();
        connection = std::make_shared<quicnet::QuicConnection>(
            false,
            ssl_ctx,
            dcid,
            scid,
            dcid,
            path,
            ts,
            [this](const uint8_t *data, size_t len, const ngtcp2_path &path) { this->on_transmit(data, len, path); },
            [this](int channel_id, const uint8_t *data, size_t len, bool reliable) { this->on_packet_received(channel_id, data, len, reliable); },
            [this]() { this->on_handshake_completed(); },
            callbacks.on_log
        );

        log(false,"[QuicClient] Lancement du Handshake...");
        connection->write_packets(ts);
        return true;
    }

    void QuicClientCore::disconnect() {
        if (connection) {
            if (!connection->is_closed()) {
                ngtcp2_tstamp ts = now_ns();
                connection->close_connection(ts);
            }
            connection.reset();
            socket.close();
            if (callbacks.on_disconnected) callbacks.on_disconnected();
            log(false,"[QuicClient] Déconnecté.");
        }
    }

    void QuicClientCore::send_packet(int channel_id, const uint8_t *data, size_t len, bool reliable) {
        if (connection && !connection->is_closed()) {
            ngtcp2_tstamp ts = now_ns();
            connection->send_packet(channel_id, data, len, reliable, ts);
            connection->write_packets(ts);
        }
    }
} // quicnet