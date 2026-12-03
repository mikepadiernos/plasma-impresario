/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "UiUtils/SettingsSearch.h"

namespace UiUtils {

namespace SettingsSearch {

QString fold(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_KD);
    QString folded;
    folded.reserve(decomposed.size());
    bool separate = false;
    for (qsizetype i = 0; i < decomposed.size(); ++i) {
        const QChar c = decomposed.at(i);
        if (c == QLatin1Char('&')) {
            // A mnemonic marks the next letter and is not part of the word; "&&" is a literal ampersand
            if (i + 1 < decomposed.size() && decomposed.at(i + 1) == QLatin1Char('&')) {
                ++i;
                separate = true;
            }
            continue;
        }
        switch (c.category()) {
        case QChar::Mark_NonSpacing:
        case QChar::Mark_SpacingCombining:
        case QChar::Mark_Enclosing:
            // The accents which the decomposition split from their letters
            continue;
        default:
            break;
        }
        if (c.isLetterOrNumber() || c.isSurrogate()) {
            if (separate && !folded.isEmpty())
                folded.append(QLatin1Char(' '));
            separate = false;
            folded.append(c);
        } else {
            separate = true;
        }
    }
    return folded.toCaseFolded();
}

QString keywords(const QStringList &texts)
{
    QStringList folded;
    for (const QString &text : texts) {
        const QString words = fold(text);
        if (!words.isEmpty() && !folded.contains(words))
            folded.append(words);
    }
    return folded.join(QLatin1Char('\n'));
}

bool matches(const QString &keywords, const QString &query)
{
    const QStringList words = fold(query).split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString &word : words) {
        if (!keywords.contains(word))
            return false;
    }
    return true;
}

}

}
