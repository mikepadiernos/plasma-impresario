/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <functional>

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QString>

#include "Imap/ConnectionState.h"
#include "Imap/Model/ConnectionStates.h"

namespace Common {
class AccountStatusTracker;
}

namespace Imap {
namespace Mailbox {
class Model;
class NetworkWatcher;
} // namespace Mailbox
} // namespace Imap

namespace Gui {

/** @short Turns what an IMAP account's model reports into its account status

Each IMAP account may keep several connections; together they make it idle,
connecting or connected. Going offline, losing the connection and failed
logins set their own status, which a closing connection does not replace.
When the server asks for a password, a background account whose login failed
waits for the user, and any other asks for the stored password through
storedPasswordNeeded(). The monitor also remembers when an account which lost
its connection tries again, for the activity log.
*/
class AccountStatusMonitor : public QObject {
  Q_OBJECT
public:
  explicit AccountStatusMonitor(Common::AccountStatusTracker *tracker,
                                QObject *parent = nullptr);

  /** @short Which account the window shows; it asks for passwords itself */
  void setActiveAccount(std::function<QString()> activeAccount);

  /** @short Follow @p model and @p watcher of @p accountId while @p context
   * lives; a new model numbers its connections afresh */
  void watch(const QString &accountId, Imap::Mailbox::Model *model,
             Imap::Mailbox::NetworkWatcher *watcher, QObject *context);

  /** @short The open connections of @p accountId */
  Imap::Mailbox::ConnectionStates &connections(const QString &accountId);
  void forgetConnections(const QString &accountId);

  void updateConnection(const QString &accountId, uint connection,
                        Imap::ConnectionState state);
  void goOffline(const QString &accountId);
  void reportNetworkError(const QString &accountId, const QString &message);
  void reportAuthFailed(const QString &accountId, const QString &message);
  void handleAuthRequest(const QString &accountId);

  /** @short @p accountId tries to connect again in @p timeout milliseconds */
  void scheduleReconnect(const QString &accountId, int timeout);
  /** @short When @p accountId tries again, invalid when it does not */
  QDateTime reconnectAt(const QString &accountId) const;
  void clearReconnect(const QString &accountId);

signals:
  /** @short @p accountId needs its stored password to log in */
  void storedPasswordNeeded(const QString &accountId);
  /** @short @p accountId, which lost its connection, will try again */
  void retryScheduled(const QString &accountId);

private:
  Common::AccountStatusTracker *m_tracker;
  std::function<QString()> m_activeAccount;
  QHash<QString, Imap::Mailbox::ConnectionStates> m_connections;
  QHash<QString, QDateTime> m_reconnectAt;
};

} // namespace Gui
