#include "MainWindow.h"
#include "DiscoveryManager.h"
#include "ChatManager.h"
#include "ChatHistory.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QListWidget>
#include <QListWidgetItem>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QLabel>
#include <QGroupBox>
#include <QMessageBox>
#include <QFrame>
#include <QFont>

// ─────────────────────────────────────────────────────────────────────────────
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    // ── Create logic objects ────────────────────────────────────────────────
    m_discovery   = new DiscoveryManager(this);
    m_chatManager = new ChatManager(this);
    m_history     = new ChatHistory("chat_history.txt");

    // ── Build the UI first so all pointers are valid ────────────────────────
    buildUI();

    // ── Start TCP server ────────────────────────────────────────────────────
    if (!m_chatManager->startServer(PREFERRED_TCP_PORT)) {
        setStatus("WARNING: could not start TCP server.");
    }
    m_discovery->setTcpPort(m_chatManager->serverPort());

    // ── Wire signals ────────────────────────────────────────────────────────
    connect(m_discovery, &DiscoveryManager::peerDiscovered,
            this, &MainWindow::onPeerDiscovered);

    connect(m_discovery, &DiscoveryManager::peerLost,
            this, &MainWindow::onPeerLost);

    connect(m_chatManager, &ChatManager::messageReceived,
            this, &MainWindow::onMessageReceived);

    connect(m_chatManager, &ChatManager::sendFailed,
            this, &MainWindow::onSendFailed);
}

// ─────────────────────────────────────────────────────────────────────────────
MainWindow::~MainWindow()
{
    delete m_history; // not a QObject, must be deleted manually
}

// ─────────────────────────────────────────────────────────────────────────────
// buildUI
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::buildUI()
{
    setWindowTitle("LANChat — Peer-to-Peer");
    resize(820, 560);

    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    // ── Top-level horizontal split ──────────────────────────────────────────
    QHBoxLayout* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(8);

    // ════════════════════════════════════════
    //  LEFT PANEL
    // ════════════════════════════════════════
    QWidget*     leftPanel  = new QWidget();
    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftPanel->setFixedWidth(200);

    // -- Identity group --
    QGroupBox*   identityBox    = new QGroupBox("Identity");
    QVBoxLayout* identityLayout = new QVBoxLayout(identityBox);

    m_usernameInput = new QLineEdit();
    m_usernameInput->setPlaceholderText("Your name…");
    m_usernameInput->setMaxLength(30);

    m_setNameButton = new QPushButton("Set Name");

    m_visibilityBox = new QCheckBox("Visible (Online)");
    m_visibilityBox->setEnabled(false);

    identityLayout->addWidget(m_usernameInput);
    identityLayout->addWidget(m_setNameButton);
    identityLayout->addWidget(m_visibilityBox);

    // -- Peer list group --
    QGroupBox*   peersBox    = new QGroupBox("Nearby Users");
    QVBoxLayout* peersLayout = new QVBoxLayout(peersBox);

    m_peerList = new QListWidget();
    m_peerList->setSelectionMode(QAbstractItemView::SingleSelection);
    peersLayout->addWidget(m_peerList);

    // -- Status label --
    m_statusLabel = new QLabel("Status: not set up");
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet("color: gray; font-size: 11px;");

    leftLayout->addWidget(identityBox);
    leftLayout->addWidget(peersBox);
    leftLayout->addWidget(m_statusLabel);

    // ════════════════════════════════════════
    //  RIGHT PANEL
    // ════════════════════════════════════════
    QWidget*     rightPanel  = new QWidget();
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    // Chat title
    m_chatTitleLabel = new QLabel("Select a user to start chatting");
    m_chatTitleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont = m_chatTitleLabel->font();
    titleFont.setBold(true);
    m_chatTitleLabel->setFont(titleFont);
    m_chatTitleLabel->setStyleSheet("border-bottom: 1px solid #ccc; padding: 4px;");

    // Chat display
    m_chatDisplay = new QTextEdit();
    m_chatDisplay->setReadOnly(true);
    m_chatDisplay->setPlaceholderText("Messages will appear here…");

    // Message input row
    QHBoxLayout* inputRow = new QHBoxLayout();
    m_messageInput = new QLineEdit();
    m_messageInput->setPlaceholderText("Type a message and press Enter or Send…");
    m_messageInput->setEnabled(false);

    m_sendButton = new QPushButton("Send");
    m_sendButton->setEnabled(false);
    m_sendButton->setDefault(true);
    m_sendButton->setFixedWidth(70);

    inputRow->addWidget(m_messageInput);
    inputRow->addWidget(m_sendButton);

    rightLayout->addWidget(m_chatTitleLabel);
    rightLayout->addWidget(m_chatDisplay, 1);
    rightLayout->addLayout(inputRow);

    // ── Assemble root layout ────────────────────────────────────────────────
    // Vertical separator line
    QFrame* line = new QFrame();
    line->setFrameShape(QFrame::VLine);
    line->setFrameShadow(QFrame::Sunken);

    rootLayout->addWidget(leftPanel);
    rootLayout->addWidget(line);
    rootLayout->addWidget(rightPanel, 1);

    // ── Connect UI signals ──────────────────────────────────────────────────
    connect(m_setNameButton, &QPushButton::clicked,
            this, &MainWindow::onSetNameClicked);

    connect(m_visibilityBox, &QCheckBox::toggled,
            this, &MainWindow::onVisibilityToggled);

    connect(m_sendButton, &QPushButton::clicked,
            this, &MainWindow::onSendClicked);

    connect(m_messageInput, &QLineEdit::returnPressed,
            this, &MainWindow::onSendClicked);

    connect(m_peerList, &QListWidget::itemClicked,
            this, &MainWindow::onPeerSelected);
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot — Set Name button
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onSetNameClicked()
{
    const QString name = m_usernameInput->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "LANChat", "Please enter a username first.");
        return;
    }

    m_localUsername = name;
    m_discovery->setUsername(name);
    m_chatManager->setLocalUsername(name);

    // Lock the name field so it can't be changed mid-session
    m_usernameInput->setEnabled(false);
    m_setNameButton->setEnabled(false);
    m_visibilityBox->setEnabled(true);

    setStatus(QString("%1 — Offline").arg(name));
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot — Visibility checkbox
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onVisibilityToggled(bool checked)
{
    m_discovery->setVisible(checked);

    if (checked) {
        setStatus(QString("%1 — Online").arg(m_localUsername));
    } else {
        setStatus(QString("%1 — Offline").arg(m_localUsername));
        // Clear peer list (hidden users are invisible to others anyway)
        m_peerList->clear();
        m_peerAddresses.clear();
        m_currentPeer.clear();
        m_chatTitleLabel->setText("Select a user to start chatting");
        m_chatDisplay->clear();
        m_messageInput->setEnabled(false);
        m_sendButton->setEnabled(false);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot — A new peer was discovered via UDP
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onPeerDiscovered(const QString& name, const QString& ip, int port)
{
    if (m_peerAddresses.contains(name)) {
        // Update address in case it changed (e.g. dynamic IP reassigned)
        m_peerAddresses[name] = {ip, port};
        return;
    }

    m_peerAddresses[name] = {ip, port};
    m_peerList->addItem(name);
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot — A peer went offline
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onPeerLost(const QString& name)
{
    m_peerAddresses.remove(name);

    // Remove from list widget
    const QList<QListWidgetItem*> found =
        m_peerList->findItems(name, Qt::MatchExactly);
    for (QListWidgetItem* item : found)
        delete m_peerList->takeItem(m_peerList->row(item));

    // Notify in active chat if the peer we're talking to went away
    if (m_currentPeer == name) {
        m_chatDisplay->append(
            QString("\n--- %1 went offline ---").arg(name));
        m_messageInput->setEnabled(false);
        m_sendButton->setEnabled(false);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot — Message received from any peer
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onMessageReceived(const QString& senderName, const QString& message)
{
    // Persist regardless of which peer is currently active in the UI
    m_history->saveMessage(senderName, senderName, message);

    if (m_currentPeer == senderName) {
        appendToChat(senderName, message);
    } else {
        // Simple notification: flash the peer's name in the list (bold)
        const QList<QListWidgetItem*> items =
            m_peerList->findItems(senderName, Qt::MatchExactly);
        for (QListWidgetItem* item : items) {
            QFont f = item->font();
            f.setBold(true);
            item->setFont(f);
            item->setForeground(Qt::darkBlue);
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot — Send failed
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onSendFailed(const QString& peerName)
{
    m_chatDisplay->append(
        QString("--- Could not reach %1. They may have gone offline. ---")
        .arg(peerName));
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot — Send button / Enter key
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onSendClicked()
{
    if (m_currentPeer.isEmpty()) return;

    const QString message = m_messageInput->text().trimmed();
    if (message.isEmpty()) return;

    if (!m_peerAddresses.contains(m_currentPeer)) {
        m_chatDisplay->append("--- Peer not found in address table ---");
        return;
    }

    const PeerAddress& addr = m_peerAddresses[m_currentPeer];
    const bool sent = m_chatManager->sendMessage(m_currentPeer,
                                                 addr.ip,
                                                 addr.port,
                                                 message);
    if (sent) {
        m_history->saveMessage(m_currentPeer, m_localUsername, message);
        appendToChat(m_localUsername, message);
        m_messageInput->clear();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot — Peer selected in the list
// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onPeerSelected(QListWidgetItem* item)
{
    const QString name = item->text();
    m_currentPeer = name;

    // Reset bold / colour notification styling
    QFont f = item->font();
    f.setBold(false);
    item->setFont(f);
    item->setForeground(QListWidget().palette().color(QPalette::Text));

    m_chatTitleLabel->setText(QString("Chat with %1").arg(name));
    m_chatDisplay->clear();

    // Load and display previous chat history
    loadHistoryForPeer(name);

    m_messageInput->setEnabled(true);
    m_sendButton->setEnabled(true);
    m_messageInput->setFocus();
}

// ─────────────────────────────────────────────────────────────────────────────
// Private helpers
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::setStatus(const QString& text)
{
    m_statusLabel->setText(text);
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::appendToChat(const QString& sender, const QString& message)
{
    // Distinguish local user messages visually
    if (sender == m_localUsername) {
        m_chatDisplay->setTextColor(Qt::darkGreen);
    } else {
        m_chatDisplay->setTextColor(Qt::black);
    }
    m_chatDisplay->append(QString("[%1]: %2").arg(sender, message));
    m_chatDisplay->setTextColor(Qt::black); // reset
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::loadHistoryForPeer(const QString& peerName)
{
    const QStringList lines = m_history->loadHistory(peerName);
    if (lines.isEmpty()) return;

    m_chatDisplay->setTextColor(Qt::gray);
    m_chatDisplay->append("─── Previous history ───");
    for (const QString& line : lines) {
        m_chatDisplay->append(line);
    }
    m_chatDisplay->append("─── End of history ─────\n");
    m_chatDisplay->setTextColor(Qt::black);
}
