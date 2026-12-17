/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <functional>

#include <QByteArray>
#include <QString>

class QWindow;

namespace UiUtils {

/** @short Opt-in timing marks for the startup benchmark

When IMPRESARIO_STARTUP_TRACE names a file, each mark appends one line to it: the mark's name, the monotonic clock in
microseconds and the resident memory in KiB, separated by tabs. On Linux the clock is CLOCK_MONOTONIC, the clock of
Python's time.monotonic(), so tools/benchmark-startup.py can measure from the moment it started the process. Without
the variable, marks do nothing and nothing is written.
*/
namespace StartupTrace {

/** The environment variable naming the trace file */
inline constexpr char fileVariable[] = "IMPRESARIO_STARTUP_TRACE";

/** Whether marks are written */
bool enabled();
/** Append a mark called @arg name, which must not contain tabs or line breaks */
void mark(const char *name);

/** The line written for a mark; exposed for testing */
QByteArray line(const char *name, qint64 monotonicMicroseconds, qint64 residentKiB);
/** The monotonic clock in microseconds */
qint64 monotonicMicroseconds();
/** This process's resident memory in KiB, or -1 where it cannot be read */
qint64 residentKiB();

/** @short Mark when @arg window is first shown on screen and when it can respond

@arg exposed is marked when the window is first exposed, before it paints. @arg ready is marked once the event loop has
handled the paint and everything queued before it, which is when input would be answered; then @arg then runs. A
window that is already exposed counts as exposed now. Without a trace file, nothing is watched and @arg then is not
called.
*/
void whenReady(QWindow *window, const char *exposed, const char *ready, std::function<void()> then = {});

}

}
