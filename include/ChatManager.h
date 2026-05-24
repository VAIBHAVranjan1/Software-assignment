#pragma once

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMap>
#include <QString>
#include <QStringList>

/**
 * ChatManager
 *
 * Manages all TCP communication:
 *   - Runs a QTcpServer to accept incoming connections from peers.
 *   - Maintains outgoing QTcpSocket connections (one per peer).
 *   - Sends and receives messages using the line protocol:
 *       "<senderUsername>|<message>\n"
 *     The pipe '|' is chosen so usernames containing colons still work.
 */
class ChatManager : public QObject
{
    Q_OBJECT

public:
    explicit ChatManager(QObject* parent = nullptr);
    ~ChatManager() override = default;

    /** Start listening. Returns false on failure. */
    bool startServer(int preferredPort);

    /** Actual port the server bound to (may differ if preferredPort was busy). */
    int serverPort() const;

    void setLocalUsername(const QString& name) { m_localUsername = name; }

    /**
     * Send a message to a peer.
     * Opens a new TCP connection if one doesn't exist yet.
     * Returns false if the connection could not be established.
     */
    bool sendMessage(const QString& peerName,
                     const QString& ip,
                     int            port,
                     const QString& message);

signals:
    /** Emitted whenever any peer sends us a message. */
    void messageReceived(const QString& senderName, const QString& message);

    /** Emitted when a send fails (e.g. peer unreachable). */
    void sendFailed(const QString& peerName);

private slots:
    void onNewConnection();
    void onSocketReadyRead();
    void onSocketDisconnected();

private:
    /**
     * Returns an existing connected socket for peerName, or creates one.
     * Returns nullptr if the connection could not be established.
     */
    QTcpSocket* getOrCreateSocket(const QString& peerName,
                                  const QString& ip,
                                  int            port);

    void removeSocket(QTcpSocket* socket);

    QTcpServer*             m_server   = nullptr;
    QString                 m_localUsername;
    QMap<QString, QTcpSocket*> m_outgoing; // peerName → socket
};
