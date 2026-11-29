/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QApplication>
#include <QIcon>
#include <QImage>
#include <QPixmap>
#include <QStandardPaths>
#include <QSystemTrayIcon>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

#include <KSharedConfig>

#include "Gui/DesktopIntegration.h"
#include "UiUtils/BackgroundRunning.h"
#include "UiUtils/DesktopFeedback.h"

using Gui::DesktopIntegration;

class DesktopIntegrationTest : public QObject {
  Q_OBJECT

private:
  static KSharedConfigPtr config() {
    return KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
  }

private slots:
  void trayToolTip_data() {
    QTest::addColumn<QString>("profile");
    QTest::addColumn<bool>("offline");
    QTest::addColumn<bool>("showCount");
    QTest::addColumn<int>("unread");
    QTest::addColumn<QString>("expected");

    QTest::newRow("plain") << QString() << false << false << 0
                           << QStringLiteral("Plasma Impresario");
    QTest::newRow("profile") << QStringLiteral("work") << false << false << 0
                             << QStringLiteral("Plasma Impresario [work]");
    QTest::newRow("unread")
        << QString() << false << true << 3
        << QStringLiteral("Plasma Impresario - 3 unread message(s)");
    QTest::newRow("offline") << QStringLiteral("work") << true << false << 0
                             << QStringLiteral(
                                    "Plasma Impresario [work] - offline");
    // A known count is still worth more than the offline note
    QTest::newRow("offline with unread")
        << QString() << true << true << 2
        << QStringLiteral("Plasma Impresario - 2 unread message(s)");
  }

  void trayToolTip() {
    QFETCH(QString, profile);
    QFETCH(bool, offline);
    QFETCH(bool, showCount);
    QFETCH(int, unread);
    QFETCH(QString, expected);
    DesktopIntegration::TrayState state;
    state.profileName = profile;
    state.offline = offline;
    state.showCount = showCount;
    state.unread = unread;
    QCOMPARE(DesktopIntegration::trayToolTip(state), expected);
  }

  void symbolicIconName() {
    DesktopIntegration::TrayState state;
    QCOMPARE(DesktopIntegration::symbolicIconName(state),
             QStringLiteral("mail-message"));
    state.showCount = true;
    state.unread = 4;
    QCOMPARE(DesktopIntegration::symbolicIconName(state),
             QStringLiteral("mail-unread-new"));
    state.offline = true;
    QCOMPARE(DesktopIntegration::symbolicIconName(state),
             QStringLiteral("network-offline"));
  }

  void countPixmap() {
    QPixmap base(32, 32);
    base.fill(Qt::white);
    const QIcon icon(base);

    DesktopIntegration::TrayState state;
    const QImage plain =
        DesktopIntegration::countPixmap(icon, state).toImage();
    QCOMPARE(plain.size(), QSize(32, 32));
    QCOMPARE(plain.convertToFormat(QImage::Format_ARGB32),
             base.toImage().convertToFormat(QImage::Format_ARGB32));

    state.showCount = true;
    state.unread = 7;
    const QImage counted =
        DesktopIntegration::countPixmap(icon, state).toImage();
    QCOMPARE(counted.size(), QSize(32, 32));
    QVERIFY(counted.convertToFormat(QImage::Format_ARGB32) !=
            plain.convertToFormat(QImage::Format_ARGB32));
  }

  void activationTokenIsSpentOnce() {
    QWidget window;
    DesktopIntegration desktop(&window);
    QVERIFY(!desktop.hasPendingToken());
    desktop.handOverToken(QStringLiteral("token-1"));
    QVERIFY(desktop.hasPendingToken());
    desktop.activate(&window);
    QVERIFY(window.isVisible());
    QVERIFY(!desktop.hasPendingToken());
    // Unacceptable tokens are not kept
    desktop.handOverToken(QStringLiteral("has space"));
    QVERIFY(!desktop.hasPendingToken());
  }

  void trayWithoutSystemTray() {
    QWidget window;
    DesktopIntegration desktop(&window);
    int created = 0;
    connect(&desktop, &DesktopIntegration::trayCreated, this,
            [&created]() { ++created; });
    desktop.applyTraySetting(true);
    QCOMPARE(desktop.hasTray(), QSystemTrayIcon::isSystemTrayAvailable());
    QCOMPARE(created, desktop.hasTray() ? 1 : 0);
    // Without a visible tray icon, messages and updates are dropped
    desktop.updateTray(DesktopIntegration::TrayState{});
    if (!desktop.hasVisibleTray())
      desktop.showTrayMessage(QStringLiteral("Title"), QStringLiteral("Text"));
    desktop.applyTraySetting(false);
    QVERIFY(!desktop.hasTray());
    QVERIFY(!desktop.hasVisibleTray());
  }

  void quitOnLastWindowFollowsBackgroundSetting() {
    QWidget window;
    DesktopIntegration desktop(&window);
    UiUtils::BackgroundRunning::setRunsInBackground(*config(), true);
    QVERIFY(DesktopIntegration::runsInBackground());
    desktop.applyTraySetting(false);
    QVERIFY(!qApp->quitOnLastWindowClosed());

    UiUtils::BackgroundRunning::setRunsInBackground(*config(), false);
    QVERIFY(!DesktopIntegration::runsInBackground());
    desktop.applyTraySetting(false);
    QVERIFY(qApp->quitOnLastWindowClosed());
  }

  void unreadCountFollowsSetting() {
    QWidget window;
    DesktopIntegration desktop(&window);
    QCOMPARE(desktop.shownUnreadCount(), -1);

    UiUtils::DesktopFeedback::setShowsUnreadCount(*config(), true);
    desktop.publishUnreadCount(5);
    QCOMPARE(desktop.shownUnreadCount(), 5);

    // Turning the count off clears it rather than leaving the last one
    UiUtils::DesktopFeedback::setShowsUnreadCount(*config(), false);
    desktop.publishUnreadCount(9);
    QCOMPARE(desktop.shownUnreadCount(), 0);

    UiUtils::DesktopFeedback::setShowsUnreadCount(*config(), true);
    desktop.publishUnreadCount(9);
    QCOMPARE(desktop.shownUnreadCount(), 9);
  }
};

int main(int argc, char **argv) {
  QTemporaryDir home;
  if (!home.isValid())
    return 1;
  qputenv("HOME", home.path().toUtf8());
  qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toUtf8());
  qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toUtf8());
  qputenv("XDG_CACHE_HOME", home.filePath(QStringLiteral("cache")).toUtf8());
  QStandardPaths::setTestModeEnabled(true);
  QApplication app(argc, argv);
  DesktopIntegrationTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "test_DesktopIntegration.moc"
