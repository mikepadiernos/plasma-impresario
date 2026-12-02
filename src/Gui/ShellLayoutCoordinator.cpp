/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "ShellLayoutCoordinator.h"

#include <algorithm>

#include <QDataStream>
#include <QEvent>
#include <QSettings>
#include <QSplitter>

#include "EmbeddedPanel.h"

namespace Gui {

namespace {

int splitterExtent(const QSplitter *splitter, const QWidget *widget) {
  return splitter->orientation() == Qt::Horizontal ? widget->width()
                                                   : widget->height();
}

int hintExtent(const QSplitter *splitter, const QWidget *widget) {
  const QSize hint = widget->sizeHint();
  return splitter->orientation() == Qt::Horizontal ? hint.width()
                                                   : hint.height();
}

QString panelExtentKey(const EmbeddedPanel *panel) {
  return QStringLiteral("embeddedPanel%1Extent").arg(panel->descriptor().id);
}

} // namespace

ShellLayoutCoordinator::ShellLayoutCoordinator(QObject *parent)
    : QObject(parent) {}

void ShellLayoutCoordinator::attach(const Splitters &splitters,
                                    ContentCheck hasContent) {
  m_splitters = splitters;
  m_hasContent = std::move(hasContent);
  m_left.widget = splitters.left;
  m_right.widget = splitters.right;
  m_footer.widget = splitters.footer;

  for (QSplitter *splitter : {splitters.row, splitters.body})
    connect(splitter, &QSplitter::splitterMoved, this,
            &ShellLayoutCoordinator::rememberShellExtents);
  // Region sizes can only be applied once the shell has its real size
  splitters.row->installEventFilter(this);
  splitters.body->installEventFilter(this);

  for (QSplitter *region : {splitters.readerColumn, splitters.left,
                            splitters.right, splitters.footer}) {
    connect(region, &QSplitter::splitterMoved, this,
            [this, region]() { rememberPanelExtents(region); });
    region->installEventFilter(this);
  }
}

bool ShellLayoutCoordinator::isAttached() const { return m_splitters.row; }

void ShellLayoutCoordinator::setTabBar(QWidget *tabBar) { m_tabBar = tabBar; }

ShellLayoutCoordinator::ShellRegion &
ShellLayoutCoordinator::state(Region region) {
  switch (region) {
  case Region::Left:
    return m_left;
  case Region::Right:
    return m_right;
  case Region::Footer:
    break;
  }
  return m_footer;
}

const ShellLayoutCoordinator::ShellRegion &
ShellLayoutCoordinator::state(Region region) const {
  return const_cast<ShellLayoutCoordinator *>(this)->state(region);
}

QSplitter *ShellLayoutCoordinator::region(Region region) const {
  return state(region).widget;
}

int ShellLayoutCoordinator::extent(Region region) const {
  return state(region).extent;
}

bool ShellLayoutCoordinator::isShown(Region region) const {
  return state(region).shown;
}

void ShellLayoutCoordinator::rememberShellExtents() {
  for (ShellRegion *region : {&m_left, &m_right, &m_footer}) {
    if (!region->widget || !region->shown)
      continue;
    auto parent = qobject_cast<QSplitter *>(region->widget->parentWidget());
    if (!parent)
      continue;
    const int index = parent->indexOf(region->widget);
    const auto sizes = parent->sizes();
    int total = 0;
    for (int size : sizes)
      total += size;
    if (total <= 0 || index < 0)
      continue;
    region->collapsed = sizes.at(index) == 0;
    if (!region->collapsed)
      region->extent = sizes.at(index);
  }
}

void ShellLayoutCoordinator::swapSideExtents() {
  rememberShellExtents();
  std::swap(m_left.extent, m_right.extent);
  std::swap(m_left.collapsed, m_right.collapsed);
}

void ShellLayoutCoordinator::updateRegions(bool rememberCurrent, bool force) {
  if (!isAttached())
    return;
  if (rememberCurrent && m_regionsInitialized)
    rememberShellExtents();

  bool rowChanged = force || !m_regionsInitialized;
  bool bodyChanged = rowChanged;
  for (ShellRegion *region : {&m_left, &m_right, &m_footer}) {
    const bool shown = m_hasContent && m_hasContent(region->widget);
    if (shown != region->shown) {
      (region == &m_footer ? bodyChanged : rowChanged) = true;
      region->shown = shown;
    }
    region->widget->setVisible(shown);
  }
  m_regionsInitialized = true;
  m_rowSizesPending = m_rowSizesPending || rowChanged;
  m_bodySizesPending = m_bodySizesPending || bodyChanged;
  applyPendingSizes();
  fitPanelRegions();
}

void ShellLayoutCoordinator::applyPendingSizes(QSplitter *only) {
  if (!isAttached())
    return;
  auto apply = [](QSplitter *splitter, QWidget *main,
                  const QList<const ShellRegion *> &regions) {
    int available = splitterExtent(splitter, splitter);
    QList<int> sizes;
    int used = 0;
    int visibleCount = 0;
    int mainIndex = -1;
    for (int i = 0; i < splitter->count(); ++i) {
      QWidget *widget = splitter->widget(i);
      int size = 0;
      if (widget == main) {
        mainIndex = i;
        ++visibleCount;
      } else {
        for (const ShellRegion *region : regions) {
          if (region->widget != widget || !region->shown)
            continue;
          ++visibleCount;
          if (region->collapsed) {
            size = 0;
          } else {
            size = region->extent > 0 ? region->extent
                                      : hintExtent(splitter, widget);
            // A region never takes more than two fifths of the shell
            size = std::clamp(size, 1, std::max(1, available * 2 / 5));
          }
        }
      }
      used += size;
      sizes.append(size);
    }
    available -= splitter->handleWidth() * std::max(0, visibleCount - 1);
    if (mainIndex >= 0)
      sizes[mainIndex] = std::max(1, available - used);
    splitter->setSizes(sizes);
  };
  // Until a splitter is laid out, its size says nothing about the space its
  // regions will share
  auto ready = [only](QSplitter *splitter) {
    return (!only || only == splitter) && splitter->isVisible() &&
           splitterExtent(splitter, splitter) > 0;
  };
  if (m_rowSizesPending && ready(m_splitters.row)) {
    m_rowSizesPending = false;
    apply(m_splitters.row, m_splitters.mainArea, {&m_left, &m_right});
  }
  if (m_bodySizesPending && ready(m_splitters.body)) {
    m_bodySizesPending = false;
    apply(m_splitters.body, m_splitters.row, {&m_footer});
  }
}

void ShellLayoutCoordinator::rememberPanelExtents(QSplitter *region) {
  const QList<int> sizes = region->sizes();
  for (int i = 0; i < region->count(); ++i) {
    auto *panel = qobject_cast<EmbeddedPanel *>(region->widget(i));
    if (panel && !panel->isHidden() && sizes.at(i) > 0)
      m_panelExtents.insert(panel, sizes.at(i));
  }
}

void ShellLayoutCoordinator::forgetPanelExtent(EmbeddedPanel *panel) {
  m_panelExtents.remove(panel);
}

int ShellLayoutCoordinator::panelExtent(EmbeddedPanel *panel) const {
  return m_panelExtents.value(panel, 0);
}

void ShellLayoutCoordinator::fitPanelRegions() {
  if (!isAttached())
    return;
  for (QSplitter *region : {m_splitters.readerColumn, m_splitters.left,
                            m_splitters.right, m_splitters.footer})
    fitPanelRegion(region);
}

void ShellLayoutCoordinator::fitPanelRegion(QSplitter *region) {
  const int available = splitterExtent(region, region);
  if (!region->isVisible() || available <= 0) {
    m_panelRegionsPending.insert(region);
    return;
  }
  m_panelRegionsPending.remove(region);

  int shownPanels = 0;
  const int tabBarIndex =
      m_tabBar && !m_tabBar->isHidden() ? region->indexOf(m_tabBar) : -1;
  for (int i = 0; i < region->count(); ++i) {
    if (qobject_cast<EmbeddedPanel *>(region->widget(i)) &&
        !region->widget(i)->isHidden())
      ++shownPanels;
  }
  if (!shownPanels && tabBarIndex < 0)
    return;

  // The splitter gives a panel shown after the region was laid out only its
  // minimum size, so size every shown panel explicitly: its remembered size, or
  // its size hint. Side by side, panels share the width.
  const bool horizontal = region->orientation() == Qt::Horizontal;
  QList<int> sizes;
  int anchorIndex = -1;
  int shown = 0;
  int panelTotal = 0;
  int fixed = 0;
  for (int i = 0; i < region->count(); ++i) {
    QWidget *widget = region->widget(i);
    int size = 0;
    if (!widget->isHidden()) {
      ++shown;
      if (i == tabBarIndex) {
        // The tab bar keeps the size of its tabs
        size = hintExtent(region, widget);
        fixed += size;
      } else if (auto *panel = qobject_cast<EmbeddedPanel *>(widget)) {
        size = m_panelExtents.value(panel, 0);
        if (size <= 0)
          size = horizontal ? std::max(panel->sizeHint().width(),
                                       available / shownPanels)
                            : panel->sizeHint().height();
        panelTotal += size;
      } else {
        anchorIndex = i;
      }
    }
    sizes.append(size);
  }
  const int space =
      available - region->handleWidth() * std::max(0, shown - 1) - fixed;
  if (space <= 0 || (panelTotal <= 0 && anchorIndex < 0))
    return;
  // The mailbox tree or the reader keeps at least a third of its region;
  // without either, the panels fill it.
  const int panelSpace =
      anchorIndex >= 0 ? std::min(panelTotal, space * 2 / 3) : space;
  for (int i = 0; i < sizes.size(); ++i) {
    if (i != anchorIndex && i != tabBarIndex && sizes.at(i) > 0 &&
        panelTotal > 0)
      sizes[i] =
          std::max(1, int(qint64(sizes.at(i)) * panelSpace / panelTotal));
  }
  if (anchorIndex >= 0)
    sizes[anchorIndex] = std::max(1, space - panelSpace);
  region->setSizes(sizes);
}

void ShellLayoutCoordinator::saveExtents(QSettings &settings,
                                         const QList<EmbeddedPanel *> &panels) {
  rememberShellExtents();
  settings.setValue(QStringLiteral("shellLeftColumnWidth"), m_left.extent);
  settings.setValue(QStringLiteral("shellRightColumnWidth"), m_right.extent);
  settings.setValue(QStringLiteral("shellFooterHeight"), m_footer.extent);
  settings.setValue(QStringLiteral("shellLeftColumnCollapsed"),
                    m_left.collapsed);
  settings.setValue(QStringLiteral("shellRightColumnCollapsed"),
                    m_right.collapsed);
  settings.setValue(QStringLiteral("shellFooterCollapsed"), m_footer.collapsed);
  // Only sizes picked by moving a divider are kept; the others follow the
  // panels' size hints.
  for (EmbeddedPanel *panel : panels) {
    if (const int extent = m_panelExtents.value(panel, 0); extent > 0)
      settings.setValue(panelExtentKey(panel), extent);
    else
      settings.remove(panelExtentKey(panel));
  }
}

void ShellLayoutCoordinator::restoreExtents(
    const QSettings &settings, const QList<EmbeddedPanel *> &panels,
    bool swapSides) {
  m_panelExtents.clear();
  for (EmbeddedPanel *panel : panels) {
    bool ok = false;
    const int extent = settings.value(panelExtentKey(panel)).toInt(&ok);
    if (ok && extent > 0)
      m_panelExtents.insert(panel, extent);
  }
  auto readExtent = [&settings](const QString &key, int &extent) {
    bool ok = false;
    const int value = settings.value(key).toInt(&ok);
    if (ok && value > 0)
      extent = value;
  };
  readExtent(QStringLiteral("shellLeftColumnWidth"),
             swapSides ? m_right.extent : m_left.extent);
  readExtent(QStringLiteral("shellRightColumnWidth"),
             swapSides ? m_left.extent : m_right.extent);
  readExtent(QStringLiteral("shellFooterHeight"), m_footer.extent);
  auto readCollapsed = [&settings](const QString &key, bool &collapsed) {
    collapsed = settings.value(key, false).toBool();
  };
  readCollapsed(QStringLiteral("shellLeftColumnCollapsed"),
                swapSides ? m_right.collapsed : m_left.collapsed);
  readCollapsed(QStringLiteral("shellRightColumnCollapsed"),
                swapSides ? m_left.collapsed : m_right.collapsed);
  readCollapsed(QStringLiteral("shellFooterCollapsed"), m_footer.collapsed);
}

QList<int> ShellLayoutCoordinator::savedSplitterSizes(const QByteArray &state) {
  // The header of QSplitter::saveState() has not changed since Qt 4
  constexpr qint32 splitterMagic = 0xff;
  QDataStream stream(state);
  stream.setVersion(QDataStream::Qt_5_0);
  qint32 marker = 0;
  qint32 version = 0;
  QList<int> sizes;
  stream >> marker >> version >> sizes;
  if (stream.status() != QDataStream::Ok || marker != splitterMagic)
    return {};
  return sizes;
}

bool ShellLayoutCoordinator::eventFilter(QObject *watched, QEvent *event) {
  if (event->type() != QEvent::Resize && event->type() != QEvent::Show)
    return false;
  // A hidden splitter receives its pending resize before it becomes visible,
  // so also look at the show event
  if (watched == m_splitters.row || watched == m_splitters.body) {
    applyPendingSizes(static_cast<QSplitter *>(watched));
  } else if (auto *region = qobject_cast<QSplitter *>(watched);
             region && m_panelRegionsPending.contains(region)) {
    fitPanelRegion(region);
  }
  return false;
}

} // namespace Gui
