/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "DesktopIntegration.h"

#include <QAction>
#include <QApplication>
#include <QDBusConnection>
#include <QDateTime>
#include <QFont>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QIcon>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QSystemTrayIcon>
#include <QWidget>
#include <QWindow>

#include <KLocalizedString>
#include <KSharedConfig>
#include <KWindowSystem>

#include "StateColors.h"
#include "UiUtils/BackgroundRunning.h"
#include "UiUtils/IconLoader.h"

namespace Gui {

namespace {

KSharedConfigPtr applicationConfig() {
  return KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
}

} // namespace

DesktopIntegration::DesktopIntegration(QWidget *window)
    : QObject(window), m_window(window) {}

DesktopIntegration::~DesktopIntegration() { removeTray(); }

void DesktopIntegration::handOverToken(const QString &token) {
  m_activationToken.handOver(token, QDateTime::currentDateTimeUtc());
}

bool DesktopIntegration::hasPendingToken() const {
  return m_activationToken.isPending();
}

void DesktopIntegration::activate(QWidget *window) {
  window->setVisible(true);
  window->raise();
  window->activateWindow();
  const QString token = m_activationToken.take(QDateTime::currentDateTimeUtc());
  QWindow *handle = window->windowHandle();
  if (!handle)
    return;
  if (!token.isEmpty()) {
    if (KWindowSystem::isPlatformWayland()) {
      KWindowSystem::setCurrentXdgActivationToken(token);
    } else if (KWindowSystem::isPlatformX11()) {
      // KWindowSystem reads the startup ID of a request handled by a running
      // instance from the environment
      qputenv("DESKTOP_STARTUP_ID", token.toLatin1());
      KWindowSystem::updateStartupId(handle);
      qunsetenv("DESKTOP_STARTUP_ID");
    }
  }
  // Without a token, Plasma may only mark the window as wanting attention
  // instead of raising it
  KWindowSystem::activateWindow(handle);
}

void DesktopIntegration::applyTraySetting(bool show) {
  if (show && !m_trayIcon && QSystemTrayIcon::isSystemTrayAvailable()) {
    createTray();
  } else if (!show && m_trayIcon) {
    removeTray();
  }
  // Only running in the background keeps the application alive without a
  // window, not the tray icon alone
  qApp->setQuitOnLastWindowClosed(!runsInBackground());
}

void DesktopIntegration::createTray() {
  if (m_trayIcon)
    return;

  m_trayIcon = new QSystemTrayIcon(this);

  QAction *showAction = new QAction(
      i18nc("@action:inmenu", "&Show Plasma Impresario"), m_trayIcon);
  connect(showAction, &QAction::triggered, this,
          [this]() { activate(m_window); });
  // Quitting ends every background task, also while the window is closed
  QAction *quitAction =
      new QAction(i18nc("@action:inmenu", "&Quit"), m_trayIcon);
  connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);

  QMenu *trayIconMenu = new QMenu(m_window);
  trayIconMenu->addAction(showAction);
  trayIconMenu->addSeparator();
  trayIconMenu->addAction(quitAction);
  m_trayIcon->setContextMenu(trayIconMenu);

  // QMenu cannot be a child of QSystemTrayIcon, and the menu goes with the
  // icon rather than staying in the window's scope
  connect(m_trayIcon, &QObject::destroyed, trayIconMenu, &QObject::deleteLater);

  connect(m_trayIcon, &QSystemTrayIcon::activated, this,
          [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason != QSystemTrayIcon::Trigger)
              return;
            m_window->setVisible(!m_window->isVisible());
            if (m_window->isVisible())
              activate(m_window);
          });
  emit trayCreated();
  m_trayIcon->setVisible(true);
  m_trayIcon->show();
}

void DesktopIntegration::removeTray() {
  delete m_trayIcon;
  m_trayIcon = nullptr;
}

bool DesktopIntegration::hasTray() const { return m_trayIcon; }

bool DesktopIntegration::hasVisibleTray() const {
  return m_trayIcon && m_trayIcon->isVisible();
}

void DesktopIntegration::showTrayMessage(const QString &title,
                                         const QString &text) {
  if (hasVisibleTray())
    m_trayIcon->showMessage(title, text, QSystemTrayIcon::Warning, 3333);
}

QString DesktopIntegration::trayToolTip(const TrayState &state) {
  QString tooltip =
      state.profileName.isEmpty()
          ? QStringLiteral("Plasma Impresario")
          : QStringLiteral("Plasma Impresario [%1]").arg(state.profileName);
  if (state.showCount) {
    //: This is a tooltip for the tray icon. It will be prefixed by something
    //: like "Trojita" or "Trojita [work]"
    //~ singular %n unread message
    //~ plural %n unread messages
    tooltip += QCoreApplication::translate(
        "Gui::MainWindow", " - %n unread message(s)", nullptr, state.unread);
  } else if (state.offline) {
    //: A tooltip suffix when offline. The prefix is something like "Trojita" or
    //: "Trojita [work]"
    tooltip += QCoreApplication::translate("Gui::MainWindow", " - offline");
  }
  return tooltip;
}

QString DesktopIntegration::symbolicIconName(const TrayState &state) {
  if (state.offline)
    return QStringLiteral("network-offline");
  return state.showCount ? QStringLiteral("mail-unread-new")
                         : QStringLiteral("mail-message");
}

QPixmap DesktopIntegration::countPixmap(const QIcon &baseIcon,
                                        const TrayState &state) {
  QPixmap pixmap = baseIcon.pixmap(
      QSize(32, 32), state.offline ? QIcon::Disabled : QIcon::Normal);
  if (!state.showCount || pixmap.isNull())
    return pixmap;

  QFont f;
  f.setPixelSize(pixmap.height() * 0.59);
  f.setWeight(QFont::Bold);

  QString text = QString::number(state.unread);
  QFontMetrics fm(f);
  if (state.unread > 666) {
    // You just have too many messages.
    text = QStringLiteral("🐮");
    fm = QFontMetrics(f);
  } else if (fm.horizontalAdvance(text) > pixmap.width()) {
    f.setPixelSize(f.pixelSize() * pixmap.width() / fm.horizontalAdvance(text));
    fm = QFontMetrics(f);
  }

  QRect boundingRect = fm.tightBoundingRect(text);
  boundingRect.setWidth(boundingRect.width() + 2);
  boundingRect.setHeight(boundingRect.height() + 2);
  boundingRect.moveCenter(QPoint(pixmap.width() / 2, pixmap.height() / 2));
  boundingRect = boundingRect.intersected(pixmap.rect());

  QPainterPath path;
  path.addText(boundingRect.bottomLeft(), f, text);

  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(QColor(255, 255, 255, 180));
  painter.setBrush(state.offline
                       ? StateColors::text(StateColors::State::Negative)
                       : QColor(Qt::black));
  painter.drawPath(path);
  return pixmap;
}

void DesktopIntegration::updateTray(const TrayState &state) {
  if (!m_trayIcon)
    return;
  m_trayIcon->setToolTip(trayToolTip(state));
  if (state.symbolic) {
    // The panel colours a symbolic icon as it does the other tray icons; the
    // count is in the tooltip
    m_trayIcon->setIcon(
        UiUtils::SymbolicIcon::fromTheme(symbolicIconName(state)));
  } else {
    m_trayIcon->setIcon(QIcon(countPixmap(qApp->windowIcon(), state)));
  }
}

void DesktopIntegration::publishUnreadCount(int unread) {
  namespace DesktopFeedback = UiUtils::DesktopFeedback;
  // Turning the setting off hides the count instead of leaving the last one on
  // the task manager entry
  if (!DesktopFeedback::showsUnreadCount(*applicationConfig()))
    unread = 0;
  if (!m_unreadBadge.update(unread))
    return;
  const QString desktopFileName = QGuiApplication::desktopFileName();
  if (!desktopFileName.isEmpty())
    QDBusConnection::sessionBus().send(
        DesktopFeedback::launcherEntryUpdate(desktopFileName, unread));
}

int DesktopIntegration::shownUnreadCount() const {
  return m_unreadBadge.shown();
}

bool DesktopIntegration::runsInBackground() {
  return UiUtils::BackgroundRunning::runsInBackground(*applicationConfig());
}

} // namespace Gui
