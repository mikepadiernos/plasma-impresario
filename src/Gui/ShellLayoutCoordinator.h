/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <functional>

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>

class QSettings;
class QSplitter;
class QWidget;

namespace Gui {

class EmbeddedPanel;

/** @short Sizes of the shell's regions and of the panels inside them

The shell is a body splitter holding a row above the footer; the row holds the
left column, the main area and the right column. A region is shown only while
it has content and comes back at the size it had. Sizes can only be applied
once a splitter is laid out, so pending sizes wait for its first resize or
show. MainWindow builds the widgets and places them; this coordinator sizes
them and keeps the sizes across sessions.
*/
class ShellLayoutCoordinator : public QObject {
  Q_OBJECT
public:
  enum class Region { Left, Right, Footer };

  struct Splitters {
    /** The row above the footer */
    QSplitter *body = nullptr;
    /** The left column, the main area and the right column */
    QSplitter *row = nullptr;
    QWidget *mainArea = nullptr;
    QSplitter *left = nullptr;
    QSplitter *right = nullptr;
    QSplitter *footer = nullptr;
    /** The reader and the panels below it */
    QSplitter *readerColumn = nullptr;
  };
  /** Whether a region has anything to show */
  using ContentCheck = std::function<bool(const QSplitter *region)>;

  explicit ShellLayoutCoordinator(QObject *parent = nullptr);

  /** @short Start sizing @arg splitters, which must outlive this object's use */
  void attach(const Splitters &splitters, ContentCheck hasContent);
  bool isAttached() const;
  /** The tab bar keeps the size of its tabs when it sits in a panel region */
  void setTabBar(QWidget *tabBar);

  QSplitter *region(Region region) const;
  /** Size of @arg region when last shown, or -1 when it never was */
  int extent(Region region) const;
  bool isShown(Region region) const;

  /** @short Remember the size of each shown region */
  void rememberShellExtents();
  /** @short The side columns trade places, keeping their sizes */
  void swapSideExtents();
  /** @short Show the regions with content, hide the others, keep the main
   * area's share */
  void updateRegions(bool rememberCurrent = true, bool force = false);
  /** @short Give shown regions their remembered size once laid out */
  void applyPendingSizes(QSplitter *only = nullptr);

  /** @short Remember the size of each shown panel in @arg region */
  void rememberPanelExtents(QSplitter *region);
  void forgetPanelExtent(EmbeddedPanel *panel);
  /** Size picked for @arg panel by moving a divider, or 0 */
  int panelExtent(EmbeddedPanel *panel) const;
  /** @short Give the shown panels of every region their size */
  void fitPanelRegions();
  /** @short Give the shown panels of @arg region their remembered size or size
   * hint, once it is laid out */
  void fitPanelRegion(QSplitter *region);

  /** @short Write region and panel sizes into the current group of
   * @arg settings */
  void saveExtents(QSettings &settings, const QList<EmbeddedPanel *> &panels);
  /** @short Read what saveExtents() wrote; @arg swapSides when the mailbox
   * sidebar changed sides since */
  void restoreExtents(const QSettings &settings,
                      const QList<EmbeddedPanel *> &panels, bool swapSides);

  /** @short Pane sizes from QSplitter::saveState(), or empty */
  static QList<int> savedSplitterSizes(const QByteArray &state);

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  struct ShellRegion {
    QSplitter *widget = nullptr;
    int extent = -1;
    bool shown = false;
    // Dragged to zero; the last open extent is kept for when it reopens
    bool collapsed = false;
  };
  ShellRegion &state(Region region);
  const ShellRegion &state(Region region) const;

  Splitters m_splitters;
  ContentCheck m_hasContent;
  QPointer<QWidget> m_tabBar;
  ShellRegion m_left;
  ShellRegion m_right;
  ShellRegion m_footer;
  bool m_regionsInitialized = false;
  bool m_rowSizesPending = false;
  bool m_bodySizesPending = false;
  /** Size of each panel along its region after the user moved a divider */
  QHash<EmbeddedPanel *, int> m_panelExtents;
  /** Panel regions which still have to be fitted once they are laid out */
  QSet<QSplitter *> m_panelRegionsPending;
};

} // namespace Gui
