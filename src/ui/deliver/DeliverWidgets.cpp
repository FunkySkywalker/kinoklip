// SPDX-License-Identifier: GPL-3.0-or-later
// DeliverWidgets implementation.
#include "ui/deliver/DeliverWidgets.h"

#include "ui/common/SchemeColors.h"
#include "ui/common/StyleTokens.h"
#include "ui/common/UiFonts.h"

#include <QEvent>
#include <algorithm>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

namespace kk::deliver {

namespace {

/// Fill of fields and plates: a little below the panel colour.
/// The plate of a preset button: the same well and hairline as the style's fields.
style::Colors plate(const QPalette& palette)
{
    return style::colors(palette);
}

void drawChevron(QPainter& p, const QPointF& centre, const QColor& colour)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(colour, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(QPolygonF {centre + QPointF(-4.5, -2.0), centre + QPointF(0, 2.5),
        centre + QPointF(4.5, -2.0)});
    p.restore();
}

} // namespace

QColor labelColor()
{
    const SchemeColors& sc = schemeColors();
    return mixColors(sc.text, sc.window, 0.42);
}

void dimLabel(QWidget* label)
{
    QPalette pal = label->palette();
    pal.setColor(QPalette::WindowText, labelColor());
    label->setPalette(pal);
}

// ---- Band ----

Band::Band(Fill fill, QWidget* parent)
    : QWidget(parent)
    , m_fill(fill)
{
}

void Band::setLines(bool top, bool bottom)
{
    m_top = top;
    m_bottom = bottom;
    update();
}

void Band::setFill(Fill fill)
{
    m_fill = fill;
    update();
}

void Band::paintEvent(QPaintEvent*)
{
    const SchemeColors& sc = schemeColors();
    QPainter p(this);
    p.fillRect(rect(), m_fill == Fill::Title ? sc.chromePanelTitle : sc.window);
    if (m_top)
        p.fillRect(QRect(0, 0, width(), 1), sc.chromeSeparator);
    if (m_bottom)
        p.fillRect(QRect(0, height() - 1, width(), 1), sc.chromeSeparator);
}

// ---- PillButton ----

PillButton::PillButton(const QString& text, QWidget* parent)
    : QPushButton(text, parent)
{
    setFocusPolicy(Qt::TabFocus);
    setCursor(Qt::ArrowCursor);
    setFixedHeight(24);
}

QSize PillButton::sizeHint() const
{
    return {fontMetrics().horizontalAdvance(text()) + 36, 24};
}

void PillButton::paintEvent(QPaintEvent*)
{
    const SchemeColors& sc = schemeColors();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool on = isEnabled();
    // Resolve 21 (measured): outline #43474d at rest, #ababab hovered; held down a #17181a fill in a
    // white outline.
    const bool r21 = style::resolveLook();
    QColor border = r21 ? QColor(67, 71, 77) : sc.chromeSeparator;
    QColor text = labelColor();
    if (!on) {
        border = mixColors(sc.window, border, 0.55);
        text = mixColors(text, sc.window, 0.5);
    } else if (underMouse() || isDown()) {
        text = sc.text;
        border = r21 ? (isDown() ? QColor(255, 255, 255) : QColor(171, 171, 171)) : mixColors(border, sc.text, 0.25);
    }
    if (isDown())
        p.fillPath([&] {
            QPainterPath path;
            path.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), height() / 2.0,
                height() / 2.0);
            return path;
        }(),
            r21 ? QColor(23, 24, 26) : withAlpha(sc.text, 18));
    p.setPen(QPen(border, 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), height() / 2.0,
        height() / 2.0);
    if (hasFocus()) {
        p.setPen(QPen(sc.focus, 1));
        p.drawRoundedRect(QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), height() / 2.0 - 1,
            height() / 2.0 - 1);
    }
    p.setPen(text);
    p.drawText(rect(), Qt::AlignCenter, this->text());
}

// ---- SegmentedTabs ----

SegmentedTabs::SegmentedTabs(const QStringList& names, QWidget* parent)
    : QWidget(parent)
    , m_names(names)
{
    for (int i = 0; i < names.size(); ++i) {
        m_enabled << true;
        m_tips << QString();
    }
    setFixedHeight(22);
    setFocusPolicy(Qt::NoFocus);
    setMouseTracking(true);
}

void SegmentedTabs::mouseMoveEvent(QMouseEvent* event)
{
    const int index = indexAt(int(event->position().x()));
    if (index != m_hover) {
        m_hover = index;
        update();
    }
}

void SegmentedTabs::leaveEvent(QEvent* event)
{
    m_hover = -1;
    update();
    QWidget::leaveEvent(event);
}

QSize SegmentedTabs::sizeHint() const
{
    return {318, 22};
}

void SegmentedTabs::setCurrentIndex(int index)
{
    if (index < 0 || index >= m_names.size() || index == m_current)
        return;
    m_current = index;
    update();
    emit currentChanged(index);
}

void SegmentedTabs::setTabEnabled(int index, bool enabled)
{
    if (index >= 0 && index < m_enabled.size() && m_enabled[index] != enabled) {
        m_enabled[index] = enabled;
        update();
    }
}

void SegmentedTabs::setTabToolTip(int index, const QString& tip)
{
    if (index >= 0 && index < m_tips.size())
        m_tips[index] = tip;
}

int SegmentedTabs::indexAt(int x) const
{
    if (m_names.isEmpty() || width() <= 0)
        return -1;
    return std::clamp(x * int(m_names.size()) / width(), 0, int(m_names.size()) - 1);
}

void SegmentedTabs::paintEvent(QPaintEvent*)
{
    const SchemeColors& sc = schemeColors();
    QPainter p(this);
    const int n = int(m_names.size());
    const QRectF outer = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addRoundedRect(outer, 3, 3);
    p.save();
    p.setClipPath(clip);
    for (int i = 0; i < n; ++i) {
        const int x0 = i * width() / n;
        const int x1 = (i + 1) * width() / n;
        p.fillRect(QRect(x0, 0, x1 - x0, height()),
            i == m_current ? sc.header.darker(100) : sc.chromePanelTitle);
    }
    p.restore();
    p.setPen(QPen(sc.chromeSeparator, 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(outer, 3, 3);
    p.setRenderHint(QPainter::Antialiasing, false);
    for (int i = 1; i < n; ++i)
        p.drawLine(i * width() / n, 1, i * width() / n, height() - 2);
    p.setRenderHint(QPainter::TextAntialiasing);
    for (int i = 0; i < n; ++i) {
        const int x0 = i * width() / n;
        const int x1 = (i + 1) * width() / n;
        QColor text = (i == m_current || (i == m_hover && m_enabled[i] && style::resolveLook())) ? sc.text.lighter(125)
                                                                                              : labelColor();
        if (!m_enabled[i])
            text = mixColors(text, sc.window, 0.55);
        p.setPen(text);
        p.drawText(QRect(x0, 0, x1 - x0, height()), Qt::AlignCenter, m_names[i]);
    }
}

void SegmentedTabs::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const int index = indexAt(int(event->position().x()));
    if (index >= 0 && m_enabled[index])
        setCurrentIndex(index);
}

bool SegmentedTabs::event(QEvent* event)
{
    if (event->type() == QEvent::ToolTip) {
        const auto* help = static_cast<QHelpEvent*>(event);
        const int index = indexAt(help->pos().x());
        if (index >= 0 && !m_tips[index].isEmpty()) {
            QToolTip::showText(help->globalPos(), m_tips[index], this);
            return true;
        }
        QToolTip::hideText();
    }
    return QWidget::event(event);
}

// ---- SectionHeading ----

SectionHeading::SectionHeading(const QString& text, bool open, QWidget* parent)
    : QWidget(parent)
    , m_text(text)
    , m_open(open)
{
    setFixedHeight(20);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
}

QSize SectionHeading::sizeHint() const
{
    return {200, 20};
}

void SectionHeading::setOpen(bool open)
{
    if (open == m_open)
        return;
    m_open = open;
    update();
    emit toggled(open);
}

void SectionHeading::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
        setOpen(!m_open);
}

void SectionHeading::paintEvent(QPaintEvent*)
{
    const SchemeColors& sc = schemeColors();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QPointF c(15.5, height() / 2.0);
    p.setPen(QPen(labelColor(), 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (m_open) {
        p.drawPolyline(QPolygonF {c + QPointF(-3.5, -1.5), c + QPointF(0, 2.0), c + QPointF(3.5, -1.5)});
    } else {
        p.drawPolyline(QPolygonF {c + QPointF(-1.5, -3.5), c + QPointF(2.0, 0), c + QPointF(-1.5, 3.5)});
    }
    p.setRenderHint(QPainter::Antialiasing, false);
    p.setPen(labelColor());
    const int textLeft = 27;
    p.drawText(QRect(textLeft, 0, width() - textLeft, height()), Qt::AlignVCenter | Qt::AlignLeft, m_text);
    const int lineLeft = textLeft + fontMetrics().horizontalAdvance(m_text) + 12;
    if (lineLeft < width() - 2)
        p.fillRect(QRect(lineLeft, height() / 2, width() - lineLeft, 1), sc.chromeSeparator);
}

// ---- PresetButton ----

PresetButton::PresetButton(QWidget* parent)
    : QAbstractButton(parent)
{
    setFocusPolicy(Qt::TabFocus);
    setFixedHeight(38);
}

QSize PresetButton::sizeHint() const
{
    return {253, 38};
}

void PresetButton::paintEvent(QPaintEvent*)
{
    const SchemeColors& sc = schemeColors();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    const style::Colors c = plate(palette());
    p.setPen(QPen(hasFocus() ? c.focus : c.border, 1));
    p.setBrush(underMouse() ? c.wellHover : c.well);
    p.drawRoundedRect(r, 6, 6);
    if (!icon().isNull())
        icon().paint(&p, QRect(19, (height() - 20) / 2, 20, 20));
    p.setPen(sc.text.lighter(135));
    p.setFont(uifonts::font(uifonts::Role::PanelTitle, font()));
    p.drawText(QRect(57, 0, width() - 57 - 36, height()), Qt::AlignVCenter | Qt::AlignLeft,
        QFontMetrics(p.font()).elidedText(text(), Qt::ElideRight, width() - 57 - 36));
    drawChevron(p, QPointF(width() - 18, height() / 2.0), labelColor());
}

} // namespace kk::deliver
