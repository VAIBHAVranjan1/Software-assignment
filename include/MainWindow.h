#pragma once

#include <QMainWindow>
#include <QMap>
#include <QString>

// Forward-declare Qt widgets
class QListWidget;
class QListWidgetItem;
class QTextEdit;
class QLineEdit;
class QPushButton;
class QCheckBox;
class QLabel;

// Forward-declare our classes
class DiscoveryManager;
class ChatManager;
class ChatHistory;

/** Address info for a discovered peer. */
struct PeerAddress {
    QString ip;
    int     port = 0;
};

/**
 * MainWindow
 *
 * Layout:
 *   ┌──────────────────┬─────────────────────────────┐
 *   │  Username        │                             │
 *   │  [input] [Set]   │   Chat display (read-only)  │
 *   │  [✓] Visible     │                             │
 *   │                  │                             │
 *   │  Nearby Users:   ├─────────────────────────────┤
 *   │  • Alice         │  [message input]   [Send]   │
 *   │  • Bob           │                             │
 *   │                  │                             │
 *   │  Status: …       │                             │
 *   └──────────────────┴─────────────────────────────┘
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    // Discovery
    void onPeerDiscovered(const QString& name, const QString& ip, int port);
    void onPeerLost(const QString& name);

    // Messaging
    void onMessageReceived(const QString& senderName, const QString& message);
    void onSendFailed(const QString& peerName);

    // UI actions
    void onSetNameClicked();
    void onVisibilityToggled(bool checked);
    void onSendClicked();
    void onPeerSelected(QListWidgetItem* item);

private:
    void buildUI();
    void setStatus(const QString& text);
    void appendToChat(const QString& sender, const QString& message);
    void loadHistoryForPeer(const QString& peerName);

    // ── Left panel ──
    QLineEdit*   m_usernameInput  = nullptr;
    QPushButton* m_setNameButton  = nullptr;
    QCheckBox*   m_visibilityBox  = nullptr;
    QListWidget* m_peerList       = nullptr;
    QLabel*      m_statusLabel    = nullptr;

    // ── Right panel ──
    QTextEdit*   m_chatDisplay    = nullptr;
    QLineEdit*   m_messageInput   = nullptr;
    QPushButton* m_sendButton     = nullptr;
    QLabel*      m_chatTitleLabel = nullptr;

    // ── Logic ──
    DiscoveryManager* m_discovery   = nullptr;
    ChatManager*      m_chatManager = nullptr;
    ChatHistory*      m_history     = nullptr;

    QString                  m_localUsername;
    QString                  m_currentPeer;
    QMap<QString, PeerAddress> m_peerAddresses; // name → {ip, port}

    static constexpr int PREFERRED_TCP_PORT = 45455;
};
