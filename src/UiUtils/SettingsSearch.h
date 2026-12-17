/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QString>
#include <QStringList>

namespace UiUtils {

/** @short How the settings dialog's search matches the text of a group's options

A group is found by the words on its page: its title and the labels, buttons, section titles and choices of its
options. Text is compared folded, so that case, accents, keyboard mnemonics and punctuation do not matter: "cafe"
finds "Café", and "vim like" finds "Vim-like". The dialog collects the text; these functions only compare it.
*/
namespace SettingsSearch {

/** @short @arg text in lower case, without accents or mnemonics, and with any run of punctuation or spaces turned
 * into one space

"&Save" becomes "save", and the "&&" of a literal ampersand separates words.
*/
QString fold(const QString &text);

/** @short The searchable text of a group whose options say @arg texts: each folded, without repeats or empty ones,
 * one per line so that a word does not run from one option into the next */
QString keywords(const QStringList &texts);

/** @short Whether every word of @arg query occurs in @arg keywords, made by keywords(); an empty query matches all */
bool matches(const QString &keywords, const QString &query);

}

}
