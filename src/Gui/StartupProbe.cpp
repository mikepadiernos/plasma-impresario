/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QPointer>
#include <QTimer>
#include <QWindow>

#include "Gui/SettingsDialog.h"
#include "Gui/StartupProbe.h"
#include "UiUtils/StartupTrace.h"

namespace Gui {
namespace StartupProbe {

namespace {

struct SettingsMarks {
    const char *requested;
    const char *exposed;
    const char *ready;
};

/** Marks the settings dialog once it is shown, and closes it again once it can respond */
class SettingsWatcher : public QObject
{
public:
    explicit SettingsWatcher(const SettingsMarks &marks)
        : m_marks(marks)
    {
        qApp->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() != QEvent::Show)
            return false;
        auto *dialog = qobject_cast<SettingsDialog *>(watched);
        if (!dialog || !dialog->windowHandle())
            return false;
        qApp->removeEventFilter(this);
        QPointer<QDialog> guard(dialog);
        UiUtils::StartupTrace::whenReady(dialog->windowHandle(), m_marks.exposed, m_marks.ready, [guard]() {
            if (guard)
                guard->reject();
        });
        return false;
    }

private:
    SettingsMarks m_marks;
};

void openSettings(QWidget *mainWindow, const SettingsMarks &marks)
{
    auto *action = mainWindow->findChild<QAction *>(QStringLiteral("action_settings"));
    if (!action)
        return;
    SettingsWatcher watcher(marks);
    UiUtils::StartupTrace::mark(marks.requested);
    // Returns once the watcher has closed the dialog
    action->trigger();
}

}

void watch(QWidget *mainWindow)
{
    if (!UiUtils::StartupTrace::enabled() || !mainWindow || !mainWindow->windowHandle())
        return;
    const bool exitAfterwards = qEnvironmentVariableIntValue(exitVariable) == 1;
    QPointer<QWidget> window(mainWindow);
    UiUtils::StartupTrace::whenReady(
        mainWindow->windowHandle(), "window-exposed", "window-ready", [window, exitAfterwards]() {
            if (!exitAfterwards || !window)
                return;
            // Out of the expose watcher's callback, since the settings dialog runs its own event loop
            QTimer::singleShot(0, window, [window]() {
                openSettings(window, {"settings-requested", "settings-exposed", "settings-ready"});
                if (window)
                    openSettings(
                        window, {"settings-again-requested", "settings-again-exposed", "settings-again-ready"});
                UiUtils::StartupTrace::mark("quit");
                QCoreApplication::quit();
            });
        });
}

}
}
