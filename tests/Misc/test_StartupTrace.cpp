/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <memory>

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>

#ifdef Q_OS_LINUX
#include <time.h>
#endif

#include "UiUtils/StartupTrace.h"

namespace StartupTrace = UiUtils::StartupTrace;

/** @short Timing marks written for the startup benchmark, and only for it */
class StartupTraceTest : public QObject
{
    Q_OBJECT
private slots:
    void init();
    void cleanup();
    void writesNothingWithoutAFile();
    void formatsALine();
    void appendsMarksInOrder();
    void usesTheMonotonicClock();
    void marksAWindowWhenExposedAndReady();
    void marksAWindowWhichIsAlreadyExposed();

private:
    struct Mark {
        QByteArray name;
        qint64 microseconds;
        qint64 residentKiB;
    };
    QList<Mark> marks() const;

    std::unique_ptr<QTemporaryDir> m_dir;
    QString m_path;
};

void StartupTraceTest::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    QVERIFY(m_dir->isValid());
    m_path = m_dir->filePath(QStringLiteral("trace.tsv"));
    qunsetenv(StartupTrace::fileVariable);
}

void StartupTraceTest::cleanup()
{
    qunsetenv(StartupTrace::fileVariable);
}

QList<StartupTraceTest::Mark> StartupTraceTest::marks() const
{
    QList<Mark> result;
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return result;
    for (const QByteArray &row : file.readAll().split('\n')) {
        if (row.isEmpty())
            continue;
        const QList<QByteArray> fields = row.split('\t');
        if (fields.size() != 3)
            return {};
        result.append({fields[0], fields[1].toLongLong(), fields[2].toLongLong()});
    }
    return result;
}

void StartupTraceTest::writesNothingWithoutAFile()
{
    QVERIFY(!StartupTrace::enabled());
    StartupTrace::mark("main");
    QVERIFY(QDir(m_dir->path()).isEmpty());

    QWindow window;
    window.resize(200, 100);
    bool called = false;
    StartupTrace::whenReady(&window, "exposed", "ready", [&called]() { called = true; });
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTest::qWait(50);
    QVERIFY(!called);
    QVERIFY(QDir(m_dir->path()).isEmpty());
}

void StartupTraceTest::formatsALine()
{
    QCOMPARE(StartupTrace::line("window-ready", 1234567, 89012), QByteArray("window-ready\t1234567\t89012\n"));
    QCOMPARE(StartupTrace::line("main", 5, -1), QByteArray("main\t5\t-1\n"));
}

void StartupTraceTest::appendsMarksInOrder()
{
    qputenv(StartupTrace::fileVariable, m_path.toLocal8Bit());
    QVERIFY(StartupTrace::enabled());
    const qint64 before = StartupTrace::monotonicMicroseconds();
    StartupTrace::mark("main");
    StartupTrace::mark("application");
    const qint64 after = StartupTrace::monotonicMicroseconds();

    const auto written = marks();
    QCOMPARE(written.size(), 2);
    QCOMPARE(written[0].name, QByteArray("main"));
    QCOMPARE(written[1].name, QByteArray("application"));
    QVERIFY(before <= written[0].microseconds);
    QVERIFY(written[0].microseconds <= written[1].microseconds);
    QVERIFY(written[1].microseconds <= after);
#ifdef Q_OS_LINUX
    QVERIFY(written[0].residentKiB > 0);
#endif

    // Another start appends to the same file, so that a benchmark can read several runs
    StartupTrace::mark("main");
    QCOMPARE(marks().size(), 3);
}

void StartupTraceTest::usesTheMonotonicClock()
{
#ifdef Q_OS_LINUX
    // CLOCK_MONOTONIC is what Python's time.monotonic() reads, so the benchmark can measure from the process start
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    const qint64 system = qint64(ts.tv_sec) * 1000000 + ts.tv_nsec / 1000;
    const qint64 ours = StartupTrace::monotonicMicroseconds();
    QVERIFY2(qAbs(ours - system) < 100000, qPrintable(QStringLiteral("%1 and %2").arg(ours).arg(system)));
#else
    QSKIP("The benchmark measures from the process start on Linux only");
#endif
}

void StartupTraceTest::marksAWindowWhenExposedAndReady()
{
    qputenv(StartupTrace::fileVariable, m_path.toLocal8Bit());
    QWindow window;
    window.resize(200, 100);
    int calls = 0;
    StartupTrace::whenReady(&window, "exposed", "ready", [&calls]() { ++calls; });
    QVERIFY(marks().isEmpty());

    window.show();
    QTRY_COMPARE(calls, 1);
    const auto written = marks();
    QCOMPARE(written.size(), 2);
    QCOMPARE(written[0].name, QByteArray("exposed"));
    QCOMPARE(written[1].name, QByteArray("ready"));
    QVERIFY(written[0].microseconds <= written[1].microseconds);

    // Only the first exposure counts
    window.hide();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTest::qWait(50);
    QCOMPARE(calls, 1);
    QCOMPARE(marks().size(), 2);
}

void StartupTraceTest::marksAWindowWhichIsAlreadyExposed()
{
    QWindow window;
    window.resize(200, 100);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));

    qputenv(StartupTrace::fileVariable, m_path.toLocal8Bit());
    bool called = false;
    StartupTrace::whenReady(&window, "exposed", "ready", [&called]() { called = true; });
    QTRY_VERIFY(called);
    const auto written = marks();
    QCOMPARE(written.size(), 2);
    QCOMPARE(written[0].name, QByteArray("exposed"));
    QCOMPARE(written[1].name, QByteArray("ready"));
}

QTEST_MAIN(StartupTraceTest)

#include "test_StartupTrace.moc"
