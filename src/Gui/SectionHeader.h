/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#ifndef GUI_SECTIONHEADER_H
#define GUI_SECTIONHEADER_H

#include <QToolButton>

namespace Gui {

/** @short A flat accordion header, drawn like the section titles of Plasma Opus

The title is dimmed and starts at the leading edge. An icon, when the header has
one, sits before the title. An expandable header draws a caret at the trailing
edge which points down while its section is expanded. A mnemonic in the title is
underlined in the accent color. Everything mirrors in right-to-left layouts.
*/
class SectionHeader : public QToolButton
{
    Q_OBJECT
public:
    explicit SectionHeader(QWidget *parent = nullptr);

    /** Whether the header draws a caret for a section it shows and hides */
    bool isExpandable() const
    {
        return m_expandable;
    }
    void setExpandable(bool expandable);

    /** Whether the caret shows an expanded section */
    bool isExpanded() const
    {
        return m_expanded;
    }
    void setExpanded(bool expanded);

    /** Where the icon, the title and the caret are drawn; empty when there is none */
    QRect iconRect() const;
    QRect titleRect() const;
    QRect caretRect() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int iconExtent() const;

    bool m_expandable = false;
    bool m_expanded = false;
};

}

#endif
