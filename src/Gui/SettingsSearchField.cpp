/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "Gui/SettingsSearchField.h"

#include <QAbstractButton>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListView>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTreeView>
#include <QVBoxLayout>

#include <KLocalizedString>
#include <KPageWidget>
#include <KPageWidgetModel>

#include "UiUtils/SettingsSearch.h"

namespace Gui {

namespace {

KPageWidgetModel *pageModel(const KPageWidget *pages)
{
    return qobject_cast<KPageWidgetModel *>(pages->model());
}

QList<const QWidget *> pageWidgets(const KPageWidget *pages)
{
    QList<const QWidget *> widgets;
    if (const KPageWidgetModel *model = pageModel(pages)) {
        for (int row = 0; row < model->rowCount(); ++row) {
            if (const KPageWidgetItem *item = model->item(model->index(row, 0)))
                widgets.append(item->widget());
        }
    }
    return widgets;
}

/** @short Whether @arg widget is part of KPageView itself rather than of one of its pages */
bool inPageView(const QWidget *widget, const KPageWidget *pages, const QList<const QWidget *> &pageWidgets)
{
    for (const QWidget *w = widget; w && w != pages; w = w->parentWidget()) {
        if (pageWidgets.contains(w))
            return false;
    }
    return true;
}

QString plainText(const QLabel *label)
{
    const QString text = label->text();
    const bool rich
        = label->textFormat() == Qt::RichText || (label->textFormat() == Qt::AutoText && Qt::mightBeRichText(text));
    return rich ? QTextDocumentFragment::fromHtml(text).toPlainText() : text;
}

} // namespace

SettingsSearchField::SettingsSearchField(KPageWidget *pages, QWidget *parent)
    : QWidget(parent)
    , m_pages(pages)
    , m_lineEdit(new QLineEdit(this))
    , m_noMatch(new QLabel(this))
{
    setObjectName(QStringLiteral("settingsSearch"));
    m_lineEdit->setObjectName(QStringLiteral("settingsSearchField"));
    m_lineEdit->setPlaceholderText(i18nc("@info:placeholder", "Search settings…"));
    m_lineEdit->setAccessibleName(i18nc("@label accessible name", "Search settings"));
    m_lineEdit->setClearButtonEnabled(true);
    m_noMatch->setObjectName(QStringLiteral("settingsSearchNoMatch"));
    m_noMatch->setWordWrap(true);
    m_noMatch->setTextFormat(Qt::PlainText);
    m_noMatch->hide();
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_lineEdit);
    layout->addWidget(m_noMatch);

    // KPageView's own field, when this version of KWidgetsAddons has one, would hide the groups by its own rules
    const QList<const QWidget *> widgets = pageWidgets(pages);
    const auto edits = pages->findChildren<QLineEdit *>();
    for (QLineEdit *edit : edits) {
        if (edit == m_lineEdit || !inPageView(edit, pages, widgets))
            continue;
        QWidget *container = edit->parentWidget();
        if (!m_inPageView && container && container->layout()
            && container->layout()->replaceWidget(edit, this) != nullptr) {
            m_inPageView = true;
        }
        edit->clear();
        edit->hide();
    }

    connect(m_lineEdit, &QLineEdit::textChanged, this, &SettingsSearchField::filter);
}

QLineEdit *SettingsSearchField::lineEdit() const
{
    return m_lineEdit;
}

QLabel *SettingsSearchField::noMatchNote() const
{
    return m_noMatch;
}

bool SettingsSearchField::isInPageView() const
{
    return m_inPageView;
}

QStringList SettingsSearchField::searchableTexts(const QWidget *page)
{
    QStringList texts;
    if (!page)
        return texts;
    // Notes of what is missing and other rows shown only at times are found only while they are shown
    const auto shown = [page](const QWidget *widget) { return widget->isVisibleTo(page); };
    const auto labels = page->findChildren<QLabel *>();
    for (const QLabel *label : labels) {
        if (shown(label))
            texts.append(plainText(label));
    }
    const auto buttons = page->findChildren<QAbstractButton *>();
    for (const QAbstractButton *button : buttons) {
        if (shown(button))
            texts.append(button->text());
    }
    const auto boxes = page->findChildren<QGroupBox *>();
    for (const QGroupBox *box : boxes) {
        if (shown(box))
            texts.append(box->title());
    }
    const auto combos = page->findChildren<QComboBox *>();
    for (const QComboBox *combo : combos) {
        if (!shown(combo))
            continue;
        for (int i = 0; i < combo->count(); ++i)
            texts.append(combo->itemText(i));
    }
    const auto edits = page->findChildren<QLineEdit *>();
    for (const QLineEdit *edit : edits) {
        if (shown(edit))
            texts.append(edit->placeholderText());
    }
    return texts;
}

QAbstractItemView *SettingsSearchField::groupList() const
{
    const QList<const QWidget *> widgets = pageWidgets(m_pages);
    const auto views = m_pages->findChildren<QAbstractItemView *>();
    for (QAbstractItemView *view : views) {
        if (view->model() == m_pages->model() && inPageView(view, m_pages, widgets))
            return view;
    }
    return nullptr;
}

void SettingsSearchField::filter()
{
    KPageWidgetModel *model = pageModel(m_pages);
    if (!model)
        return;
    const QString query = m_lineEdit->text();
    QAbstractItemView *view = groupList();
    auto *list = qobject_cast<QListView *>(view);
    auto *tree = qobject_cast<QTreeView *>(view);
    KPageWidgetItem *current = m_pages->currentPage();
    KPageWidgetItem *firstMatch = nullptr;
    bool currentMatches = false;
    for (int row = 0; row < model->rowCount(); ++row) {
        const QModelIndex index = model->index(row, 0);
        KPageWidgetItem *item = model->item(index);
        if (!item)
            continue;
        QStringList texts{item->name(), item->header()};
        // An empty search matches every group, so the widgets are read only while there is something to find
        if (!query.trimmed().isEmpty())
            texts += searchableTexts(item->widget());
        const bool match = UiUtils::SettingsSearch::matches(UiUtils::SettingsSearch::keywords(texts), query);
        if (list)
            list->setRowHidden(row, !match);
        else if (tree)
            tree->setRowHidden(row, QModelIndex(), !match);
        if (match && !firstMatch)
            firstMatch = item;
        if (match && item == current)
            currentMatches = true;
    }
    if (firstMatch && !currentMatches)
        m_pages->setCurrentPage(firstMatch);

    const QString note = firstMatch
        ? QString()
        : i18nc("@info %1 is what was typed in the search field", "No settings match “%1”.", query.trimmed());
    m_noMatch->setText(note);
    m_noMatch->setVisible(!note.isEmpty());
    m_lineEdit->setAccessibleDescription(note);
}

} // namespace Gui
