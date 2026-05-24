#include "ChatManager.h"

#include <QHostAddress>

// ─────────────────────────────────────────────────────────────────────────────
ChatManager::ChatManager(QObject* parent)
    : QObject(parent)
{
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection,
            this, &ChatManager::onNewConnection);
}

// ─────────────────────────────────────────────────────────────────────────────
bool ChatManager::startServer(int preferredPort)
{
    if (m_server->listen(QHostAddress::Any, static_cast<quint16>(preferredPort)))
        return true;

    // Fall back to any available port
    return m_server->listen(QHostAddress::Any, 0);
}

// ─────────────────────────────────────────────────────────────────────────────
int ChatManager::serverPort() const
{
    return static_cast<int>(m_server->serverPort());
}

// ─────────────────────────────────────────────────────────────────────────────
bool ChatManager::sendMessage(const QString& peerName,
                              const QString& ip,
                              int            port,
                              const QString& message)
{
    QTcpSocket* socket = getOrCreateSocket(peerName, ip, port);
    if (!socket) {
        emit sendFailed(peerName);
        return false;
    }

    // Line protocol:  "<senderUsername>|<message text>\n"
    // We use '|' as the separator so usernames with ':' remain safe.
    const QString line = m_localUsername + '|' + message + '\n';
    socket->write(line.toUtf8());
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Private slots
// ─────────────────────────────────────────────────────────────────────────────

void ChatManager::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket* socket = m_server->nextPendingConnection();
        connect(socket, &QTcpSocket::readyRead,
                this,   &ChatManager::onSocketReadyRead);
        connect(socket, &QTcpSocket::disconnected,
                this,   &ChatManager::onSocketDisconnected);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ChatManager::onSocketReadyRead()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) return;

    while (socket->canReadLine()) {
        const QString line = QString::fromUtf8(socket->readLine()).trimmed();

        // Expected format: "<senderUsername>|<message text>"
        const int sep = line.indexOf('|');
        if (sep <= 0) continue; // malformed — skip

        const QString senderName = line.left(sep);
        const QString message    = line.mid(sep + 1);

        if (!senderName.isEmpty() && !message.isEmpty())
            emit messageReceived(senderName, message);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void ChatManager::onSocketDisconnected()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) return;

    removeSocket(socket);
    socket->deleteLater();
}

// ─────────────────────────────────────────────────────────────────────────────
// Private helpers
// ─────────────────────────────────────────────────────────────────────────────

QTcpSocket* ChatManager::getOrCreateSocket(const QString& peerName,
                                           const QString& ip,
                                           int            port)
{
    // Re-use an existing connected socket if available
    if (m_outgoing.contains(peerName)) {
        QTcpSocket* s = m_outgoing.value(peerName);
        if (s->state() == QAbstractSocket::ConnectedState)
            return s;

        // Socket exists but is no longer connected — clean it up
        removeSocket(s);
        s->deleteLater();
    }

    // Open a new outgoing connection
    auto* socket = new QTcpSocket(this);
    connect(socket, &QTcpSocket::readyRead,
            this,   &ChatManager::onSocketReadyRead);
    connect(socket, &QTcpSocket::disconnected,
            this,   &ChatManager::onSocketDisconnected);

    socket->connectToHost(ip, static_cast<quint16>(port));

    // Wait up to 3 seconds — acceptable for LAN; avoids async complexity
    // for this prototype.
    if (!socket->waitForConnected(3000)) {
        socket->deleteLater();
        return nullptr;
    }

    m_outgoing[peerName] = socket;
    return socket;
}

// ─────────────────────────────────────────────────────────────────────────────
void ChatManager::removeSocket(QTcpSocket* socket)
{
    for (auto it = m_outgoing.begin(); it != m_outgoing.end(); ++it) {
        if (it.value() == socket) {
            m_outgoing.erase(it);
            return;
        }
    }
}
