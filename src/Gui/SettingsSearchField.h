/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QWidget>

class KPageWidget;
class QAbstractItemView;
class QLabel;
class QLineEdit;

namespace Gui {

/** @short Finds the groups of a KPageWidget by the text of their options

KPageView's own search field matches labels, buttons and choices, but not section titles, not without accents and
without saying when nothing matches. This field takes its place: the groups whose title or shown options contain every
word typed stay listed, folded as UiUtils::SettingsSearch does, and the others are hidden until the search is cleared.
When the shown group no longer matches, the first one that does is shown. When none does, a note says so.
*/
class SettingsSearchField : public QWidget
{
    Q_OBJECT
public:
    /** Call it once the pages are added. It takes the place of KPageView's own field when there is one; otherwise
     * isInPageView() is false and the caller lays it out */
    explicit SettingsSearchField(KPageWidget *pages, QWidget *parent = nullptr);

    QLineEdit *lineEdit() const;
    /** @short The note shown while no group matches */
    QLabel *noMatchNote() const;
    bool isInPageView() const;

    /** @short What the search looks through on @arg page: the labels, buttons, section titles, choices and
     * placeholders of the widgets that are not hidden */
    static QStringList searchableTexts(const QWidget *page);

public slots:
    /** @short Show the groups which match the text of the field; the text is read again, as options may change */
    void filter();

private:
    QAbstractItemView *groupList() const;

    KPageWidget *m_pages;
    QLineEdit *m_lineEdit;
    QLabel *m_noMatch;
    bool m_inPageView = false;
};

}
