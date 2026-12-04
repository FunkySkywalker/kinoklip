// SPDX-License-Identifier: GPL-3.0-or-later
// PageBar implementation.
#include "app/PageBar.h"
#include "app/AppInfo.h"

#include "ui/common/Icons.h"
#include "ui/common/Metrics.h"
#include "ui/common/SpringLoad.h"
#include "ui/common/StyleTokens.h"
#include "ui/common/UiFonts.h"

#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QPixmap>
#include <QEvent>
#include <QHBoxLayout>
#include <QToolButton>

namespace kk {

namespace {
constexpr int kBarHeight = metrics::kPageBarHeight;
constexpr int kIconSize = metrics::kTransportIconSize;
/// Equal button widths keep the seven pages evenly spaced like Resolve's page bar.
constexpr int kButtonMinWidth = 112;
} // namespace

PageBar::PageBar(QWidget* parent)
    : ChromeBar(ChromeBar::Fill::Header, ChromeBar::TopLine, parent)
{
    setObjectName(QStringLiteral("PageBar"));
    setFixedHeight(kBarHeight);
    m_root = new QHBoxLayout(this);
    m_root->setContentsMargins(metrics::kSpaceM, 0, metrics::kSpaceM, 0);
    // Left: the app icon and name (R21 shows its own name there); right: small project buttons.
    // Both sides get the same width so the page buttons sit in the middle of the window.
    m_brand = new QWidget(this);
    m_brand->setObjectName(QStringLiteral("PageBarBrand"));
    auto* brand = new QHBoxLayout(m_brand);
    brand->setContentsMargins(10, 0, 0, 0);
    brand->setSpacing(6);
    auto* logo = new QLabel(m_brand);
    // The owner's pixel-art icon at its own 16 px size (the dev build has its own).
    logo->setPixmap(QPixmap(QStringLiteral(":/icons/app/%1-16.png")
            .arg(appinfo::devBuildCommit().isEmpty() ? QStringLiteral("kinoklip")
                                                     : QStringLiteral("kinoklip-dev"))));
    auto* name = new QLabel(QApplication::applicationDisplayName(), m_brand);
    name->setObjectName(QStringLiteral("PageBarBrandName"));
    name->setFont(uifonts::font(uifonts::Role::SmallEmphasis, name->font()));
    brand->addWidget(logo);
    brand->addWidget(name);
    brand->addStretch(1);
    m_root->addWidget(m_brand);
    m_root->addStretch(1);
    m_buttons = new QHBoxLayout;
    m_buttons->setSpacing(metrics::kSpaceM);
    m_root->addLayout(m_buttons);
    m_root->addStretch(1);
    m_trailing = new QWidget(this);
    m_trailingLayout = new QHBoxLayout(m_trailing);
    m_trailingLayout->setContentsMargins(0, 0, 4, 0);
    m_trailingLayout->setSpacing(14);
    m_trailingLayout->addStretch(1);
    m_root->addWidget(m_trailing);
    constexpr int kSideWidth = 200;
    m_brand->setFixedWidth(kSideWidth);
    m_trailing->setFixedWidth(kSideWidth);
}

void PageBar::addTrailingAction(QAction* action, const QString& iconName)
{
    auto* button = new QToolButton(m_trailing);
    button->setIcon(kk::icon(iconName));
    button->setIconSize(QSize(14, 14));
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    button->setProperty("kkFrameless", true);
    button->setToolTip(QString(action->text()).remove(QLatin1Char('&')).remove(QChar(0x2026)));
    connect(button, &QToolButton::clicked, action, &QAction::trigger);
    m_trailingLayout->addWidget(button);
    m_trailingButtons.append(button);
}

void PageBar::setLeadingWidget(QWidget* widget)
{
    m_root->insertWidget(0, widget);
}

void PageBar::setOverlayWidget(QWidget* widget)
{
    m_overlay = widget;
    if (m_overlay) {
        m_overlay->setParent(this);
        m_overlay->setGeometry(rect().adjusted(metrics::kSpaceM, 3, -metrics::kSpaceM, -3));
    }
}

void PageBar::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_overlay)
        m_overlay->setGeometry(rect().adjusted(metrics::kSpaceM, 3, -metrics::kSpaceM, -3));
}

void PageBar::addPageAction(QAction* pageAction)
{
    auto* button = new QToolButton(this);
    button->setDefaultAction(pageAction);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setIconSize(QSize(kIconSize, kIconSize));
    button->setMinimumWidth(kButtonMinWidth);
    button->setAutoRaise(true); // flat until hovered/checked: the Breeze toolbar look
    button->setFocusPolicy(Qt::NoFocus);
    button->setProperty("kkFrameless", true); // Kinoklip style: white text when current, no frame
    new SpringLoad(button); // hovering a drag over the page switches to it (spec 71)
    m_buttons->addWidget(button);
    m_pageButtons.append(button);
    applyLook();
}

void PageBar::changeEvent(QEvent* event)
{
    ChromeBar::changeEvent(event);
    if (event->type() == QEvent::StyleChange)
        applyLook();
}

/// The Kinoklip style shows Resolve 21's page bar: icon above the label, slim buttons side by
/// side, the current page on near-black with a red underline. Other styles keep the wide
/// icon-beside-text buttons.
void PageBar::applyLook()
{
    const bool kk = style::kinoklipActive();
    setFixedHeight(kk ? style::pageBarHeight() : kBarHeight);
    m_buttons->setSpacing(kk ? style::pageButtonGap() : metrics::kSpaceM);
    for (QToolButton* b : std::as_const(m_pageButtons)) {
        b->setProperty("kkPage", kk);
        b->setToolButtonStyle(kk ? Qt::ToolButtonTextUnderIcon : Qt::ToolButtonTextBesideIcon);
        const int icon = kk ? style::pageIcon() : kIconSize;
        b->setIconSize(QSize(icon, icon));
        b->setMinimumWidth(kk ? style::pageButtonWidth() : kButtonMinWidth);
        b->setMaximumWidth(kk ? style::pageButtonWidth() : QWIDGETSIZE_MAX);
        // Labels under the icons are the 12 px body text, like R21 (cap height 9 px).
        b->setFont(kk ? uifonts::font(style::resolveLook() ? uifonts::Role::Body : uifonts::Role::Tiny, QFont()) : QFont());
        if (kk) {
            b->setFixedHeight(style::pageBarHeight() - 1); // the bar's own top line
        } else {
            b->setMinimumHeight(0);
            b->setMaximumHeight(QWIDGETSIZE_MAX);
        }
        b->update();
    }
}

} // namespace kk
