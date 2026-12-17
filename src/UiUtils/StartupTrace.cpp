/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <chrono>
#include <cstdio>

#include <QEvent>
#include <QFile>
#include <QPointer>
#include <QTimer>
#include <QWindow>

#include "UiUtils/StartupTrace.h"

namespace UiUtils {
namespace StartupTrace {

namespace {

/** Waits for the first exposure of a window, then for the event loop to come back */
class ExposeWatcher : public QObject
{
public:
    ExposeWatcher(QWindow *window, const char *exposed, const char *ready, std::function<void()> then)
        : QObject(window)
        , m_window(window)
        , m_exposed(exposed)
        , m_ready(ready)
        , m_then(std::move(then))
    {
    }

    void start()
    {
        if (m_window->isExposed())
            exposedNow();
        else
            m_window->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_window && event->type() == QEvent::Expose && m_window->isExposed()) {
            m_window->removeEventFilter(this);
            exposedNow();
        }
        return false;
    }

private:
    void exposedNow()
    {
        mark(m_exposed);
        // Queued behind the paint of this exposure and everything posted before it
        QTimer::singleShot(0, this, [this]() {
            mark(m_ready);
            const auto then = std::move(m_then);
            deleteLater();
            if (then)
                then();
        });
    }

    QPointer<QWindow> m_window;
    const char *m_exposed;
    const char *m_ready;
    std::function<void()> m_then;
};

}

bool enabled()
{
    return !qEnvironmentVariableIsEmpty(fileVariable);
}

qint64 monotonicMicroseconds()
{
    return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

qint64 residentKiB()
{
#ifdef Q_OS_LINUX
    QFile status(QStringLiteral("/proc/self/status"));
    if (!status.open(QIODevice::ReadOnly))
        return -1;
    const QByteArray key("VmRSS:");
    for (QByteArray row = status.readLine(); !row.isEmpty(); row = status.readLine()) {
        if (row.startsWith(key)) {
            bool ok = false;
            const qint64 value = row.mid(key.size()).simplified().split(' ').value(0).toLongLong(&ok);
            return ok ? value : -1;
        }
    }
#endif
    return -1;
}

QByteArray line(const char *name, qint64 monotonicMicroseconds, qint64 residentKiB)
{
    return QByteArray(name) + '\t' + QByteArray::number(monotonicMicroseconds) + '\t' + QByteArray::number(residentKiB)
        + '\n';
}

void mark(const char *name)
{
    if (!enabled())
        return;
    // The clock is read first, so that reading the memory and the file does not count
    const qint64 now = monotonicMicroseconds();
    const QByteArray path = qgetenv(fileVariable);
    if (FILE *file = std::fopen(path.constData(), "a")) {
        const QByteArray text = line(name, now, residentKiB());
        std::fwrite(text.constData(), 1, static_cast<size_t>(text.size()), file);
        std::fclose(file);
    }
}

void whenReady(QWindow *window, const char *exposed, const char *ready, std::function<void()> then)
{
    if (!enabled() || !window)
        return;
    (new ExposeWatcher(window, exposed, ready, std::move(then)))->start();
}

}
}
