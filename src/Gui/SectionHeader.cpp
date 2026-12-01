/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "SectionHeader.h"

#include <QStyleOptionToolButton>
#include <QStylePainter>
#include <QTextBoundaryFinder>
#include <QTextCharFormat>
#include <QTextLayout>

namespace {

constexpr int margin = 8;
constexpr int spacing = 6;

struct Title {
    QString text;
    int mnemonic = -1;
};

/** The title without its mnemonic marker, and where the mnemonic is */
Title parseTitle(const QString &source)
{
    Title result;
    for (qsizetype i = 0; i < source.size(); ++i) {
        if (source.at(i) == QLatin1Char('&') && i + 1 < source.size()) {
            if (source.at(i + 1) == QLatin1Char('&')) {
                result.text.append(QLatin1Char('&'));
                ++i;
            } else if (result.mnemonic < 0) {
                result.mnemonic = int(result.text.size());
            }
        } else {
            result.text.append(source.at(i));
        }
    }
    return result;
}

}

namespace Gui {

SectionHeader::SectionHeader(QWidget *parent)
    : QToolButton(parent)
{
    setAutoRaise(true);
    setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFocusPolicy(Qt::StrongFocus);
}

void SectionHeader::setExpandable(bool expandable)
{
    if (m_expandable == expandable)
        return;
    m_expandable = expandable;
    updateGeometry();
    update();
}

void SectionHeader::setExpanded(bool expanded)
{
    if (m_expanded == expanded)
        return;
    m_expanded = expanded;
    update();
}

int SectionHeader::iconExtent() const
{
    return style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, this);
}

QRect SectionHeader::iconRect() const
{
    if (icon().isNull())
        return QRect();
    const int size = iconExtent();
    return QStyle::visualRect(layoutDirection(), rect(), QRect(margin, (height() - size) / 2, size, size));
}

QRect SectionHeader::caretRect() const
{
    if (!m_expandable)
        return QRect();
    const int size = iconExtent();
    return QStyle::visualRect(
        layoutDirection(), rect(), QRect(width() - margin - size, (height() - size) / 2, size, size));
}

QRect SectionHeader::titleRect() const
{
    int start = margin;
    int end = width() - margin;
    if (!icon().isNull())
        start += iconExtent() + spacing;
    if (m_expandable)
        end -= iconExtent() + spacing;
    return QStyle::visualRect(layoutDirection(), rect(), QRect(start, 0, qMax(0, end - start), height()));
}

QSize SectionHeader::sizeHint() const
{
    ensurePolished();
    const int extent = iconExtent();
    int width = 2 * margin + fontMetrics().horizontalAdvance(parseTitle(text()).text);
    if (!icon().isNull())
        width += extent + spacing;
    if (m_expandable)
        width += extent + spacing;
    const int height = qMax(fontMetrics().height(), extent) + margin;
    QStyleOptionToolButton option;
    initStyleOption(&option);
    return style()
        ->sizeFromContents(QStyle::CT_ToolButton, &option, QSize(width, height), this)
        .expandedTo(QSize(width, height));
}

QSize SectionHeader::minimumSizeHint() const
{
    const QSize hint = sizeHint();
    int width = 2 * margin + fontMetrics().horizontalAdvance(QChar(0x2026));
    if (!icon().isNull())
        width += iconExtent() + spacing;
    if (m_expandable)
        width += iconExtent() + spacing;
    return QSize(width, hint.height());
}

void SectionHeader::paintEvent(QPaintEvent *)
{
    QStylePainter painter(this);
    QStyleOptionToolButton option;
    initStyleOption(&option);
    option.text.clear();
    option.icon = QIcon();
    option.arrowType = Qt::NoArrow;
    option.features &= ~QStyleOptionToolButton::Arrow;
    // The caret shows whether the section is open; a checked row which is not a section stays highlighted
    if (m_expandable)
        option.state &= ~QStyle::State_On;
    painter.drawComplexControl(QStyle::CC_ToolButton, option);

    const QRect iconArea = iconRect();
    if (!iconArea.isNull()) {
        const QIcon::Mode mode = !isEnabled() ? QIcon::Disabled : underMouse() ? QIcon::Active : QIcon::Normal;
        icon().paint(&painter, iconArea, Qt::AlignCenter, mode, isChecked() && !m_expandable ? QIcon::On : QIcon::Off);
    }

    const QRect textArea = titleRect();
    const Title title = parseTitle(text());
    const bool rtl = layoutDirection() == Qt::RightToLeft;
    const QString displayed
        = fontMetrics().elidedText(title.text, rtl ? Qt::ElideLeft : Qt::ElideRight, textArea.width());
    int mnemonic = title.mnemonic;
    if (displayed != title.text) {
        if (rtl && displayed.startsWith(QChar(0x2026))) {
            mnemonic -= int(title.text.size() - displayed.size());
            if (mnemonic <= 0)
                mnemonic = -1;
        } else if (!rtl && displayed.endsWith(QChar(0x2026))) {
            if (mnemonic >= displayed.size() - 1)
                mnemonic = -1;
        } else {
            mnemonic = -1;
        }
    }
    QTextLayout textLayout(displayed, font());
    QTextOption textOption;
    textOption.setTextDirection(layoutDirection());
    textOption.setAlignment(QStyle::visualAlignment(layoutDirection(), Qt::AlignLeft));
    textLayout.setTextOption(textOption);
    if (mnemonic >= 0 && mnemonic < displayed.size()) {
        QTextBoundaryFinder boundary(QTextBoundaryFinder::Grapheme, displayed);
        boundary.setPosition(mnemonic);
        const int end = int(boundary.toNextBoundary());
        QTextLayout::FormatRange range;
        range.start = mnemonic;
        range.length = end > mnemonic ? end - mnemonic : 1;
        range.format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
        range.format.setUnderlineColor(option.palette.color(QPalette::Accent));
        textLayout.setFormats({range});
    }
    textLayout.beginLayout();
    QTextLine line = textLayout.createLine();
    if (line.isValid()) {
        line.setLineWidth(textArea.width());
        line.setPosition(QPointF(0, (textArea.height() - line.height()) / 2));
    }
    textLayout.endLayout();

    // Dim at paint time so that the title follows palette and color scheme changes; a selected row keeps full contrast
    QPalette dimmed = palette();
    if (!(isChecked() && !m_expandable))
        dimmed.setColor(QPalette::ButtonText, dimmed.color(QPalette::Disabled, QPalette::WindowText));
    painter.setPen(dimmed.color(QPalette::ButtonText));
    textLayout.draw(&painter, textArea.topLeft());

    const QRect caretArea = caretRect();
    if (!caretArea.isNull()) {
        QStyleOption caret;
        caret.initFrom(this);
        caret.palette = dimmed;
        caret.rect = caretArea;
        const auto indicator = m_expanded ? QStyle::PE_IndicatorArrowDown
            : rtl                         ? QStyle::PE_IndicatorArrowLeft
                                          : QStyle::PE_IndicatorArrowRight;
        painter.drawPrimitive(indicator, caret);
    }
}

}
