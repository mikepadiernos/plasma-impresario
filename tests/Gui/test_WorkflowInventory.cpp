/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Common/MetaTypes.h"
#include "Common/SettingsNames.h"
#include "Gui/ShortcutHandler/ShortcutHandler.h"
#include "Gui/Window.h"
#include "Imap/Model/SystemNetworkWatcher.h"
#include "UiUtils/CommandLine.h"
#include "UiUtils/SettingsStore.h"
#include "configure.cmake.h"
#include "static_plugins.h"
#ifdef IMPRESARIO_HAVE_WEBENGINE
#include "Gui/WebEngineMessageProfile.h"
#endif
#ifdef IMPRESARIO_WITH_DBUS
#include "IPC/KRunnerBridge.h"
#include "IPC/MailStatusBridge.h"
#include "IPC/MainWindowBridge.h"
#endif

#include <KLocalizedString>
#include <QAction>
#include <QApplication>
#include <QDirIterator>
#include <QFile>
#include <QMenu>
#include <QMenuBar>
#include <QMetaClassInfo>
#include <QMetaMethod>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

/** @short Keeps docs/quality/workflow-inventory.md in step with the application

The page has one row for each way to start a workflow. This test opens the main
window offscreen and compares the rows with the menu bar, the shortcut registry,
the command-line options and the D-Bus interfaces, then checks that every test
slot, desktop scenario and manual check a row names exists. Whether a row's
depth is right is reviewed by hand.
*/

namespace {

const QString menuSeparator = QStringLiteral(" > ");

struct Row {
    QString key;
    QString depth;
    QStringList checks;
    int line = 0;
};

QString sourcePath(const QString &relative)
{
    return QStringLiteral(IMPRESARIO_SOURCE_DIR "/") + relative;
}

QString readSource(const QString &relative)
{
    QFile file(sourcePath(relative));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    return QString::fromUtf8(file.readAll());
}

QString where(const Row &row)
{
    return QStringLiteral("workflow-inventory.md:%1 %2").arg(row.line).arg(row.key);
}

bool isMenuKey(const QString &key)
{
    return key.contains(menuSeparator);
}

bool isShortcutKey(const QString &key)
{
    return key.startsWith(QLatin1String("action_"));
}

bool isOptionKey(const QString &key)
{
    return key.startsWith(QLatin1String("--"));
}

const QStringList &dbusInterfaces()
{
    static const QStringList interfaces{
        QStringLiteral("net.flaska.trojita"),
        QStringLiteral("io.github.mikepadiernos.PlasmaImpresario.MailStatus1"),
        QStringLiteral("org.kde.krunner1"),
    };
    return interfaces;
}

bool isDBusKey(const QString &key)
{
    for (const QString &interface : dbusInterfaces()) {
        if (key.startsWith(interface + QLatin1Char('.')))
            return true;
    }
    return false;
}

/** A trailing " > *" covers the item and everything below it; a trailing "*" on
 * an action name is a prefix */
bool menuKeyMatches(const QString &key, const QString &path)
{
    const QString wildcard = menuSeparator + QLatin1Char('*');
    if (!key.endsWith(wildcard))
        return key == path;
    const QString item = key.chopped(wildcard.size());
    return path == item || path.startsWith(item + menuSeparator);
}

bool nameKeyMatches(const QString &key, const QString &name)
{
    if (key.endsWith(QLatin1Char('*')))
        return name.startsWith(key.chopped(1));
    return key == name;
}

void collectLeaves(QMenu *menu, const QString &path, QHash<QString, QString> &leaves)
{
    const auto actions = menu->actions();
    for (QAction *action : actions) {
        if (action->isSeparator())
            continue;
        const QString itemPath = path + menuSeparator + action->text().remove(QLatin1Char('&'));
        if (action->menu() && !action->menu()->actions().isEmpty())
            collectLeaves(action->menu(), itemPath, leaves);
        else
            leaves.insert(itemPath, action->objectName());
    }
}

/** Long option names of every command-line option */
QSet<QString> commandLineOptions()
{
    QSet<QString> options;
    const auto all = UiUtils::CommandLine::options();
    for (const QCommandLineOption &option : all) {
        const QStringList names = option.names();
        for (const QString &name : names) {
            if (name.size() > 1)
                options.insert(QLatin1String("--") + name);
        }
    }
    return options;
}

#ifdef IMPRESARIO_WITH_DBUS
/** Public slots and signals of a bridge, named "interface.Method" as they are
 * exported */
void collectDBusMethods(const QMetaObject &object, QSet<QString> &methods)
{
    const int info = object.indexOfClassInfo("D-Bus Interface");
    if (info < 0)
        return;
    const QString interface = QString::fromLatin1(object.classInfo(info).value());
    for (int i = object.methodOffset(); i < object.methodCount(); ++i) {
        const QMetaMethod method = object.method(i);
        const bool exported = method.methodType() == QMetaMethod::Signal
            || (method.methodType() == QMetaMethod::Slot && method.access() == QMetaMethod::Public);
        if (exported)
            methods.insert(interface + QLatin1Char('.') + QString::fromLatin1(method.name()));
    }
}
#endif

/** Whether a test_*.cpp or test_*.h of that name under tests/ declares or
 * defines @arg slot */
bool testSlotExists(const QString &test, const QString &slot)
{
    static QHash<QString, QStringList> sources;
    if (sources.isEmpty()) {
        QDirIterator it(sourcePath(QStringLiteral("tests")), {QStringLiteral("test_*.cpp"), QStringLiteral("test_*.h")},
            QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            QFile file(path);
            if (file.open(QIODevice::ReadOnly | QIODevice::Text))
                sources[it.fileInfo().completeBaseName()].append(QString::fromUtf8(file.readAll()));
        }
    }
    const QRegularExpression declaration(QStringLiteral("\\b%1\\s*\\(").arg(QRegularExpression::escape(slot)));
    const QStringList texts = sources.value(test);
    return std::any_of(
        texts.cbegin(), texts.cend(), [&](const QString &text) { return declaration.match(text).hasMatch(); });
}

} // namespace

class WorkflowInventoryTest : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        const QString text = readSource(QStringLiteral("docs/quality/workflow-inventory.md"));
        QVERIFY2(!text.isEmpty(), "docs/quality/workflow-inventory.md could not be read");
        static const QRegularExpression heading(
            QStringLiteral(R"(^### (M\d\d)\s*$)"), QRegularExpression::MultilineOption);
        auto headings = heading.globalMatch(text);
        while (headings.hasNext())
            m_manualChecks.insert(headings.next().captured(1));

        static const QRegularExpression depth(QStringLiteral(R"(^!\[(\w+)\]\[\w+\]$)"));
        const QStringList lines = text.split(QLatin1Char('\n'));
        for (int i = 0; i < lines.size(); ++i) {
            const QString line = lines.at(i).trimmed();
            if (!line.startsWith(QLatin1String("| `")))
                continue;
            const QStringList cells = line.mid(1, line.size() - 2).split(QLatin1Char('|'));
            QVERIFY2(cells.size() == 4,
                qPrintable(QStringLiteral("workflow-inventory.md:%1 has %2 cells").arg(i + 1).arg(cells.size())));
            Row row;
            row.line = i + 1;
            row.key = cells.at(0).trimmed();
            QVERIFY2(row.key.size() > 2 && row.key.endsWith(QLatin1Char('`')), qPrintable(where(row)));
            row.key = row.key.mid(1, row.key.size() - 2);
            const auto match = depth.match(cells.at(2).trimmed());
            row.depth = match.hasMatch() ? match.captured(1) : cells.at(2).trimmed();
            const QStringList checks = cells.at(3).split(QLatin1Char(','), Qt::SkipEmptyParts);
            for (const QString &check : checks)
                row.checks.append(check.trimmed());
            m_rows.append(row);
        }
        QVERIFY(m_rows.size() > 100);

        QVERIFY(m_directory.isValid());
        m_settings
            = std::make_unique<QSettings>(m_directory.filePath(QStringLiteral("legacy.ini")), QSettings::IniFormat);
        m_settings->setValue(Common::SettingsNames::imapMethodKey, Common::SettingsNames::methodSSL);
        m_settings->setValue(Common::SettingsNames::imapStartMode, Common::SettingsNames::netOffline);
        m_settings->setValue(Common::SettingsNames::guiShowSystray, false);
        UiUtils::SettingsStore::setAppValue(QStringLiteral("General/ShowTrayIcon"), false);
        m_settings->setValue(Common::SettingsNames::msaMethodKey, Common::SettingsNames::methodSMTP);

        Gui::MainWindow window(m_settings.get());
        window.resize(1366, 768);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const auto topLevel = window.menuBar()->actions();
        for (QAction *action : topLevel) {
            if (action->menu())
                collectLeaves(action->menu(), action->text().remove(QLatin1Char('&')), m_menuLeaves);
        }
        QVERIFY(m_menuLeaves.size() > 100);

        QSet<QString> onMenus;
        for (const QString &name : std::as_const(m_menuLeaves)) {
            if (!name.isEmpty())
                onMenus.insert(name);
        }
        const auto &descriptions = Gui::ShortcutHandler::instance()->actionDescriptions();
        for (auto it = descriptions.cbegin(); it != descriptions.cend(); ++it) {
            if (!onMenus.contains(it.key()))
                m_offMenuShortcuts.insert(it.key());
        }
        QVERIFY(!m_offMenuShortcuts.isEmpty());
    }

    void rowsAreWellFormed()
    {
        static const QSet<QString> depths{
            QStringLiteral("Run"), QStringLiteral("Logic"), QStringLiteral("State"), QStringLiteral("Manual")};
        QSet<QString> keys;
        for (const Row &row : std::as_const(m_rows)) {
            QVERIFY2(!keys.contains(row.key), qPrintable(where(row) + QLatin1String(": listed twice")));
            keys.insert(row.key);
            QVERIFY2(
                depths.contains(row.depth), qPrintable(where(row) + QLatin1String(": unknown depth ") + row.depth));
            QVERIFY2(!row.checks.isEmpty(), qPrintable(where(row) + QLatin1String(": no checks")));
            const bool manualOnly = std::all_of(row.checks.cbegin(), row.checks.cend(),
                [](const QString &check) { return check.startsWith(QLatin1String("manual:")); });
            if (row.depth == QLatin1String("Manual")) {
                QVERIFY2(manualOnly,
                    qPrintable(where(row)
                        + QLatin1String(": a Manual row names automated checks; "
                                        "give it the depth they reach")));
            } else {
                QVERIFY2(!manualOnly,
                    qPrintable(where(row) + QLatin1String(": depth ") + row.depth
                        + QLatin1String(" needs an automated check")));
            }
        }
    }

    void namedChecksExist()
    {
        static const QRegularExpression testSlot(QStringLiteral(R"(^(test_\w+)::(\w+)$)"));
        const QString scenarios = readSource(QStringLiteral("tools/e2e/scenarios.py"));
        QVERIFY(!scenarios.isEmpty());
        const QString cmake = readSource(QStringLiteral("CMakeLists.txt"));
        QVERIFY(!cmake.isEmpty());
        QSet<QString> usedManualChecks;
        QStringList missing;
        for (const Row &row : std::as_const(m_rows)) {
            for (const QString &check : row.checks) {
                bool found = false;
                if (check.startsWith(QLatin1String("manual:"))) {
                    found = m_manualChecks.contains(check.mid(7));
                    usedManualChecks.insert(check.mid(7));
                } else if (check.startsWith(QLatin1String("scenario:"))) {
                    QString function = check.mid(9);
                    function.replace(QLatin1Char('-'), QLatin1Char('_'));
                    found = scenarios.contains(QLatin1String("def scenario_") + function + QLatin1Char('('));
                } else if (check.startsWith(QLatin1String("ctest:"))) {
                    found = cmake.contains(QLatin1String("add_test(NAME ") + check.mid(6) + QLatin1Char(' '));
                } else if (const auto match = testSlot.match(check); match.hasMatch()) {
                    found = testSlotExists(match.captured(1), match.captured(2));
                }
                if (!found)
                    missing << where(row) + QLatin1String(": ") + check;
            }
        }
        for (const QString &line : std::as_const(missing))
            qWarning().noquote() << "missing check:" << line;
        QVERIFY2(missing.isEmpty(), qPrintable(QString::number(missing.size())));

        const QSet<QString> unused = m_manualChecks - usedManualChecks;
        QVERIFY2(unused.isEmpty(),
            qPrintable(QLatin1String("manual checks no row names: ")
                + QStringList(unused.cbegin(), unused.cend()).join(u',')));
    }

    void menuBarIsCovered()
    {
        QStringList keys;
        for (const Row &row : std::as_const(m_rows)) {
            if (isMenuKey(row.key))
                keys << row.key;
        }
        QStringList uncovered;
        for (auto it = m_menuLeaves.cbegin(); it != m_menuLeaves.cend(); ++it) {
            const QString &path = it.key();
            if (std::none_of(keys.cbegin(), keys.cend(), [&](const QString &key) { return menuKeyMatches(key, path); }))
                uncovered << path;
        }
        uncovered.sort();
        for (const QString &path : std::as_const(uncovered))
            qWarning().noquote() << "menu item without a row:" << path;
        QVERIFY2(uncovered.isEmpty(), qPrintable(QString::number(uncovered.size())));

        QStringList stale;
        for (const QString &key : std::as_const(keys)) {
#ifndef IMPRESARIO_HAVE_WEBENGINE
            // The embedded panels sit beside the message reader, which a build
            // without Qt WebEngine leaves out
            if (key.startsWith(QLatin1String("View > Embedded Panels >")))
                continue;
#endif
            if (std::none_of(m_menuLeaves.keyBegin(), m_menuLeaves.keyEnd(),
                    [&](const QString &path) { return menuKeyMatches(key, path); }))
                stale << key;
        }
        for (const QString &key : std::as_const(stale))
            qWarning().noquote() << "row for no menu item:" << key;
        QVERIFY2(stale.isEmpty(), qPrintable(QString::number(stale.size())));
    }

    void shortcutsOutsideTheMenusAreCovered()
    {
        compareNames(isShortcutKey, m_offMenuShortcuts, QStringLiteral("shortcut action outside the menus"));
    }

    void commandLineIsCovered()
    {
        const QSet<QString> options = commandLineOptions();
        QVERIFY(options.size() > 5);
        compareNames(isOptionKey, options, QStringLiteral("command-line option"));
    }

    void dbusIsCovered()
    {
#ifdef IMPRESARIO_WITH_DBUS
        QSet<QString> methods;
        collectDBusMethods(IPC::MainWindowBridge::staticMetaObject, methods);
        collectDBusMethods(IPC::MailStatusBridge::staticMetaObject, methods);
        collectDBusMethods(IPC::KRunnerBridge::staticMetaObject, methods);
        QVERIFY(methods.size() > 10);
        compareNames(isDBusKey, methods, QStringLiteral("D-Bus method"));
#else
        QSKIP("Built without D-Bus");
#endif
    }

private:
    /** Every name in @arg actual has a row among those @arg isKind selects, and
     * every such row names one */
    void compareNames(bool (*isKind)(const QString &), const QSet<QString> &actual, const QString &what)
    {
        QStringList keys;
        for (const Row &row : std::as_const(m_rows)) {
            if (isKind(row.key))
                keys << row.key;
        }
        QStringList problems;
        for (const QString &name : actual) {
            if (std::none_of(keys.cbegin(), keys.cend(), [&](const QString &key) { return nameKeyMatches(key, name); }))
                problems << what + QLatin1String(" without a row: ") + name;
        }
        for (const QString &key : std::as_const(keys)) {
            if (std::none_of(
                    actual.cbegin(), actual.cend(), [&](const QString &name) { return nameKeyMatches(key, name); }))
                problems << QLatin1String("row for no ") + what + QLatin1String(": ") + key;
        }
        problems.sort();
        for (const QString &problem : std::as_const(problems))
            qWarning().noquote() << problem;
        QVERIFY2(problems.isEmpty(), qPrintable(QString::number(problems.size())));
    }

    QTemporaryDir m_directory;
    std::unique_ptr<QSettings> m_settings;
    QList<Row> m_rows;
    QSet<QString> m_manualChecks;
    /** Menu-bar leaves by their path, with the action's object name */
    QHash<QString, QString> m_menuLeaves;
    QSet<QString> m_offMenuShortcuts;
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
    Q_INIT_RESOURCE(icons);
    Q_INIT_RESOURCE(license);
    KLocalizedString::setApplicationDomain("plasma-impresario");
    if (!Imap::Mailbox::SystemNetworkWatcher::init())
        return 1;
    WorkflowInventoryTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_WorkflowInventory.moc"
