#include "ChatHistory.h"

#include <QFile>
#include <QTextStream>
#include <QDateTime>

// ─────────────────────────────────────────────────────────────────────────────
ChatHistory::ChatHistory(const QString& filePath)
    : m_filePath(filePath)
{}

// ─────────────────────────────────────────────────────────────────────────────
void ChatHistory::saveMessage(const QString& peerName,
                              const QString& senderName,
                              const QString& message)
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return;

    QTextStream out(&file);

    // Format:  <timestamp>|<peer>|<sender>|<message>
    // We sanitise the message by replacing any literal '|' and newlines
    // so the fixed-column format is never broken.
    QString safeMessage = message;
    safeMessage.replace('|',  "\\|");
    safeMessage.replace('\n', " ");
    safeMessage.replace('\r', "");

    const QString timestamp =
        QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

    out << timestamp << '|' << peerName << '|' << senderName
        << '|' << safeMessage << '\n';
}

// ─────────────────────────────────────────────────────────────────────────────
QStringList ChatHistory::loadHistory(const QString& peerName) const
{
    QStringList result;

    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return result;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString rawLine = in.readLine().trimmed();
        if (rawLine.isEmpty()) continue;

        // Columns: timestamp | peer | sender | message
        const QStringList cols = rawLine.split('|');
        if (cols.size() < 4) continue;

        const QString& storedPeer = cols[1];
        if (storedPeer != peerName) continue;

        // Build a readable display line
        // Timestamp is "yyyy-MM-dd HH:mm:ss" — we just show "HH:mm"
        const QString shortTime = cols[0].length() >= 16
                                  ? cols[0].mid(11, 5)
                                  : cols[0];
        const QString& sender  = cols[2];
        // Rejoin in case the message itself contained '|' (escaped as \|)
        QString message = cols.mid(3).join('|');
        message.replace("\\|", "|"); // unescape

        result << QString("[%1] [%2]: %3").arg(shortTime, sender, message);
    }

    return result;
}
