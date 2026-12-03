/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QFileSystemWatcher>
#include <QMetaType>
#include <QObject>
#include <QString>

#include "UiUtils/ThemeProfiles.h"

Q_DECLARE_METATYPE(UiUtils::ThemeProfiles::Profile)

namespace UiUtils {

/** @short Read the theme profile file which the user follows, on start and each
time it changes

The file is a profile written by Plasma Impresario or by Plasma Opus. A file
which is missing or invalid reports nothing, so the appearance in use stays as
it is; the reason is logged. The watcher does not watch the file's directory, so
a file which does not exist when it is followed is not picked up if it appears
later.
*/
class FollowedThemeWatcher : public QObject {
  Q_OBJECT
public:
  explicit FollowedThemeWatcher(QObject *parent = nullptr);

  /** @short Follow the profile file at @arg path and read it now; an empty path
   * stops following */
  void setPath(const QString &path);
  QString path() const;

signals:
  /** @short A valid profile was read, on start or after the file changed */
  void profileRead(const UiUtils::ThemeProfiles::Profile &profile);

private:
  void read();

  QFileSystemWatcher m_files;
  QString m_path;
};

} // namespace UiUtils
