/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "UiUtils/FollowedThemeWatcher.h"

#include <QDebug>
#include <QFileInfo>

namespace UiUtils {

FollowedThemeWatcher::FollowedThemeWatcher(QObject *parent)
    : QObject(parent)
{
    connect(&m_files, &QFileSystemWatcher::fileChanged, this, &FollowedThemeWatcher::read);
}

void FollowedThemeWatcher::setPath(const QString &path)
{
    if (path == m_path)
        return;
    m_path = path;
    if (!m_files.files().isEmpty())
        m_files.removePaths(m_files.files());
    if (!m_path.isEmpty())
        read();
}

QString FollowedThemeWatcher::path() const
{
    return m_path;
}

void FollowedThemeWatcher::read()
{
    // Editors replace the file when saving it, which drops it from the watcher
    if (QFileInfo::exists(m_path) && !m_files.files().contains(m_path))
        m_files.addPath(m_path);
    const ThemeProfiles::ParseResult result = ThemeProfiles::importFile(m_path);
    if (!result.profile) {
        qWarning() << "The followed theme" << m_path << "could not be read:" << result.error;
        return;
    }
    emit profileRead(*result.profile);
}

}
