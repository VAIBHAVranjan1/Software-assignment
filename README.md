# LANChat — Local WiFi Peer-to-Peer Chat Application

A simple peer-to-peer chat application for users on the same WiFi network, built with Qt 5/6 and C++17.

---

## Features

| Feature | Status |
|---|---|
| Enable / disable visibility | ✅ |
| Automatic nearby-user discovery (UDP broadcast) | ✅ |
| Real-time messaging (TCP sockets) | ✅ |
| Persistent chat history (file) | ✅ |
| History reloaded on application restart | ✅ |

---

## Requirements

- Qt 5.12+ **or** Qt 6.x  
- `Qt Network` module  
- `Qt Widgets` module  
- C++17-capable compiler (MSVC 2019+, GCC 7+, Clang 6+)  
- CMake 3.16+ **or** qmake (included with Qt)

---

## Build Instructions

### Using Qt Creator (easiest)

1. Open **Qt Creator**
2. `File → Open File or Project…` → select `LANChat.pro`
3. Choose a Desktop kit (Qt 5 or Qt 6)
4. Press **Ctrl+R** (Build & Run)

### Using qmake on the command line

```bash
# From the LANChat/ directory:
mkdir build && cd build
qmake ../LANChat.pro
make          # Linux / macOS
# or
nmake         # Windows (MSVC Developer Command Prompt)
# or
mingw32-make  # Windows (MinGW)
```

The executable will be in `build/` (Linux/macOS) or `build/release/` (Windows).

---

## Usage

1. **Launch** the application on two or more machines connected to the same WiFi network.
2. **Set your username** — type a name in the "Identity" box and click **Set Name**.
3. **Go online** — check the **Visible (Online)** checkbox.  
   Your name starts broadcasting on the LAN every 2 seconds.
4. **Discover peers** — other visible users appear automatically in the **Nearby Users** list within a few seconds.
5. **Chat** — click a peer's name to open a conversation, type a message, and press **Enter** or **Send**.
6. Chat history is saved to `chat_history.txt` in the working directory.  
   It is reloaded automatically the next time you open a conversation with the same peer.

---

## Project Structure

```
LANChat/
├── LANChat.pro             Qt project file
├── README.md               This file
├── chat_history.txt        Auto-created when first message is sent
│
├── include/
│   ├── DiscoveryManager.h  UDP peer-discovery interface
│   ├── ChatManager.h       TCP messaging interface
│   ├── ChatHistory.h       File-persistence interface
│   └── MainWindow.h        Main window interface
│
└── src/
    ├── main.cpp            Application entry point
    ├── MainWindow.cpp      Main window implementation & UI wiring
    ├── DiscoveryManager.cpp UDP broadcast & peer tracking
    ├── ChatManager.cpp     TCP server + outgoing connections
    └── ChatHistory.cpp     Read/write chat_history.txt
```

---

## Architecture

### Peer Discovery — UDP Broadcast (port 45454)

```
Every 2 seconds (while Visible):
  User A  ──── "DISCOVER:Alice:45455" ────►  (broadcast)
                                              └── User B receives, adds Alice to list

When going offline:
  User A  ──── "LEAVE:Alice" ─────────────►  (broadcast)
                                              └── User B removes Alice from list

Timeout safety net:
  If no heartbeat for 7 s → peer is considered offline
```

**Message format:**  
`DISCOVER:<username>:<tcpPort>` — announce presence  
`LEAVE:<username>` — graceful disconnect

### Messaging — TCP (port 45455 by default)

Each user runs a `QTcpServer`. When User A sends a message to User B:

1. A opens a `QTcpSocket` → connects to B's IP:port.
2. Sends the line: `Alice|Hello!\n`
3. B receives, parses, emits `messageReceived("Alice", "Hello!")`.
4. The socket is kept open for subsequent messages to the same peer.

**Line protocol:** `<senderUsername>|<message text>\n`  
The pipe `|` separator ensures usernames containing `:` are handled safely.

### Chat History — Plain Text File

`chat_history.txt` stores one record per line:

```
2024-05-20 14:32:01|Bob|Alice|Hello there!
2024-05-20 14:32:05|Bob|Bob|Hi Alice!
```

Columns (separated by `|`): **timestamp | peer | sender | message**

When a conversation is opened, only lines matching the selected peer are loaded and displayed.

---

## Known Limitations (Acceptable for Prototype)

- `waitForConnected(3000)` blocks the UI thread for up to 3 s if a peer is unreachable.  
  This can be made fully async in a production version using `QTcpSocket::connected` signal.
- UDP broadcast does not cross router boundaries; all users must be on the **same subnet**.
- No encryption or authentication — intended for trusted LAN use only.
