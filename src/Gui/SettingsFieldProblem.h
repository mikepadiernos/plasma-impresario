/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QString>

class QLineEdit;
class QWidget;

namespace Gui {

/** @short A mark on a text field which the settings dialog found to hold a problem when saving

The mark is a warning icon at the end of the field with the message as its tooltip. It stays until the text of the
field changes, so that the user can see what to fix. The message is also set as the accessible description.
*/
namespace SettingsFieldProblem {

/** @short Mark @arg field as holding a problem, and show @arg message next to it */
void show(QLineEdit *field, const QString &message);

/** @short Remove the mark of @arg field, if it has one, and restore its tooltip */
void clear(QLineEdit *field);

/** @short The first marked field below @arg root in the order of the widgets, or nullptr when none is marked */
QLineEdit *firstProblem(QWidget *root);

}

}
