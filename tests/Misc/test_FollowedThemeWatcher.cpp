/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <cstdio>

#include "UiUtils/FollowedThemeWatcher.h"
#include "UiUtils/Theme.h"
#include "UiUtils/ThemeProfiles.h"

using namespace UiUtils;

namespace {

QByteArray profileJson(const QString &name, const QString &tint) {
  Theme::Values values = Theme::defaults();
  values.insert(QStringLiteral("PaneTint"), tint);
  return ThemeProfiles::toJson(ThemeProfiles::fromValues(name, values));
}

// Written in place, as a program which does not replace the file would
void writeInPlace(const QString &path, const QByteArray &bytes) {
  QFile file(path);
  QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
  QVERIFY(file.write(bytes) == bytes.size());
  file.close();
}

QString lastName(const QSignalSpy &spy) {
  return spy.last().at(0).value<ThemeProfiles::Profile>().name;
}

} // namespace

class FollowedThemeWatcherTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(m_dir.isValid());
    m_path = m_dir.filePath(QStringLiteral("followed.json"));
    writeInPlace(m_path, profileJson(QStringLiteral("First"),
                                     QStringLiteral("AllPanes")));
  }

  void followsOnStart() {
    FollowedThemeWatcher watcher;
    QSignalSpy spy(&watcher, &FollowedThemeWatcher::profileRead);
    watcher.setPath(m_path);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(lastName(spy), QStringLiteral("First"));
    QCOMPARE(watcher.path(), m_path);
  }

  void missingFileReportsNothing() {
    FollowedThemeWatcher watcher;
    QSignalSpy spy(&watcher, &FollowedThemeWatcher::profileRead);
    watcher.setPath(m_dir.filePath(QStringLiteral("absent.json")));
    QCOMPARE(spy.count(), 0);
  }

  void followsChanges() {
    FollowedThemeWatcher watcher;
    QSignalSpy spy(&watcher, &FollowedThemeWatcher::profileRead);
    watcher.setPath(m_path);
    QCOMPARE(spy.count(), 1);
    writeInPlace(m_path, profileJson(QStringLiteral("Second"),
                                     QStringLiteral("ActivePane")));
    QTRY_COMPARE(lastName(spy), QStringLiteral("Second"));
  }

  void invalidFileKeepsAppearance() {
    FollowedThemeWatcher watcher;
    QSignalSpy spy(&watcher, &FollowedThemeWatcher::profileRead);
    watcher.setPath(m_path);
    QCOMPARE(spy.count(), 1);
    writeInPlace(m_path, QByteArrayLiteral("{ not a theme profile"));
    QTest::qWait(300);
    QCOMPARE(spy.count(), 1);
    writeInPlace(m_path,
                 profileJson(QStringLiteral("Third"), QStringLiteral("None")));
    QTRY_COMPARE(lastName(spy), QStringLiteral("Third"));
  }

  void deletedFileKeepsAppearance() {
    FollowedThemeWatcher watcher;
    QSignalSpy spy(&watcher, &FollowedThemeWatcher::profileRead);
    const QString path = m_dir.filePath(QStringLiteral("deleted.json"));
    writeInPlace(
        path, profileJson(QStringLiteral("Deleted"), QStringLiteral("None")));
    watcher.setPath(path);
    QCOMPARE(spy.count(), 1);
    QVERIFY(QFile::remove(path));
    QTest::qWait(300);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(watcher.path(), path);
  }

  void atomicSaveStillFollowed() {
    FollowedThemeWatcher watcher;
    QSignalSpy spy(&watcher, &FollowedThemeWatcher::profileRead);
    const QString path = m_dir.filePath(QStringLiteral("atomic.json"));
    writeInPlace(path,
                 profileJson(QStringLiteral("Start"), QStringLiteral("None")));
    watcher.setPath(path);
    QCOMPARE(spy.count(), 1);

    // Editors save by replacing the file, which drops it from the watcher
    const QByteArray replacement =
        profileJson(QStringLiteral("Fourth"), QStringLiteral("AllPanes"));
    const QString temporary = path + QStringLiteral(".tmp");
    writeInPlace(temporary, replacement);
    QCOMPARE(std::rename(temporary.toLocal8Bit().constData(),
                         path.toLocal8Bit().constData()),
             0);
    QTRY_COMPARE(lastName(spy), QStringLiteral("Fourth"));
    const qsizetype afterSave = spy.count();

    // The replaced file is still followed
    writeInPlace(path,
                 profileJson(QStringLiteral("Fifth"), QStringLiteral("None")));
    QTRY_COMPARE(lastName(spy), QStringLiteral("Fifth"));
    QVERIFY(spy.count() > afterSave);
  }

  void samePathChangesNothing() {
    FollowedThemeWatcher watcher;
    QSignalSpy spy(&watcher, &FollowedThemeWatcher::profileRead);
    watcher.setPath(m_path);
    QCOMPARE(spy.count(), 1);
    watcher.setPath(m_path);
    QCOMPARE(spy.count(), 1);
  }

  void stopFollowingWithEmptyPath() {
    FollowedThemeWatcher watcher;
    QSignalSpy spy(&watcher, &FollowedThemeWatcher::profileRead);
    watcher.setPath(m_path);
    QCOMPARE(spy.count(), 1);
    watcher.setPath(QString());
    QVERIFY(watcher.path().isEmpty());
    writeInPlace(m_path, profileJson(QStringLiteral("Sixth"),
                                     QStringLiteral("ActivePane")));
    QTest::qWait(300);
    QCOMPARE(spy.count(), 1);
  }

private:
  QTemporaryDir m_dir;
  QString m_path;
};

QTEST_GUILESS_MAIN(FollowedThemeWatcherTest)
#include "test_FollowedThemeWatcher.moc"
