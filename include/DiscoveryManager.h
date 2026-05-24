#pragma once

#include <QObject>
#include <QUdpSocket>
#include <QTimer>
#include <QMap>
#include <QString>

/**
 * PeerInfo holds info about a discovered peer on the LAN.
 */
struct PeerInfo {
    QString name;
    QString ip;
    int     tcpPort;
    qint64  lastSeenMs; // epoch ms
};

/**
 * DiscoveryManager
 *
 * Uses UDP broadcast to:
 *   - Announce this user's presence every BROADCAST_INTERVAL ms
 *   - Receive announcements from other visible users
 *   - Detect when peers go offline (timeout or explicit LEAVE)
 *
 * Broadcast message format (plain text, sent to port BROADCAST_PORT):
 *   DISCOVER:<username>:<tcpPort>   — "I am here, connect to me on <tcpPort>"
 *   LEAVE:<username>                — "I am going offline"
 */
class DiscoveryManager : public QObject
{
    Q_OBJECT

public:
    explicit DiscoveryManager(QObject* parent = nullptr);
    ~DiscoveryManager() override = default;

    void setUsername(const QString& name);
    void setTcpPort(int port);

    /** Toggle visibility (broadcasts DISCOVER or LEAVE accordingly). */
    void setVisible(bool visible);
    bool isVisible() const { return m_visible; }

signals:
    /** Emitted when a new peer is first seen, or its address changes. */
    void peerDiscovered(const QString& name, const QString& ip, int port);

    /** Emitted when a peer times out or sends a LEAVE message. */
    void peerLost(const QString& name);

private slots:
    void onBroadcastTimer();
    void onReadyRead();
    void onTimeoutCheck();

private:
    void sendBroadcast(const QString& message);

    QUdpSocket* m_socket          = nullptr;
    QTimer*     m_broadcastTimer  = nullptr;
    QTimer*     m_timeoutTimer    = nullptr;

    QString m_username;
    int     m_tcpPort  = 45455;
    bool    m_visible  = false;

    QMap<QString, PeerInfo> m_peers; // keyed by peer username

    static constexpr quint16 BROADCAST_PORT      = 45454;
    static constexpr int     BROADCAST_INTERVAL  = 2000;  // ms
    static constexpr int     PEER_TIMEOUT_MS     = 7000;  // ms without heartbeat → offline
};
