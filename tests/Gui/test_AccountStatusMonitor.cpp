/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QSignalSpy>
#include <QTest>

#include "Common/AccountStatus.h"
#include "Gui/AccountStatusMonitor.h"

using Common::AccountStatusKind;
using Common::AccountStatusTracker;
using Gui::AccountStatusMonitor;

class TestAccountStatusMonitor : public QObject {
  Q_OBJECT
private slots:
  void init();
  void cleanup();
  void testConnectingAndConnected();
  void testOneClosingConnectionKeepsAccountConnected();
  void testDisconnectedBecomesIdle();
  void testDisconnectKeepsOfflineAndErrors();
  void testOfflineDoesNotHideErrors();
  void testNetworkErrorAndAuthFailedCarryDetail();
  void testActiveAccountAuthRequestIgnored();
  void testAuthRequestAfterFailureWaitsForUser();
  void testAuthRequestAsksForStoredPassword();
  void testReconnectRecordedAndRetryAnnounced();
  void testReconnectWithoutErrorNotAnnounced();
  void testForgetConnectionsStartsAfresh();

private:
  AccountStatusTracker *m_tracker = nullptr;
  AccountStatusMonitor *m_monitor = nullptr;
  QString m_active;
};

static const QString account = QStringLiteral("work");

void TestAccountStatusMonitor::init() {
  m_tracker = new AccountStatusTracker(this);
  m_monitor = new AccountStatusMonitor(m_tracker, this);
  m_active = QStringLiteral("home");
  m_monitor->setActiveAccount([this]() { return m_active; });
}

void TestAccountStatusMonitor::cleanup() {
  delete m_monitor;
  m_monitor = nullptr;
  delete m_tracker;
  m_tracker = nullptr;
}

void TestAccountStatusMonitor::testConnectingAndConnected() {
  m_monitor->updateConnection(account, 1,
                              Imap::CONN_STATE_CONNECTED_PRETLS_PRECAPS);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::Connecting);
  m_monitor->updateConnection(account, 1, Imap::CONN_STATE_AUTHENTICATED);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::Connected);
}

void TestAccountStatusMonitor::testOneClosingConnectionKeepsAccountConnected() {
  m_monitor->updateConnection(account, 1, Imap::CONN_STATE_AUTHENTICATED);
  m_monitor->updateConnection(account, 2, Imap::CONN_STATE_AUTHENTICATED);
  m_monitor->updateConnection(account, 2, Imap::CONN_STATE_LOGOUT);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::Connected);
  QCOMPARE(m_monitor->connections(account).count(), 1);
}

void TestAccountStatusMonitor::testDisconnectedBecomesIdle() {
  m_monitor->updateConnection(account, 1, Imap::CONN_STATE_AUTHENTICATED);
  m_monitor->updateConnection(account, 1, Imap::CONN_STATE_LOGOUT);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::Idle);
}

void TestAccountStatusMonitor::testDisconnectKeepsOfflineAndErrors() {
  m_monitor->updateConnection(account, 1, Imap::CONN_STATE_AUTHENTICATED);
  m_monitor->goOffline(account);
  m_monitor->updateConnection(account, 1, Imap::CONN_STATE_LOGOUT);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::Offline);

  m_monitor->updateConnection(account, 2, Imap::CONN_STATE_AUTHENTICATED);
  m_monitor->reportNetworkError(account, QStringLiteral("gone"));
  m_monitor->updateConnection(account, 2, Imap::CONN_STATE_NONE);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::NetworkError);
}

void TestAccountStatusMonitor::testOfflineDoesNotHideErrors() {
  m_monitor->reportAuthFailed(account, QStringLiteral("bad password"));
  m_monitor->goOffline(account);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::AuthFailed);
}

void TestAccountStatusMonitor::testNetworkErrorAndAuthFailedCarryDetail() {
  m_monitor->reportNetworkError(account, QStringLiteral("timed out"));
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::NetworkError);
  QCOMPARE(m_tracker->status(account).detail, QStringLiteral("timed out"));
  m_monitor->reportAuthFailed(account, QStringLiteral("rejected"));
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::AuthFailed);
  QCOMPARE(m_tracker->status(account).detail, QStringLiteral("rejected"));
}

void TestAccountStatusMonitor::testActiveAccountAuthRequestIgnored() {
  QSignalSpy needed(m_monitor, &AccountStatusMonitor::storedPasswordNeeded);
  m_active = account;
  m_monitor->reportAuthFailed(account, QStringLiteral("rejected"));
  m_monitor->handleAuthRequest(account);
  QCOMPARE(needed.count(), 0);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::AuthFailed);
}

void TestAccountStatusMonitor::testAuthRequestAfterFailureWaitsForUser() {
  QSignalSpy needed(m_monitor, &AccountStatusMonitor::storedPasswordNeeded);
  m_monitor->reportAuthFailed(account, QStringLiteral("rejected"));
  m_monitor->handleAuthRequest(account);
  QCOMPARE(needed.count(), 0);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::AuthRequired);
  QCOMPARE(m_tracker->status(account).detail, QStringLiteral("rejected"));
}

void TestAccountStatusMonitor::testAuthRequestAsksForStoredPassword() {
  QSignalSpy needed(m_monitor, &AccountStatusMonitor::storedPasswordNeeded);
  m_monitor->handleAuthRequest(account);
  QCOMPARE(needed.count(), 1);
  QCOMPARE(needed.first().first().toString(), account);
}

void TestAccountStatusMonitor::testReconnectRecordedAndRetryAnnounced() {
  QSignalSpy retry(m_monitor, &AccountStatusMonitor::retryScheduled);
  m_monitor->reportNetworkError(account, QStringLiteral("gone"));
  const QDateTime before = QDateTime::currentDateTime();
  m_monitor->scheduleReconnect(account, 30000);
  const QDateTime at = m_monitor->reconnectAt(account);
  QVERIFY(at.isValid());
  QVERIFY(at >= before.addMSecs(30000));
  QCOMPARE(retry.count(), 1);
  m_monitor->clearReconnect(account);
  QVERIFY(!m_monitor->reconnectAt(account).isValid());
}

void TestAccountStatusMonitor::testReconnectWithoutErrorNotAnnounced() {
  QSignalSpy retry(m_monitor, &AccountStatusMonitor::retryScheduled);
  m_monitor->scheduleReconnect(account, 1000);
  QVERIFY(m_monitor->reconnectAt(account).isValid());
  QCOMPARE(retry.count(), 0);
}

void TestAccountStatusMonitor::testForgetConnectionsStartsAfresh() {
  m_monitor->updateConnection(account, 1, Imap::CONN_STATE_AUTHENTICATED);
  QCOMPARE(m_monitor->connections(account).count(), 1);
  m_monitor->forgetConnections(account);
  QCOMPARE(m_monitor->connections(account).count(), 0);
  m_monitor->updateConnection(account, 1,
                              Imap::CONN_STATE_CONNECTED_PRETLS_PRECAPS);
  QCOMPARE(m_tracker->status(account).kind, AccountStatusKind::Connecting);
}

QTEST_GUILESS_MAIN(TestAccountStatusMonitor)
#include "test_AccountStatusMonitor.moc"
