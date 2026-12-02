// SPDX-License-Identifier: GPL-3.0-or-later
// PageBar — the strip of page buttons (Media · Edit · Color · Deliver) at the bottom.
#pragma once

#include <QList>
#include "ui/common/ChromeBar.h"

class QAction;
class QHBoxLayout;
class QToolButton;

namespace kk {

/// Bottom bar with one button per page. Each button shows a page action (checkable, in an
/// exclusive group owned by MainWindow), so clicking, the View menu and Shift+N shortcuts all
/// stay in sync. Object name "PageBar" for the style sheet.
class PageBar : public ChromeBar
{
    Q_OBJECT
public:
    /// Creates an empty bar.
    explicit PageBar(QWidget* parent = nullptr);

    /// Appends a button for @p pageAction (icon + text).
    void addPageAction(QAction* pageAction);

    /// Small buttons at the right end (Project Manager, Project Settings in R21's place): each
    /// triggers @p action and shows the icon @p iconName with the action's text as tooltip.
    void addTrailingAction(QAction* action, const QString& iconName);

    /// Puts @p widget at the left end of the bar (the Vim mode line, spec section 83).
    void setLeadingWidget(QWidget* widget);
    /// A widget laid over the whole bar when shown (the Vim `:` line replaces the mode line).
    /// Not owned by the layout; follows the bar's size.
    void setOverlayWidget(QWidget* widget);
    [[nodiscard]] QWidget* overlayWidget() const { return m_overlay; }

protected:
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    void applyLook();
    QList<QToolButton*> m_pageButtons;
    QHBoxLayout* m_buttons = nullptr;
    QHBoxLayout* m_root = nullptr;
    QWidget* m_brand = nullptr; ///< app icon and name at the left (Kinoklip style)
    QWidget* m_trailing = nullptr; ///< same width as m_brand, so the pages stay centred
    QHBoxLayout* m_trailingLayout = nullptr;
    QList<QToolButton*> m_trailingButtons;
    QWidget* m_overlay = nullptr;
};

} // namespace kk
