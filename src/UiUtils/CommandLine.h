/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QCommandLineOption>
#include <QList>
#include <QString>
#include <QStringList>

class QCommandLineParser;
class QDir;

namespace UiUtils {

/** @short The command-line options and what a launch asks for

main() sets up the parser, lets Qt handle --help and unknown options, and acts
on the Request; the decisions in between live here so that they can be tested
without starting the application.
*/
namespace CommandLine {

/** Every option the application accepts, apart from --help */
QList<QCommandLineOption> options();

/** Add options(), --help and the optional URL argument to @arg parser */
void setUp(QCommandLineParser &parser);

struct Request {
    bool showVersion = false;
    /** Why the arguments cannot be used; when set, nothing else is acted on */
    QString error;
    bool showMainWindow = false;
    bool showComposeWindow = false;
    bool showAddressbookWindow = false;
    bool startInBackground = false;
    bool logToDisk = false;
    bool resetAppearance = false;
    bool noWorkspaceAppearance = false;
    QString profileName;
    /** A mailto: URL to compose to */
    QString mailtoUrl;
    /** A Message-ID, from --message-id or a mid: URL */
    QString messageId;
    QString nextcloudShare;
    /** Absolute paths or URLs of the files to attach */
    QStringList attachments;
};

/** What the arguments in @arg parser ask for; relative attachment paths are
resolved against @arg workingDirectory, because a running copy that handles the
request has another working folder */
Request read(const QCommandLineParser &parser, const QDir &workingDirectory);

} // namespace CommandLine

} // namespace UiUtils
