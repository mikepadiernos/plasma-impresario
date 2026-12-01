// SPDX-License-Identifier: GPL-3.0-or-later
// GPL-3.0-or-later because it is built with Plasma Opus's sources.
//
// Runs Plasma Opus's theme profile and keymap reader and writer on files, so
// that tests can exchange files with the real implementation. Every command
// prints one JSON object: {"ok": true, ...} with what was read, or
// {"ok": false, "error": ...} with Plasma Opus's reason for refusing the file.
//
//   theme-read FILE              read a theme profile
//   theme-rewrite FILE OUT       read a theme profile and export it to OUT
//   theme-defaults OUT           export a profile of Plasma Opus's defaults
//   keymap-read FILE             read a keymap file
//   keymap-rewrite FILE OUT      read a keymap file and export it to OUT

#include "keymapfile.h"
#include "settings.h"
#include "themeprofiles.h"

#include <KConfigSkeleton>

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTextStream>

namespace {
int print(const QJsonObject &object)
{
    QTextStream(stdout) << QJsonDocument(object).toJson(QJsonDocument::Compact) << '\n';
    return object.value(QStringLiteral("ok")).toBool() ? 0 : 1;
}

int refuse(const QString &error)
{
    return print({{QStringLiteral("ok"), false}, {QStringLiteral("error"), error}});
}

QJsonObject themeResult(
    const KCoreConfigSkeleton *settings, const ThemeProfiles::Profile &profile, const QStringList &warnings)
{
    QJsonObject values;
    for (const KConfigSkeletonItem *item : ThemeProfiles::items(settings)) {
        if (profile.values.contains(item->name())) {
            values.insert(item->name(), ThemeProfiles::encodeValue(item, profile.values.value(item->name())));
        }
    }
    return {{QStringLiteral("ok"), true}, {QStringLiteral("name"), profile.name}, {QStringLiteral("values"), values},
        {QStringLiteral("warnings"), QJsonArray::fromStringList(warnings)}};
}

QJsonObject keymapResult(const KeymapFile::Keymap &keymap, const QStringList &warnings)
{
    QJsonObject actions;
    for (const auto &[name, shortcuts] : keymap.actions) {
        QJsonArray texts;
        for (const QKeySequence &shortcut : shortcuts) {
            texts.append(shortcut.toString(QKeySequence::PortableText));
        }
        actions.insert(name, texts);
    }
    return {{QStringLiteral("ok"), true}, {QStringLiteral("actions"), actions},
        {QStringLiteral("settings"), QJsonObject::fromVariantMap(keymap.settings)},
        {QStringLiteral("warnings"), QJsonArray::fromStringList(warnings)}};
}
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QGuiApplication app(argc, argv);
    const QStringList args = app.arguments().mid(1);
    const QString command = args.value(0);
    const KCoreConfigSkeleton *settings = Settings::self();
    QString error;
    QStringList warnings;

    if ((command == QLatin1String("theme-read") || command == QLatin1String("theme-rewrite"))
        && args.size() == (command == QLatin1String("theme-read") ? 2 : 3)) {
        const std::optional<ThemeProfiles::Profile> profile
            = ThemeProfiles::importFile(settings, args.at(1), &error, &warnings);
        if (!profile) {
            return refuse(error);
        }
        if (args.size() == 3) {
            if (const QString failure = ThemeProfiles::exportFile(settings, *profile, args.at(2)); !failure.isEmpty()) {
                return refuse(failure);
            }
        }
        return print(themeResult(settings, *profile, warnings));
    }
    if (command == QLatin1String("theme-defaults") && args.size() == 2) {
        const ThemeProfiles::Profile profile{
            QString(), QStringLiteral("Plasma Opus defaults"), ThemeProfiles::defaults(settings)};
        if (const QString failure = ThemeProfiles::exportFile(settings, profile, args.at(1)); !failure.isEmpty()) {
            return refuse(failure);
        }
        return print(themeResult(settings, profile, {}));
    }
    if ((command == QLatin1String("keymap-read") || command == QLatin1String("keymap-rewrite"))
        && args.size() == (command == QLatin1String("keymap-read") ? 2 : 3)) {
        const std::optional<KeymapFile::Keymap> keymap
            = KeymapFile::importFile(args.at(1), settings, &error, &warnings);
        if (!keymap) {
            return refuse(error);
        }
        if (args.size() == 3) {
            if (const QString failure = KeymapFile::exportFile(*keymap, settings, args.at(2)); !failure.isEmpty()) {
                return refuse(failure);
            }
        }
        return print(keymapResult(*keymap, warnings));
    }
    QTextStream(stderr) << "usage: plasma-opus-interop theme-read FILE | theme-rewrite FILE OUT | theme-defaults OUT | "
                           "keymap-read FILE | keymap-rewrite FILE OUT\n";
    return 2;
}
