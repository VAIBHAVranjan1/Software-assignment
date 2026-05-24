#include "DiscoveryManager.h"

#include <QNetworkDatagram>
#include <QHostAddress>
#include <QDateTime>

// ─────────────────────────────────────────────────────────────────────────────
DiscoveryManager::DiscoveryManager(QObject* parent)
    : QObject(parent)
{
    // ── UDP socket ──────────────────────────────────────────────────────────
    m_socket = new QUdpSocket(this);
    // Bind to the broadcast port so we can receive announcements from peers.
    // ShareAddress + ReuseAddressHint lets multiple instances on the same
    // machine share the port (useful for local testing).
    bool bound = m_socket->bind(QHostAddress::AnyIPv4,
                                BROADCAST_PORT,
                                QUdpSocket::ShareAddress |
                                QUdpSocket::ReuseAddressHint);
    Q_UNUSED(bound); // not fatal — we still try to send

    connect(m_socket, &QUdpSocket::readyRead,
            this, &DiscoveryManager::onReadyRead);

    // ── Broadcast heartbeat timer ────────────────────────────────────────────
    m_broadcastTimer = new QTimer(this);
    m_broadcastTimer->setInterval(BROADCAST_INTERVAL);
    connect(m_broadcastTimer, &QTimer::timeout,
            this, &DiscoveryManager::onBroadcastTimer);

    // ── Peer timeout check (runs every second regardless of visibility) ──────
    m_timeoutTimer = new QTimer(this);
    m_timeoutTimer->setInterval(1000);
    connect(m_timeoutTimer, &QTimer::timeout,
            this, &DiscoveryManager::onTimeoutCheck);
    m_timeoutTimer->start();
}

// ─────────────────────────────────────────────────────────────────────────────
void DiscoveryManager::setUsername(const QString& name)
{
    m_username = name;
}

// ─────────────────────────────────────────────────────────────────────────────
void DiscoveryManager::setTcpPort(int port)
{
    m_tcpPort = port;
}

// ─────────────────────────────────────────────────────────────────────────────
void DiscoveryManager::setVisible(bool visible)
{
    if (m_visible == visible) return;
    m_visible = visible;

    if (visible) {
        m_broadcastTimer->start();
        onBroadcastTimer(); // announce immediately without waiting for first tick
    } else {
        m_broadcastTimer->stop();
        // Politely tell peers we are leaving so they can remove us instantly.
        sendBroadcast(QStringLiteral("LEAVE:") + m_username);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Private slots
// ─────────────────────────────────────────────────────────────────────────────

void DiscoveryManager::onBroadcastTimer()
{
    if (!m_visible || m_username.isEmpty()) return;
    sendBroadcast(QString("DISCOVER:%1:%2").arg(m_username).arg(m_tcpPort));
}

// ─────────────────────────────────────────────────────────────────────────────
void DiscoveryManager::onReadyRead()
{
    while (m_socket->hasPendingDatagrams()) {
        QNetworkDatagram datagram = m_socket->receiveDatagram();
        const QString payload = QString::fromUtf8(datagram.data()).trimmed();

        // Resolve sender IP (strip IPv6-mapped prefix when present)
        QString senderIp = datagram.senderAddress().toString();
        if (senderIp.startsWith(QLatin1String("::ffff:")))
            senderIp = senderIp.mid(7);

        // Expected formats:
        //   DISCOVER:<name>:<tcpPort>
        //   LEAVE:<name>
        const QStringList parts = payload.split(':');
        if (parts.size() < 2) continue;

        const QString& type = parts[0];
        const QString& name = parts[1];

        // Ignore our own broadcasts
        if (!m_username.isEmpty() && name == m_username) continue;

        if (type == QLatin1String("DISCOVER") && parts.size() >= 3) {
            const int port = parts[2].toInt();
            const bool isNew = !m_peers.contains(name);

            PeerInfo& info  = m_peers[name];
            info.name       = name;
            info.ip         = senderIp;
            info.tcpPort    = port;
            info.lastSeenMs = QDateTime::currentMSecsSinceEpoch();

            if (isNew) {
                emit peerDiscovered(name, senderIp, port);
            }

        } else if (type == QLatin1String("LEAVE")) {
            if (m_peers.contains(name)) {
                m_peers.remove(name);
                emit peerLost(name);
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void DiscoveryManager::onTimeoutCheck()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    QStringList expired;

    for (auto it = m_peers.cbegin(); it != m_peers.cend(); ++it) {
        if (now - it.value().lastSeenMs > PEER_TIMEOUT_MS) {
            expired << it.key();
        }
    }

    for (const QString& name : qAsConst(expired)) {
        m_peers.remove(name);
        emit peerLost(name);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Private helpers
// ─────────────────────────────────────────────────────────────────────────────

void DiscoveryManager::sendBroadcast(const QString& message)
{
    m_socket->writeDatagram(message.toUtf8(),
                            QHostAddress::Broadcast,
                            BROADCAST_PORT);
}
