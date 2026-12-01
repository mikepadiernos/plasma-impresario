/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Common/MetaTypes.h"
#include "Common/SettingsNames.h"
#include "Gui/SearchBuilderDialog.h"
#include "Gui/Window.h"
#include "Utils/AccessibilityAudit.h"
#include "Imap/Model/SystemNetworkWatcher.h"
#include "configure.cmake.h"
#ifdef IMPRESARIO_HAVE_WEBENGINE
#include "Gui/WebEngineMessageProfile.h"
#endif
#include "static_plugins.h"
#include "UiUtils/SettingsStore.h"

#include <KLocalizedString>
#include <KPageWidget>
#include <KPageWidgetModel>
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QHash>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QSettings>
#include <QScrollBar>
#include <QSet>
#include <QShortcut>
#include <QShortcutEvent>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTabWidget>
#include <QTextEdit>
#include <QTimer>

using AccessibilityAudit::auditOpenedWindow;
using AccessibilityAudit::describe;
using AccessibilityAudit::unnamedControls;

/** @short Records ambiguous shortcut events and swallows every shortcut so that no action runs */
class ShortcutRecorder : public QObject
{
public:
    QStringList ambiguous;
    int delivered = 0;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() != QEvent::Shortcut)
            return false;
        ++delivered;
        if (static_cast<QShortcutEvent *>(event)->isAmbiguous()) {
            QString name = watched->objectName();
            if (auto *action = qobject_cast<QAction *>(watched); action && name.isEmpty())
                name = action->text();
            ambiguous.append(name.isEmpty() ? QString::fromLatin1(watched->metaObject()->className()) : name);
        }
        return true;
    }
};

/** @short Screen readers find a name for every control, and the keyboard reaches them

The main window and the dialogs opened from its menus are walked through their
accessibility interfaces, as Orca would see them through AT-SPI.
*/
class AccessibilityAuditTest : public QObject
{
    Q_OBJECT
private slots:
    void init()
    {
        QVERIFY(m_directory.isValid());
        m_settings = makeProfile(m_directory);
        UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
    }

    void mainWindowControlsHaveNames()
    {
        Gui::MainWindow window(m_settings.get());
        window.resize(1366, 768);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QStringList unnamed = unnamedControls(&window);
        for (const QString &line : unnamed)
            qWarning().noquote() << "unnamed:" << line;
        QVERIFY2(unnamed.isEmpty(), qPrintable(QString::number(unnamed.size())));
    }

    void dialogControlsHaveNames_data()
    {
        QTest::addColumn<QString>("action");
        for (const char *name : {"action_settings", "action_add_account", "action_search_index_status",
                 "action_mail_rules", "action_activity", "action_configure_notifications", "action_find_saved_files",
                 "action_go_to_folder", "action_compose_mail", "action_shortcut_overview", "action_configure_shortcuts",
                 "action_about", "action_account_settings"}) {
            QTest::newRow(name) << QString::fromLatin1(name);
        }
        // Account settings of a POP3 or JMAP account show that protocol's page instead of the IMAP one
        QTest::newRow("action_account_settings-pop3") << QStringLiteral("action_account_settings-pop3");
        QTest::newRow("action_account_settings-jmap") << QStringLiteral("action_account_settings-jmap");
        QTest::newRow("outbox") << QStringLiteral("outbox");
        QTest::newRow("searchBuilder") << QStringLiteral("searchBuilder");
    }

    void dialogControlsHaveNames()
    {
        QFETCH(QString, action);
        QString protocolField;
        QSettings *profile = m_settings.get();
        // A POP3 or JMAP account gets a profile of its own, because it records what it did, such as going online,
        // which the rows after it must not inherit
        QTemporaryDir protocolDirectory;
        std::unique_ptr<QSettings> protocolProfile;
        if (const qsizetype dash = action.indexOf(QLatin1Char('-')); dash > 0) {
            QVERIFY(protocolDirectory.isValid());
            protocolProfile = makeProfile(protocolDirectory);
            profile = protocolProfile.get();
            const QString protocol = action.mid(dash + 1);
            // The profile's first account keeps its settings beside it
            QSettings account(
                protocolDirectory.filePath(QStringLiteral("legacy-account-1.conf")), QSettings::IniFormat);
            account.setValue(QStringLiteral("account.protocol"), protocol);
            // Without a server the window asks for one before the audit can start
            account.setValue(Common::SettingsNames::pop3HostKey, QStringLiteral("pop3.example.test"));
            account.setValue(Common::SettingsNames::jmapUrlKey, QStringLiteral("https://jmap.example.test/"));
            account.sync();
            protocolField = protocol == QLatin1String("pop3") ? QStringLiteral("pop3Host") : QStringLiteral("jmapUrl");
            action.truncate(dash);
        }
        Gui::MainWindow window(profile);
        window.resize(1366, 768);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        std::function<void()> open;
        if (action == QLatin1String("outbox")) {
            open = [&window]() { window.showOutbox(); };
        } else if (action == QLatin1String("searchBuilder")) {
            // The builder opens from the search field once a folder is shown
            open = [&window]() {
                auto *dialog = new Gui::SearchBuilderDialog(&window);
                dialog->setAttribute(Qt::WA_DeleteOnClose);
                dialog->show();
            };
        } else {
            auto *trigger = window.findChild<QAction *>(action);
            QVERIFY2(trigger, qPrintable(action));
            QVERIFY(trigger->isEnabled());
            open = [trigger]() { trigger->trigger(); };
        }
        QString title;
        bool protocolShown = protocolField.isEmpty();
        // A POP3 or JMAP account checks its server as it starts, and may ask for a password meanwhile
        const QStringList unnamed = auditOpenedWindow(
            open, &title,
            [&](QWidget *opened) { protocolShown = protocolShown || opened->findChild<QLineEdit *>(protocolField); },
            [&protocolField](
                QWidget *opened) { return protocolField.isEmpty() || opened->inherits("Gui::SettingsDialog"); });
        QVERIFY2(protocolShown, qPrintable(protocolField));
        for (const QString &line : unnamed)
            qWarning().noquote() << "unnamed in" << title << ":" << line;
        QVERIFY2(
            unnamed.isEmpty(), qPrintable(QStringLiteral("%1 unnamed controls in %2").arg(unnamed.size()).arg(title)));
    }

    void shortcutsAreUnambiguous()
    {
        Gui::MainWindow window(m_settings.get());
        window.resize(1366, 768);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QApplication::setActiveWindow(&window);

        ShortcutRecorder recorder;
        QList<QKeySequence> sequences;
        const auto actions = window.findChildren<QAction *>();
        for (QAction *action : actions) {
            action->installEventFilter(&recorder);
            if (!action->isEnabled())
                continue;
            for (const QKeySequence &sequence : action->shortcuts()) {
                if (!sequence.isEmpty() && !sequences.contains(sequence))
                    sequences.append(sequence);
            }
        }
        const auto shortcuts = window.findChildren<QShortcut *>();
        for (QShortcut *shortcut : shortcuts) {
            shortcut->installEventFilter(&recorder);
            if (!shortcut->isEnabled())
                continue;
            for (const QKeySequence &sequence : shortcut->keys()) {
                if (!sequence.isEmpty() && !sequences.contains(sequence))
                    sequences.append(sequence);
            }
        }
        QVERIFY(sequences.size() > 20);
        auto *messages = window.findChild<QAbstractItemView *>(QStringLiteral("messageListView"));
        QVERIFY(messages);

        QStringList ambiguous;
        for (const QKeySequence &sequence : std::as_const(sequences)) {
            recorder.ambiguous.clear();
            // Start each shortcut from the message list, where keyboard triage happens
            messages->setFocus();
            const int before = recorder.delivered;
            QTest::keySequence(messages, sequence);
            QCoreApplication::processEvents();
            if (recorder.delivered == before)
                qInfo().noquote() << "not handled as a shortcut from the message list:" << sequence.toString();
            if (!recorder.ambiguous.isEmpty())
                ambiguous.append(
                    QStringLiteral("%1: %2").arg(sequence.toString(), recorder.ambiguous.join(QLatin1String(", "))));
        }
        qInfo("%d of %lld shortcuts reached an action", recorder.delivered, static_cast<long long>(sequences.size()));
        // Every shortcut must arrive somewhere, or the test checks nothing
        QVERIFY(recorder.delivered >= sequences.size() / 2);
        for (const QString &line : std::as_const(ambiguous))
            qWarning().noquote() << "ambiguous:" << line;
        QVERIFY2(ambiguous.isEmpty(), qPrintable(QString::number(ambiguous.size())));
    }

    /** Actions disabled at startup, such as those that need a selected message, cannot be pressed
        offscreen, so their shortcuts are compared instead: two window-wide owners of one sequence
        would be ambiguous once both are enabled. */
    void shortcutsOfDisabledActionsAreDistinct()
    {
        Gui::MainWindow window(m_settings.get());
        window.resize(1366, 768);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        QHash<QString, QStringList> owners;
        const auto record = [&owners](const QKeySequence &sequence, const QString &owner) {
            const QString key = sequence.toString(QKeySequence::PortableText);
            if (!key.isEmpty() && !owners[key].contains(owner))
                owners[key].append(owner);
        };
        const auto ownerName = [](const QObject *object, const QString &text) {
            return object->objectName().isEmpty() ? text : object->objectName();
        };
        int disabled = 0;
        const auto actions = window.findChildren<QAction *>();
        for (QAction *action : actions) {
            if (action->shortcutContext() == Qt::WidgetShortcut
                || action->shortcutContext() == Qt::WidgetWithChildrenShortcut || action->shortcuts().isEmpty())
                continue;
            if (!action->isEnabled())
                ++disabled;
            for (const QKeySequence &sequence : action->shortcuts())
                record(sequence, ownerName(action, action->text()));
        }
        const auto shortcuts = window.findChildren<QShortcut *>();
        for (QShortcut *shortcut : shortcuts) {
            if (shortcut->context() == Qt::WidgetShortcut || shortcut->context() == Qt::WidgetWithChildrenShortcut)
                continue;
            for (const QKeySequence &sequence : shortcut->keys())
                record(sequence, ownerName(shortcut, describe(shortcut->parentWidget())));
        }
        qInfo("%lld window-wide sequences, %d of their actions disabled at startup",
            static_cast<long long>(owners.size()), disabled);
        QVERIFY(disabled > 0);

        QStringList shared;
        for (auto it = owners.constBegin(); it != owners.constEnd(); ++it) {
            if (it.value().size() > 1)
                shared.append(QStringLiteral("%1: %2").arg(it.key(), it.value().join(QLatin1String(", "))));
        }
        shared.sort();
        for (const QString &line : std::as_const(shared))
            qWarning().noquote() << "shared:" << line;
        QVERIFY2(shared.isEmpty(), qPrintable(QString::number(shared.size())));
    }

    void tabReachesVisibleControls()
    {
        Gui::MainWindow window(m_settings.get());
        window.resize(1366, 768);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QApplication::setActiveWindow(&window);
        QVERIFY(QTest::qWaitForWindowActive(&window));

        QSet<QWidget *> reached;
        for (int i = 0; i < 300; ++i) {
            QWidget *focus = QApplication::focusWidget();
            if (!focus)
                break;
            reached.insert(focus);
            QTest::keyClick(focus, Qt::Key_Tab);
        }
        qInfo("Tab reached %lld widgets", static_cast<long long>(reached.size()));
        QVERIFY(reached.size() > 5);

        QStringList unreachable;
        const auto widgets = window.findChildren<QWidget *>();
        for (QWidget *widget : widgets) {
            if (!widget->isVisible() || !widget->isEnabled() || !(widget->focusPolicy() & Qt::TabFocus)
                || widget->window() != &window)
                continue;
            QWidget *target = widget;
            while (target->focusProxy())
                target = target->focusProxy();
            if (reached.contains(target) || reached.contains(widget))
                continue;
            // Parts of composite controls which take focus through their owner
            QWidget *parent = widget->parentWidget();
            if (qobject_cast<QAbstractSpinBox *>(parent) || qobject_cast<QComboBox *>(parent)
                || qobject_cast<QScrollBar *>(widget))
                continue;
            unreachable.append(describe(widget));
        }
        for (const QString &line : std::as_const(unreachable))
            qWarning().noquote() << "not reachable by Tab:" << line;
        QVERIFY2(unreachable.isEmpty(), qPrintable(QString::number(unreachable.size())));
    }

private:
    /** @short A profile with one IMAP account which stays offline */
    static std::unique_ptr<QSettings> makeProfile(const QTemporaryDir &directory)
    {
        auto settings
            = std::make_unique<QSettings>(directory.filePath(QStringLiteral("legacy.ini")), QSettings::IniFormat);
        settings->setValue(Common::SettingsNames::imapMethodKey, Common::SettingsNames::methodSSL);
        settings->setValue(Common::SettingsNames::imapStartMode, Common::SettingsNames::netOffline);
        settings->setValue(Common::SettingsNames::guiShowSystray, false);
        settings->setValue(Common::SettingsNames::msaMethodKey, Common::SettingsNames::methodSMTP);
        return settings;
    }

    QTemporaryDir m_directory;
    std::unique_ptr<QSettings> m_settings;
};

int main(int argc, char **argv)
{
    QTemporaryDir home;
    if (!home.isValid())
        return 1;
    qputenv("HOME", home.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", home.filePath(QStringLiteral("config")).toUtf8());
    qputenv("XDG_DATA_HOME", home.filePath(QStringLiteral("data")).toUtf8());
    qputenv("XDG_CACHE_HOME", home.filePath(QStringLiteral("cache")).toUtf8());
    qputenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent/plasma-impresario-test");
    QStandardPaths::setTestModeEnabled(true);
#ifdef IMPRESARIO_HAVE_WEBENGINE
    Gui::WebEngineMessageProfile::registerScheme();
#endif
    Common::registerMetaTypes();
    QApplication app(argc, argv);
    for (auto location :
        {QStandardPaths::GenericConfigLocation, QStandardPaths::AppDataLocation, QStandardPaths::CacheLocation}) {
        if (!QStandardPaths::writableLocation(location).startsWith(home.path() + QLatin1Char('/')))
            return 1;
    }
    Q_INIT_RESOURCE(icons);
    Q_INIT_RESOURCE(license);
    KLocalizedString::setApplicationDomain("plasma-impresario");
    if (!Imap::Mailbox::SystemNetworkWatcher::init())
        return 1;
    AccessibilityAuditTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_AccessibilityAudit.moc"
