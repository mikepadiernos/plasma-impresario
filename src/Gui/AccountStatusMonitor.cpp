/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "AccountStatusMonitor.h"

#include "Common/AccountStatus.h"
#include "Imap/Model/Model.h"
#include "Imap/Model/NetworkWatcher.h"

namespace Gui {

using Common::AccountStatusKind;
using Common::AccountStatusTracker;

AccountStatusMonitor::AccountStatusMonitor(AccountStatusTracker *tracker,
                                           QObject *parent)
    : QObject(parent), m_tracker(tracker) {
  Q_ASSERT(m_tracker);
}

void AccountStatusMonitor::setActiveAccount(
    std::function<QString()> activeAccount) {
  m_activeAccount = std::move(activeAccount);
}

void AccountStatusMonitor::watch(const QString &accountId,
                                 Imap::Mailbox::Model *model,
                                 Imap::Mailbox::NetworkWatcher *watcher,
                                 QObject *context) {
  Q_ASSERT(model);
  Q_ASSERT(context);
  using Imap::Mailbox::Model;
  forgetConnections(accountId);
  connect(model, &Model::connectionStateChanged, context,
          [this, accountId](const uint connection,
                            const Imap::ConnectionState state) {
            updateConnection(accountId, connection, state);
          });
  connect(model, &Model::networkPolicyOffline, context,
          [this, accountId]() { goOffline(accountId); });
  if (watcher) {
    using Imap::Mailbox::NetworkWatcher;
    connect(watcher, &NetworkWatcher::reconnectAttemptScheduled, context,
            [this, accountId](const int timeout) {
              scheduleReconnect(accountId, timeout);
            });
    connect(watcher, &NetworkWatcher::resetReconnectState, context,
            [this, accountId]() { clearReconnect(accountId); });
  }
  connect(model, &Model::networkError, context,
          [this, accountId](const QString &message) {
            reportNetworkError(accountId, message);
          });
  connect(model, &Model::authAttemptFailed, context,
          [this, accountId](const QString &message) {
            reportAuthFailed(accountId, message);
          });
  connect(
      model, &Model::authRequested, context,
      [this, accountId]() { handleAuthRequest(accountId); },
      Qt::QueuedConnection);
}

Imap::Mailbox::ConnectionStates &
AccountStatusMonitor::connections(const QString &accountId) {
  return m_connections[accountId];
}

void AccountStatusMonitor::forgetConnections(const QString &accountId) {
  m_connections.remove(accountId);
}

void AccountStatusMonitor::updateConnection(const QString &accountId,
                                            const uint connection,
                                            const Imap::ConnectionState state) {
  using Summary = Imap::Mailbox::ConnectionStates::Summary;
  Imap::Mailbox::ConnectionStates &states = m_connections[accountId];
  states.update(connection, state);
  const AccountStatusKind current = m_tracker->status(accountId).kind;
  switch (states.summary()) {
  case Summary::Disconnected:
    // Going offline and losing the connection say so themselves, and keep
    // saying it
    if (current != AccountStatusKind::Offline &&
        !AccountStatusTracker::needsAttention(current))
      m_tracker->setStatus(accountId, AccountStatusKind::Idle);
    break;
  case Summary::Connecting:
    m_tracker->setStatus(accountId, AccountStatusKind::Connecting);
    break;
  case Summary::Connected:
    m_tracker->setStatus(accountId, AccountStatusKind::Connected);
    break;
  }
}

void AccountStatusMonitor::goOffline(const QString &accountId) {
  if (!AccountStatusTracker::needsAttention(m_tracker->status(accountId).kind))
    m_tracker->setStatus(accountId, AccountStatusKind::Offline);
}

void AccountStatusMonitor::reportNetworkError(const QString &accountId,
                                              const QString &message) {
  m_tracker->setStatus(accountId, AccountStatusKind::NetworkError, message);
}

void AccountStatusMonitor::reportAuthFailed(const QString &accountId,
                                            const QString &message) {
  m_tracker->setStatus(accountId, AccountStatusKind::AuthFailed, message);
}

void AccountStatusMonitor::handleAuthRequest(const QString &accountId) {
  // The window asks for the password of the account it shows
  if (m_activeAccount && accountId == m_activeAccount())
    return;
  const Common::AccountStatus status = m_tracker->status(accountId);
  if (status.kind == AccountStatusKind::AuthFailed)
    m_tracker->setStatus(accountId, AccountStatusKind::AuthRequired,
                         status.detail);
  else
    emit storedPasswordNeeded(accountId);
}

void AccountStatusMonitor::scheduleReconnect(const QString &accountId,
                                             const int timeout) {
  m_reconnectAt.insert(accountId,
                       QDateTime::currentDateTime().addMSecs(timeout));
  if (m_tracker->status(accountId).kind == AccountStatusKind::NetworkError)
    emit retryScheduled(accountId);
}

QDateTime AccountStatusMonitor::reconnectAt(const QString &accountId) const {
  return m_reconnectAt.value(accountId);
}

void AccountStatusMonitor::clearReconnect(const QString &accountId) {
  m_reconnectAt.remove(accountId);
}

} // namespace Gui
