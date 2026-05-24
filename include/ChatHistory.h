#pragma once

#include <QString>
#include <QStringList>

/**
 * ChatHistory
 *
 * Persists chat messages to a plain-text file.
 *
 * File format (one message per line, fields separated by '|'):
 *   <ISO-timestamp>|<peerUsername>|<senderUsername>|<message text>
 *
 * Example:
 *   2024-05-20 14:32:01|Alice|Bob|Hello there!
 *   2024-05-20 14:32:05|Alice|Alice|Hi Bob!
 *
 * "peerUsername" is the other party in the conversation — used to filter
 * history when opening a specific chat window.
 */
class ChatHistory
{
public:
    explicit ChatHistory(const QString& filePath = "chat_history.txt");

    /**
     * Append one message to the history file.
     * @param peerName   The peer the conversation belongs to.
     * @param senderName Who sent the message (local user or peer).
     * @param message    The message text.
     */
    void saveMessage(const QString& peerName,
                     const QString& senderName,
                     const QString& message);

    /**
     * Return all lines that belong to a conversation with @p peerName.
     * Each returned string is already formatted for display:
     *   "[HH:mm] [SenderName]: message"
     */
    QStringList loadHistory(const QString& peerName) const;

private:
    QString m_filePath;
};
