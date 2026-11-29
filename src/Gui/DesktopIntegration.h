/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QObject>
#include <QPixmap>
#include <QString>

#include "UiUtils/ActivationToken.h"
#include "UiUtils/DesktopFeedback.h"

class QIcon;
class QSystemTrayIcon;
class QWidget;

namespace Gui {

/** @short The main window's presence on the Plasma desktop

Owns the system tray icon, the unread count on the task manager entry and the
activation token which lets a window shown for a request come to the front.
MainWindow decides what to show; this controller shows it.
*/
class DesktopIntegration : public QObject {
  Q_OBJECT
public:
  /** @short What the tray icon shows */
  struct TrayState {
    bool offline = false;
    int unread = 0;
    /** Whether the unread count is known and worth showing */
    bool showCount = false;
    QString profileName;
    /** Whether the panel's symbolic icon replaces the painted count */
    bool symbolic = false;
  };

  /** @arg window is the main window, which also becomes the parent */
  explicit DesktopIntegration(QWidget *window);
  ~DesktopIntegration() override;

  /** @short Keep the activation token of a request for the next window shown */
  void handOverToken(const QString &token);
  bool hasPendingToken() const;
  /** @short Show and raise @arg window, spending a pending activation token */
  void activate(QWidget *window);

  /** @short Create or remove the tray icon as the setting asks

  The icon is only created when the desktop has a system tray. Whether closing
  the window quits follows the background setting, not the tray icon.
  */
  void applyTraySetting(bool show);
  void removeTray();
  bool hasTray() const;
  bool hasVisibleTray() const;
  /** @short Show a warning from the tray icon, if it is visible */
  void showTrayMessage(const QString &title, const QString &text);
  void updateTray(const TrayState &state);

  static QString trayToolTip(const TrayState &state);
  static QString symbolicIconName(const TrayState &state);
  /** @short @arg baseIcon at tray size, with the unread count painted on it */
  static QPixmap countPixmap(const QIcon &baseIcon, const TrayState &state);

  /** @short Show @arg unread on the task manager entry, unless turned off */
  void publishUnreadCount(int unread);
  /** The count last sent to the task manager, or -1 when none was sent */
  int shownUnreadCount() const;

  /** Whether closing the main window keeps the application running */
  static bool runsInBackground();

signals:
  /** A new tray icon exists; it shows nothing until updateTray() */
  void trayCreated();

private:
  void createTray();

  QWidget *m_window;
  QSystemTrayIcon *m_trayIcon = nullptr;
  UiUtils::ActivationToken m_activationToken;
  UiUtils::DesktopFeedback::UnreadBadge m_unreadBadge;
};

} // namespace Gui
