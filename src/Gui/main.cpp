/* Copyright (C) 2006 - 2015 Jan Kundrát <jkt@flaska.net>
   Copyright (C) 2013 - 2014 Pali Rohár <pali.rohar@gmail.com>

   This file is part of the Trojita Qt IMAP e-mail client,
   http://trojita.flaska.net/

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public License as
   published by the Free Software Foundation; either version 2 of
   the License or (at your option) version 3 or any later version
   accepted by the membership of KDE e.V. (or its successor approved
   by the membership of KDE e.V.), which shall act as a proxy
   defined in Section 14 of version 3 of the license.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/
#include <QApplication>
#include <QSessionManager>
#include <QCommandLineParser>
#include <QFile>
#include <QDir>
#include <QLibraryInfo>
#include <QObject>
#include <QProcessEnvironment>
#include <QSettings>
#include <QTimer>
#include <QTextStream>
#include <QUrl>
#include <KLocalizedString>
#include <KSharedConfig>
#include <KSignalHandler>

#include <csignal>

#include "AppVersion/SetCoreApplication.h"
#include "Common/Application.h"
#include "Common/MetaTypes.h"
#include "Common/SettingsNames.h"
#include "configure.cmake.h"
#include "Gui/AppearanceManager.h"
#include "Gui/AppearanceStyle.h"
#include "Gui/StartupProbe.h"
#include "Gui/Util.h"
#include "Gui/Window.h"
#ifdef IMPRESARIO_HAVE_WEBENGINE
#include "Gui/WebEngineMessageProfile.h"
#endif
#include "Imap/Model/SystemNetworkWatcher.h"
#include "IPC/IPC.h"
#include "UiUtils/ActivationToken.h"
#include "UiUtils/BackgroundRunning.h"
#include "UiUtils/CommandLine.h"
#include "UiUtils/IconLoader.h"
#include "UiUtils/SettingsStore.h"
#include "UiUtils/StartupTrace.h"
#include "UiUtils/Theme.h"

#include "static_plugins.h"

int main(int argc, char **argv)
{
    UiUtils::StartupTrace::mark("main");
#ifdef IMPRESARIO_HAVE_WEBENGINE
    Gui::WebEngineMessageProfile::registerScheme();
#endif
    Common::registerMetaTypes();

    // Read before Qt clears the startup ID; a running instance needs it to come to the front for this launch
    const QString activationToken = UiUtils::ActivationToken::fromEnvironment(QProcessEnvironment::systemEnvironment());

    QApplication app(argc, argv);
    UiUtils::StartupTrace::mark("application");

    Q_INIT_RESOURCE(icons);
    Q_INIT_RESOURCE(license);

    AppVersion::setGitVersion();
    AppVersion::setCoreApplicationData();
    KLocalizedString::setApplicationDomain("plasma-impresario");
    app.setApplicationDisplayName(QStringLiteral("Plasma Impresario"));

    app.setDesktopFileName(QStringLiteral("io.github.mikepadiernos.plasma_impresario"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/plasma-impresario.svg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QObject::tr("Plasma Impresario %1 - fast Qt IMAP e-mail client").arg(Common::Application::version));
    UiUtils::CommandLine::setUp(parser);
    parser.process(app);

    QTextStream qOut(stdout, QIODevice::WriteOnly);
    QTextStream qErr(stderr, QIODevice::WriteOnly);

    const UiUtils::CommandLine::Request request = UiUtils::CommandLine::read(parser, QDir::current());
    if (request.showVersion) {
        qOut << app.applicationDisplayName() << QLatin1Char(' ') << app.applicationVersion() << Qt::endl;
        return 0;
    }
    if (!request.error.isEmpty()) {
        qErr << request.error << Qt::endl;
        qOut << Qt::endl << parser.helpText();
        return 1;
    }

    if (request.resetAppearance) {
        const auto config = KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc"));
        UiUtils::SettingsStore::setTheme(*config, UiUtils::Theme::reset(UiUtils::SettingsStore::theme(*config)));
        config->sync();
        qOut << QObject::tr("The appearance options are back to Plasma's defaults.") << Qt::endl;
    }
    if (request.noWorkspaceAppearance)
        Gui::AppearanceManager::instance()->setWorkspaceAppearanceDisabled(true);
    // Toolbar menu markers, dividers and the other appearance options are drawn by this style
    Gui::AppearanceStyle::ensureInstalled();

    // Settings, the cache and helper processes all follow the chosen profile
    Common::Application::setProfileName(request.profileName);

    if (IPC::Instance::isRunning()) {
        IPC::Instance::handOverActivationToken(activationToken);
        if (request.showMainWindow)
            IPC::Instance::showMainWindow();
        if (request.showAddressbookWindow)
            IPC::Instance::showAddressbookWindow();
        if (request.showComposeWindow)
            IPC::Instance::composeMail(request.mailtoUrl, request.attachments);
        if (!request.messageId.isEmpty())
            IPC::Instance::openMessage(request.messageId);
        if (!request.nextcloudShare.isEmpty())
            IPC::Instance::openNextcloudShare(request.nextcloudShare);
        return 0;
    }

    QSettings settings(Common::Application::organization,
        request.profileName.isEmpty() ? Common::Application::name
                                      : Common::Application::name + QLatin1Char('-') + request.profileName);

    if (!Imap::Mailbox::SystemNetworkWatcher::init()) {
        qErr << "Failed to load network watcher.";
        return 1;
    }

    Gui::MainWindow win(&settings);
    UiUtils::StartupTrace::mark("window-constructed");

    QString errmsg;
    if (!IPC::registerInstance(&win, errmsg))
        qErr << QObject::tr("Error: Registering IPC instance failed: %1").arg(errmsg) << Qt::endl;

    const bool hideWindow = UiUtils::BackgroundRunning::startsHidden(request.startInBackground, request.showMainWindow,
        *KSharedConfig::openConfig(QStringLiteral("plasma-impresariorc")));
    if (hideWindow) {
        // The tray icon and notifications work without the window; opening the application again shows it
    } else if (UiUtils::SettingsStore::appValue(QStringLiteral("General/StartMinimized")).toBool()) {
        if (!UiUtils::SettingsStore::appValue(QStringLiteral("General/ShowTrayIcon")).toBool()) {
            win.show();
            win.setWindowState(Qt::WindowMinimized);
        }
    } else {
        win.show();
    }
    if (win.isVisible()) {
        UiUtils::StartupTrace::mark("window-shown");
        Gui::StartupProbe::watch(&win);
    }

    if (request.showAddressbookWindow)
        win.invokeContactEditor();

    if (request.showComposeWindow) {
        // Launched by the user or another application, such as the e-mail portal, which may hand over files
        win.composeMailFromOtherApplication(
            request.mailtoUrl.isEmpty() ? QUrl() : QUrl::fromEncoded(request.mailtoUrl.toUtf8()), request.attachments);
    }

    if (!request.nextcloudShare.isEmpty()) {
        QTimer::singleShot(0, &win, [&win, nextcloudShare = request.nextcloudShare]() {
            win.openNextcloudShare(QUrl(nextcloudShare, QUrl::StrictMode));
        });
    }

    if (!request.messageId.isEmpty()) {
        // After the accounts have been set up by the event loop
        QTimer::singleShot(0, &win, [&win, messageId = request.messageId]() { win.openMessageById(messageId); });
    }

    if (request.logToDisk) {
        win.enableLoggingToDisk();
    }

    // When the Plasma session ends, unsent messages are kept as drafts and reopen at the next start. Plasma asks X11
    // clients to save their data through the session manager; on Wayland, the session's processes get SIGTERM.
    QObject::connect(
        &app, &QGuiApplication::commitDataRequest, &win, [&win](QSessionManager &) { win.saveUnsentMessages(); });
    KSignalHandler::self()->watchSignal(SIGTERM);
    QObject::connect(KSignalHandler::self(), &KSignalHandler::signalReceived, &win, [&win](int signal) {
        if (signal != SIGTERM)
            return;
        win.saveUnsentMessages();
        QCoreApplication::quit();
    });

    return app.exec();
}
