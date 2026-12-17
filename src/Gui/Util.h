/* Copyright (C) 2006 - 2011 Thomas Gahr <thomas.gahr@physik.uni-muenchen.de>
   Copyright (C) 2006 - 2014 Jan Kundrát <jkt@flaska.net>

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


#ifndef GUI_UTIL_H
#define GUI_UTIL_H

#include <QMessageBox>
#include <QString>

class QColor;
class QFont;
class QSettings;
class QToolBar;
class QWidget;

namespace Gui
{

namespace Util
{

QString pkgDataDir();

int askForSomethingUnlessTold(const QString &title, const QString &message, const QString &settingsName,
                              QMessageBox::StandardButtons buttons, QWidget *parent, QSettings *settings);

QString resizedImageAsDataUrl(const QString &fileName, const int extent);

void messageBoxCritical(QWidget *parent, const QString &title, const QString &message);
void messageBoxWarning(QWidget *parent, const QString &title, const QString &message);

bool isFromDistinctImapAccount(QDropEvent* de);

QString cssWarningBorder();

/** The folder in which the user last saved an attachment or a message, or else the download folder */
QString savedFilesFolder();

/** Remember the folder of @arg filePath, a file which the user just saved, for the next save and Find Saved Files */
void rememberSavedFile(const QString &filePath);

/** Name the button which Qt adds to @arg toolBar for the actions which do not fit, so screen readers announce it */
void nameOverflowButton(QToolBar *toolBar);

} // namespace Util

} // namespace Gui

#endif // GUI_UTIL_H
