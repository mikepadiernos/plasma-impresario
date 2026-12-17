/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

class QWidget;

namespace Gui {

/** @short The window-side marks of the startup benchmark

Only does something while UiUtils::StartupTrace is enabled. It marks when the main window is first exposed and when it
can respond. With IMPRESARIO_STARTUP_TRACE_EXIT=1 as well, it then opens the application settings twice, marking when
each request was made, when the dialog was exposed and when it could respond, and quits, so that a benchmark can start
the application repeatedly without driving it from outside.
*/
namespace StartupProbe {

/** The environment variable which makes the probe open the settings and quit */
inline constexpr char exitVariable[] = "IMPRESARIO_STARTUP_TRACE_EXIT";

/** Watch @arg mainWindow, which has just been shown */
void watch(QWidget *mainWindow);

}

}
