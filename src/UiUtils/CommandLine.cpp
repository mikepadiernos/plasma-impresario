/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "UiUtils/CommandLine.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

#include "UiUtils/BackgroundRunning.h"

namespace UiUtils {
namespace CommandLine {

namespace {

// The strings were translated in main() under the QObject context; keeping it
// keeps their translations
QString tr(const char *text)
{
    return QCoreApplication::translate("QObject", text);
}

const QString versionName = QStringLiteral("version");
const QString addressbookName = QStringLiteral("addressbook");
const QString composeName = QStringLiteral("compose");
const QString logToDiskName = QStringLiteral("log-to-disk");
const QString mainWindowName = QStringLiteral("mainwindow");
const QString profileName = QStringLiteral("profile");
const QString messageIdName = QStringLiteral("message-id");
const QString attachName = QStringLiteral("attach");
const QString nextcloudShareName = QStringLiteral("nextcloud-share");
const QString resetAppearanceName = QStringLiteral("reset-appearance");
const QString noWorkspaceAppearanceName = QStringLiteral("no-workspace-appearance");

} // namespace

QList<QCommandLineOption> options()
{
    return {
        QCommandLineOption({QStringLiteral("v"), versionName}, tr("Displays version information.")),
        QCommandLineOption({QStringLiteral("a"), addressbookName}, tr("Show addressbook window.")),
        QCommandLineOption(
            {QStringLiteral("c"), composeName}, tr("Compose new e-mail (default when url is provided).")),
        QCommandLineOption(
            {QStringLiteral("l"), logToDiskName}, tr("Activate debug traffic logging to disk by default.")),
        QCommandLineOption(
            {QStringLiteral("m"), mainWindowName}, tr("Show main window (default when no option is provided).")),
        QCommandLineOption({QStringLiteral("p"), profileName}, tr("Set profile."), tr("profile")),
        QCommandLineOption(messageIdName, tr("Open the message with this Message-ID."), tr("Message-ID")),
        QCommandLineOption(BackgroundRunning::backgroundOption(),
            tr("Start without showing the window, when running in the background "
               "is turned on in the settings.")),
        QCommandLineOption(attachName,
            tr("Compose a new e-mail with this file attached; may "
               "be given more than once."),
            tr("file")),
        QCommandLineOption(nextcloudShareName,
            tr("Show this Nextcloud share link and who can open it, then put it "
               "into a new e-mail if accepted."),
            tr("link")),
        QCommandLineOption(resetAppearanceName,
            tr("Return the appearance options to Plasma's defaults, keeping "
               "theme profiles and account and folder colours.")),
        QCommandLineOption(noWorkspaceAppearanceName, tr("Start without the appearance options of workspaces.")),
    };
}

void setUp(QCommandLineParser &parser)
{
    parser.addHelpOption();
    parser.addOptions(options());
    parser.addPositionalArgument(QStringLiteral("url"),
        tr("Mailto: URL address for composing new "
           "e-mail, or mid: URL of a message to open."),
        tr("[url]"));
}

Request read(const QCommandLineParser &parser, const QDir &workingDirectory)
{
    Request request;
    request.showVersion = parser.isSet(versionName);
    request.showAddressbookWindow = parser.isSet(addressbookName);
    request.showComposeWindow = parser.isSet(composeName);
    request.showMainWindow = parser.isSet(mainWindowName);
    request.startInBackground = parser.isSet(BackgroundRunning::backgroundOption());
    request.logToDisk = parser.isSet(logToDiskName);
    request.resetAppearance = parser.isSet(resetAppearanceName);
    request.noWorkspaceAppearance = parser.isSet(noWorkspaceAppearanceName);
    request.profileName = parser.value(profileName);
    request.messageId = parser.value(messageIdName);
    request.nextcloudShare = parser.value(nextcloudShareName);

    const QStringList attachValues = parser.values(attachName);
    for (const QString &file : attachValues) {
        const bool isUrl = file.startsWith(QLatin1String("file:")) || file.contains(QLatin1String("://"));
        request.attachments << (isUrl ? file : QFileInfo(workingDirectory, file).absoluteFilePath());
    }
    if (!request.attachments.isEmpty())
        request.showComposeWindow = true;

    const QStringList positional = parser.positionalArguments();
    if (positional.size() == 1) {
        const QString url = positional.constFirst();
        if (url.startsWith(QLatin1String("mid:"), Qt::CaseInsensitive) && request.messageId.isEmpty()) {
            request.messageId = url;
        } else if (url.startsWith(QLatin1String("mailto:"))) {
            request.mailtoUrl = url;
            request.showComposeWindow = true;
        } else {
            request.error = tr("Unexpected argument '%1'.").arg(url);
        }
    } else if (positional.size() > 1) {
        request.error = tr("Unexpected arguments.");
    }

    if (!request.showMainWindow && !request.showComposeWindow && !request.showAddressbookWindow
        && request.messageId.isEmpty() && request.nextcloudShare.isEmpty() && !request.startInBackground)
        request.showMainWindow = true;
    return request;
}

} // namespace CommandLine
} // namespace UiUtils
