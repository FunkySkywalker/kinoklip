// SPDX-License-Identifier: GPL-3.0-or-later
// NodeEditor painting: background grid, links, tiles, notes and the gesture overlays.
// One pass straight from the Composition value; tiles and links outside the view are culled.
#include "ui/common/SchemeColors.h"
#include "ui/comp/CompSession.h"
#include "ui/comp/NodeEditor.h"

#include "ui/common/StyleTokens.h"

#include "core/CompGroups.h"
#include "ui/common/UiFonts.h"
#include "core/NodeRegistry.h"

#include <QElapsedTimer>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace kk {

namespace {

/// Below this many pixels per grid unit the grid lines are drawn every kCoarseGrid units.
constexpr double kFineGridMinPx = 14.0;
constexpr int kCoarseGrid = 5;
/// Below this zoom tile names are not drawn (unreadable; saves text layout time).
constexpr double kMinTextZoom = 0.3;
/// Tile corner radius as a fraction of the tile height.
constexpr double kCornerFraction = 0.18;
/// Port radius as a fraction of the tile height (at least kMinPortPx).
constexpr double kPortFraction = 0.15;
constexpr double kMinPortPx = 3.0;

/// The Kinoklip look of the node graph (Resolve 21's Fusion page, measured at 1920x1080): the
/// colours of its tile, ports and links.
namespace rk {
const QColor kTileOutline(0x09, 0x09, 0x09);
const QColor kTileFill(0x2f, 0x30, 0x36);
const QColor kTileFillCurrent(0x3e, 0x41, 0x46);
const QColor kSelectedRing(0xe5, 0x4b, 0x3d);
const QColor kInputBackground(0xf8, 0xcd, 0x1c); ///< the main input and its link
const QColor kInputBackgroundDim(0x9a, 0x83, 0x24); ///< a link between unselected nodes
const QColor kInputMask(0x2b, 0xb7, 0xfc); ///< mask and effect-mask inputs (triangles on top)
const QColor kInputForeground(0x7d, 0xd0, 0x4a);
const QColor kOutput(0xff, 0xff, 0xff);
const QColor kGridLine(0x20, 0x20, 0x25);
const QColor kGridBackground(0x28, 0x28, 0x2e);
constexpr double kGridStepX = 82.4; ///< px at zoom 1
constexpr double kGridStepY = 54.5;
constexpr double kPortW = 8.0, kPortH = 10.0; ///< input triangle, outside the tile

/// The colour line under a tile, by what the node is.
QColor stripeColor(const QString& type, bool io)
{
    if (io)
        return QColor(0x79, 0xa8, 0xd0);
    const NodeDescriptor* d = NodeRegistry::instance().find(type);
    switch (d ? d->category : NodeCategory::Effect) {
    case NodeCategory::Composite:
    case NodeCategory::Transform:
    case NodeCategory::Filter:
    case NodeCategory::Warp:
        return QColor(0xff, 0xa8, 0x33);
    case NodeCategory::Generator:
    case NodeCategory::Paint:
        return QColor(0xe8, 0xd0, 0x4a);
    case NodeCategory::Mask:
        return QColor(0xc4, 0x8a, 0xf0);
    case NodeCategory::Matte:
        return QColor(0x4f, 0xd0, 0xb0);
    case NodeCategory::Particles:
        return QColor(0xf0, 0x6e, 0xa0);
    case NodeCategory::ThreeD:
        return QColor(0x5c, 0xa6, 0xf5);
    default:
        return QColor(0x9f, 0xc6, 0x15);
    }
}
} // namespace rk

/// The Resolve 21 look of the node graph is only with the Resolve look setting on.
bool r21Graph()
{
    return style::kinoklipActive() && style::resolveLook();
}

/// Link colour of an input role: background a warm yellow, foreground green, masks blue
/// (the colours a node compositor user expects, taken from the scheme's roles).
QColor roleColor(compadapter::LinkRole role)
{
    const SchemeColors& sc = schemeColors();
    if (r21Graph()) {
        switch (role) {
        case compadapter::LinkRole::Background:
            return rk::kInputBackground;
        case compadapter::LinkRole::Foreground:
            return rk::kInputForeground;
        case compadapter::LinkRole::Mask:
            return rk::kInputMask;
        }
    }
    switch (role) {
    case compadapter::LinkRole::Background:
        return sc.snap;
    case compadapter::LinkRole::Foreground:
        return sc.positive;
    case compadapter::LinkRole::Mask:
        return sc.link;
    }
    return sc.text;
}

compadapter::LinkRole roleOf(const compadapter::NodeTypeInfo* info, const QString& port)
{
    if (info) {
        const int i = info->inputIndex(port);
        if (i >= 0)
            return info->inputs[i].role;
    }
    return compadapter::LinkRole::Background;
}

/// A small padlock (locked nodes), drawn in @p r.
void paintLock(QPainter& p, const QRectF& r, const QColor& color)
{
    p.save();
    p.setPen(QPen(color, std::max(1.0, r.width() / 8)));
    p.setBrush(Qt::NoBrush);
    const QRectF body(r.left(), r.top() + r.height() * 0.45, r.width(), r.height() * 0.55);
    const QRectF shackle(r.left() + r.width() * 0.2, r.top(), r.width() * 0.6, r.height() * 0.8);
    p.drawArc(shackle, 0, 180 * 16);
    p.setBrush(color);
    p.drawRoundedRect(body, 1, 1);
    p.restore();
}

} // namespace

void NodeEditor::paintEvent(QPaintEvent* event)
{
    QElapsedTimer timer;
    timer.start();
    const SchemeColors& sc = schemeColors();
    QPainter p(this);
    p.fillRect(event->rect(), r21Graph() ? rk::kGridBackground : sc.view);
    if (!m_session || !m_session->clipId()) {
        p.setPen(sc.textDim);
        p.drawText(rect(), Qt::AlignCenter, tr("Select a clip on the Edit page"));
        m_lastPaintMs = timer.nsecsElapsed() / 1e6;
        return;
    }
    const QRectF visible = QRectF(event->rect());
    paintGrid(p, QRectF(toGrid(visible.topLeft()), toGrid(visible.bottomRight())));
    p.setRenderHint(QPainter::Antialiasing, true);

    const Composition& c = m_session->composition();
    for (const CompNote& note : c.notes)
        paintNote(p, note);
    for (const CompNode& n : c.nodes) {
        if (compgroups::isGroup(n) && !n.collapsed && !isHidden(n))
            paintGroupFrame(p, n);
    }
    paintLinks(p, visible);
    // One font for every tile name (the size follows the zoom), set once per paint.
    m_tileFont = uifonts::font(uifonts::Role::Body, font(), std::clamp(m_zoom, 0.6, 1.4));
    p.setFont(m_tileFont);
    const QFontMetricsF metrics(m_tileFont);
    m_tileMetrics = &metrics;
    const QRectF cull = visible.adjusted(-unitPx(), -unitPx(), unitPx(), unitPx());
    for (const CompNode& n : c.nodes) {
        if (isHidden(n) || (compgroups::isGroup(n) && !n.collapsed))
            continue; // hidden by a collapsed group / an expanded group is its frame
        if (tileRect(n).intersects(cull))
            paintTile(p, n, compadapter::nodeType(n.type));
    }
    m_tileMetrics = nullptr;
    paintDragOverlay(p);
    m_lastPaintMs = timer.nsecsElapsed() / 1e6;
}

void NodeEditor::paintGrid(QPainter& p, const QRectF& gridRect) const
{
    const SchemeColors& sc = schemeColors();
    if (r21Graph()) {
        // Resolve's grid: faint lines 82.4 px apart across and 54.5 px down, fixed to the graph.
        const double sx = rk::kGridStepX * m_zoom, sy = rk::kGridStepY * m_zoom;
        const QPointF origin = fromGrid(QPointF(0, 0));
        p.setPen(QPen(rk::kGridLine, 1));
        m_gridLines.clear();
        for (double x = origin.x() - std::ceil(origin.x() / sx) * sx; x <= width(); x += sx)
            m_gridLines.append(QLine(int(std::lround(x)), 0, int(std::lround(x)), height()));
        for (double y = origin.y() - std::ceil(origin.y() / sy) * sy; y <= height(); y += sy)
            m_gridLines.append(QLine(0, int(std::lround(y)), width(), int(std::lround(y))));
        p.drawLines(m_gridLines);
        return;
    }
    const double px = unitPx() * m_zoom;
    const int step = px >= kFineGridMinPx ? 1 : kCoarseGrid;
    // Opaque, pre-mixed colour and whole-pixel lines: the raster engine fills them as spans
    // without blending (an alpha pen made the grid the most expensive part of a paint).
    p.setPen(QPen(mixColors(sc.view, sc.grid, 0.35), 1));
    const int x0 = int(std::floor(gridRect.left() / step)) * step;
    const int y0 = int(std::floor(gridRect.top() / step)) * step;
    m_gridLines.clear();
    for (int x = x0; x <= gridRect.right(); x += step) {
        const int wx = int(std::lround(fromGrid(QPointF(x, 0)).x()));
        m_gridLines.append(QLine(wx, 0, wx, height()));
    }
    for (int y = y0; y <= gridRect.bottom(); y += step) {
        const int wy = int(std::lround(fromGrid(QPointF(0, y)).y()));
        m_gridLines.append(QLine(0, wy, width(), wy));
    }
    p.drawLines(m_gridLines);
}

void NodeEditor::paintLinks(QPainter& p, const QRectF& visible) const
{
    const Composition& c = m_session->composition();
    const Hit insert = insertTarget();
    const double width = std::clamp(2.0 * m_zoom, 1.0, 3.0);
    for (const CompNode& to : c.nodes) {
        const compadapter::NodeTypeInfo* info = compadapter::nodeType(to.type);
        for (auto it = to.inputs.cbegin(); it != to.inputs.cend(); ++it) {
            if (m_drag == Drag::Reconnect && to.id == m_pressNode && it.key() == m_pressPort)
                continue; // picked up: drawn by the overlay
            const CompNode* from = c.node(it->nodeId);
            if (!from)
                continue;
            if (const CompNode* g = compgroups::hiddenBy(c, to); g && g == compgroups::hiddenBy(c, *from))
                continue; // both inside one collapsed group
            const QPointF a = outputPos(*from), d = inputPos(to, it.key());
            if (!QRectF(a, d).normalized().adjusted(-60, -60, 60, 60).intersects(visible))
                continue;
            QPointF b, cc;
            linkCurve(a, d, inputSide(to, it.key()), b, cc);
            QPainterPath path(a);
            path.cubicTo(b, cc, d);
            const bool highlighted = (insert.node == to.id && insert.port == it.key())
                || (m_dropLink.node == to.id && m_dropLink.port == it.key());
            QColor color = roleColor(roleOf(info, it.key()));
            if (r21Graph() && roleOf(info, it.key()) == compadapter::LinkRole::Background
                && !m_session->selectedNodes().contains(to.id)
                && !m_session->selectedNodes().contains(from->id))
                color = rk::kInputBackgroundDim; // only the links of selected nodes are bright
            if (!from->enabled)
                color = withAlpha(color, 140);
            p.setPen(QPen(highlighted ? schemeColors().highlight : color,
                highlighted ? width * 2 : width, Qt::SolidLine, Qt::RoundCap));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
        }
    }
}

void NodeEditor::paintTile(
    QPainter& p, const CompNode& node, const compadapter::NodeTypeInfo* info) const
{
    const SchemeColors& sc = schemeColors();
    const QRectF r = tileRect(node);
    const double h = r.height();
    const bool selected = m_session->selectedNodes().contains(node.id);
    const bool current = m_session->currentNode() == node.id;
    const bool io
        = node.type == QLatin1String("media_in") || node.type == QLatin1String("media_out");

    QColor fill = mixColors(sc.button, sc.window, 0.25);
    if (node.color.isValid())
        fill = node.color; // Set Color
    else if (io)
        fill = mixColors(fill, sc.videoClip, 0.35);
    if (current)
        fill = mixColors(fill, sc.highlight, 0.25);
    if (!node.enabled)
        fill = mixColors(fill, sc.view, 0.55);
    double radius = h * kCornerFraction;
    const bool kk = style::kinoklipActive();
    const bool r21 = kk && style::resolveLook();
    if (kk && !r21) {
        // Kinoklip's tile: a dark tile, a hairline border, the accent when selected and a
        // colour line along the bottom edge.
        const style::Colors kc = style::colors(palette());
        fill = node.color.isValid() ? mixColors(kc.nodeFill, node.color, 0.35) : kc.nodeFill;
        if (current)
            fill = mixColors(fill, kc.accent, 0.12);
        if (!node.enabled)
            fill = mixColors(fill, sc.view, 0.55);
        radius = style::kNodeRadius * std::clamp(m_zoom, 0.6, 1.4);
        const double bw = selected ? style::kNodeLineSelected : style::kNodeLine;
        p.setPen(Qt::NoPen);
        p.setBrush(selected ? kc.mark : kc.nodeBorder);
        p.drawRoundedRect(r, radius, radius);
        p.setBrush(fill);
        p.drawRoundedRect(r.adjusted(bw, bw, -bw, -bw), radius - bw / 2, radius - bw / 2);
        const double sh = std::max(1.0, style::kNodeStripe * m_zoom);
        p.setBrush(io ? sc.videoClip : (node.color.isValid() ? node.color : sc.textDim));
        p.drawRect(QRectF(r.left() + radius, r.bottom() - bw - sh, r.width() - 2 * radius, sh));
    } else if (r21) {
        // Resolve's Fusion tile: a 1 px black outline round a flat tile, a colour line along
        // the bottom edge and, for the selected nodes, a red ring outside the outline.
        fill = current ? rk::kTileFillCurrent : rk::kTileFill;
        if (node.color.isValid())
            fill = mixColors(fill, node.color, 0.35);
        if (!node.enabled)
            fill = mixColors(fill, sc.view, 0.55);
        radius = 4.0 * std::clamp(m_zoom, 0.6, 1.4);
        const double z = std::clamp(m_zoom, 0.6, 1.4);
        p.setPen(Qt::NoPen);
        if (selected) {
            p.setBrush(rk::kSelectedRing);
            p.drawRoundedRect(r.adjusted(-1.5 * z, -1.5 * z, 1.5 * z, 1.5 * z), radius + 1, radius + 1);
        }
        p.setBrush(rk::kTileOutline);
        p.drawRoundedRect(r, radius, radius);
        p.setBrush(fill);
        const double bw = std::max(1.0, z);
        p.drawRoundedRect(r.adjusted(bw, bw, -bw, -bw), radius - bw / 2, radius - bw / 2);
        // The colour line sits in the bottom 4 px: black, 2 px of colour, black.
        const double sh = std::max(1.0, 2.0 * z);
        const QRectF line(r.left() + bw, r.bottom() - bw - sh, r.width() - 2 * bw, sh);
        p.setBrush(rk::kTileOutline);
        p.drawRect(line.adjusted(0, -bw, 0, 0));
        p.setBrush(node.color.isValid() ? node.color : rk::stripeColor(node.type, io));
        p.drawRect(line);
    } else if (node.enabled) {
        // Border as a filled outer shape under the fill: two fills are much cheaper than an
        // antialiased stroke (measured: about a third of the tile cost with 200 nodes).
        const double bw = selected ? 2.0 : 1.0;
        p.setPen(Qt::NoPen);
        p.setBrush(selected ? sc.selection : sc.line);
        p.drawRoundedRect(r, radius, radius);
        p.setBrush(fill);
        p.drawRoundedRect(r.adjusted(bw, bw, -bw, -bw), radius - bw / 2, radius - bw / 2);
    } else {
        QPen border(selected ? sc.selection : sc.line, selected ? 2.0 : 1.0, Qt::DashLine);
        p.setPen(border);
        p.setBrush(fill);
        p.drawRoundedRect(r, radius, radius);
    }
    if (!node.enabled) {
        // Pass-through: a stroke across the tile, like a bypassed effect.
        p.setPen(QPen(sc.textDisabled, 1.0));
        p.drawLine(r.bottomLeft() + QPointF(radius, -2), r.topRight() + QPointF(-radius, 2));
    }

    // Tile picture: a small image at the left of the tile; the name then uses the rest.
    double textLeft = r.left();
    if (node.thumbnail && m_zoom >= kMinTextZoom) {
        const auto pic = m_thumbs.constFind(node.id);
        if (pic != m_thumbs.constEnd() && !pic->isNull()) {
            const double margin = std::max(2.0, h * 0.08);
            const double ph = h - 2 * margin;
            const double pw = std::min(ph * pic->width() / pic->height(), r.width() * 0.45);
            const QRectF target(r.left() + margin, r.top() + margin, pw, ph);
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            p.drawImage(target, *pic);
            textLeft = target.right() + margin * 0.5;
        }
    }
    if (m_zoom >= kMinTextZoom && m_tileMetrics) {
        // Point-based drawText (no rectangle layout); elide only names that do not fit.
        p.setPen(node.enabled ? sc.textOn(fill) : sc.textDisabled);
        const double room = r.right() - textLeft - h * 0.6;
        QString label = node.name;
        if (compgroups::isGroup(node)) // a collapsed group: its name and how many nodes it holds
            label = tr("%1 (%2)").arg(node.name).arg(compgroups::members(m_session->composition(), node.id, true).size());
        double w = m_tileMetrics->horizontalAdvance(label);
        QString text = label;
        if (w > room) {
            text = m_tileMetrics->elidedText(label, Qt::ElideRight, room);
            w = m_tileMetrics->horizontalAdvance(text);
        }
        p.drawText(QPointF((textLeft + r.right()) / 2 - w / 2,
                       r.center().y() + (m_tileMetrics->ascent() - m_tileMetrics->descent()) / 2),
            text);
    }
    if (node.locked) {
        const double s = h * 0.32;
        paintLock(p, QRectF(r.right() - s - h * 0.15, r.top() + h * 0.12, s * 0.8, s), sc.textDim);
    }

    // Viewer markers under the tile: left dot = left viewer, right dot = right viewer (only
    // for the nodes shown, so a large graph does not pay for 2 x n empty markers).
    const bool shownLeft = m_session->viewerNode(0) == node.id;
    const bool shownRight = m_session->viewerNode(1) == node.id;
    if (r21 && (shownLeft || shownRight)) {
        // Resolve's pill: two dots on a small dark plate under the tile's left end.
        const double z = std::clamp(m_zoom, 0.6, 1.4);
        const QRectF plate(r.left() + 6 * z, r.bottom() + 1.5 * z, 24 * z, 12 * z);
        p.setPen(Qt::NoPen);
        p.setBrush(rk::kTileOutline);
        p.drawRoundedRect(plate, 4 * z, 4 * z);
        const double dr = 3.2 * z;
        for (int v = 0; v < 2; ++v) {
            const bool on = v == 0 ? shownLeft : shownRight;
            p.setBrush(on ? QColor(Qt::white) : QColor(0x1b, 0x1b, 0x1f));
            p.drawEllipse(QPointF(plate.left() + (7 + 10 * v) * z, plate.center().y()), dr, dr);
        }
    } else if (!r21) {
        const double dot = std::max(2.0, h * 0.1);
        for (int v = 0; v < 2; ++v) {
            if (m_session->viewerNode(v) != node.id)
                continue;
            const QPointF centre(r.left() + h * 0.3 + v * dot * 3, r.bottom() + dot * 1.8);
            p.setPen(Qt::NoPen);
            p.setBrush(sc.highlight);
            p.drawEllipse(centre, dot, dot);
        }
    }

    if (!info)
        return;
    if (r21) {
        paintPortsKinoklip(p, node, info, r);
        return;
    }
    const double portR = std::max(kMinPortPx, h * kPortFraction);
    const double ring = std::min(1.5, portR / 2);
    p.setPen(Qt::NoPen);
    for (const compadapter::PortInfo& port : info->inputs) {
        const QPointF c = inputPos(node, port.id);
        const bool connected = node.inputs.value(port.id).isConnected();
        // Filled shapes only (outer in the port colour, inner hole for a free port).
        p.setBrush(roleColor(port.role));
        if (port.kind == PortKind::Mask) {
            // Masks: a diamond, so the port kind reads without colour too.
            auto diamond = [&c](double s) {
                return QPolygonF(
                    {c + QPointF(0, -s), c + QPointF(s, 0), c + QPointF(0, s), c + QPointF(-s, 0)});
            };
            p.drawPolygon(diamond(portR));
            if (!connected) {
                p.setBrush(sc.view);
                p.drawPolygon(diamond(portR - ring * 1.4));
            }
        } else {
            p.drawEllipse(c, portR, portR);
            if (!connected) {
                p.setBrush(sc.view);
                p.drawEllipse(c, portR - ring, portR - ring);
            }
        }
    }
    if (info->outputCount > 0) {
        p.setBrush(sc.text);
        p.drawEllipse(outputPos(node), portR, portR);
    }
}

/// Ports as Resolve draws them: a triangle pointing into the tile for every input (left edge
/// for the main input, top or bottom edge for the others) and a white square for the output,
/// all with a black outline and just outside the tile.
void NodeEditor::paintPortsKinoklip(QPainter& p, const CompNode& node,
    const compadapter::NodeTypeInfo* info, const QRectF& r) const
{
    const double z = std::clamp(m_zoom, 0.6, 1.4);
    const double w = rk::kPortW * z, hgt = rk::kPortH * z;
    p.setRenderHint(QPainter::Antialiasing, true);
    for (const compadapter::PortInfo& port : info->inputs) {
        const QPointF c = inputPos(node, port.id);
        const int side = inputSide(node, port.id);
        QPolygonF tri;
        if (side == 0)
            tri << c + QPointF(-w, -hgt / 2) << c + QPointF(0, 0) << c + QPointF(-w, hgt / 2);
        else if (side < 0)
            tri << c + QPointF(-hgt / 2, -w) << c + QPointF(hgt / 2, -w) << c + QPointF(0, 0);
        else
            tri << c + QPointF(-hgt / 2, w) << c + QPointF(hgt / 2, w) << c + QPointF(0, 0);
        // Masks and the other top inputs are blue; the main one yellow.
        QColor col = roleColor(port.role);
        if (port.kind == PortKind::Mask || side != 0)
            col = port.role == compadapter::LinkRole::Foreground ? rk::kInputForeground : rk::kInputMask;
        p.setPen(QPen(Qt::black, 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(col);
        p.drawPolygon(tri);
    }
    if (info->outputCount > 0) {
        const double s = 8.0 * z;
        const QPointF o = outputPos(node);
        p.setPen(QPen(Qt::black, 1.0));
        p.setBrush(rk::kOutput);
        p.drawRect(QRectF(o.x() + 1.5 * z, o.y() - s / 2, s, s));
    }
}

void NodeEditor::paintGroupFrame(QPainter& p, const CompNode& group) const
{
    const SchemeColors& sc = schemeColors();
    const QRectF frame = groupFrame(group);
    const bool selected = m_session->selectedNodes().contains(group.id);
    const QColor base = group.color.isValid() ? group.color : (group.macro ? sc.positive : sc.highlight);
    p.setPen(QPen(selected ? sc.selection : withAlpha(base, 200), selected ? 2.0 : 1.0));
    p.setBrush(withAlpha(base, 28));
    p.drawRoundedRect(frame, 6, 6);
    const QRectF title = tileRect(group);
    p.setPen(Qt::NoPen);
    p.setBrush(withAlpha(base, 70));
    p.drawRoundedRect(title, 6, 6);
    if (m_zoom >= kMinTextZoom) {
        p.setPen(sc.text);
        const QFont bold = uifonts::font(uifonts::Role::Emphasis, m_tileFont);
        p.setFont(bold);
        p.drawText(title.adjusted(8, 0, -8, 0), Qt::AlignLeft | Qt::AlignVCenter,
            group.macro ? tr("%1 (Macro)").arg(group.name) : group.name);
        p.setFont(m_tileFont);
    }
}

void NodeEditor::paintNote(QPainter& p, const CompNote& note) const
{
    const SchemeColors& sc = schemeColors();
    const double s = unitPx() * m_zoom;
    const QPointF pos = m_drag == Drag::Move && m_session->selectedNotes().contains(note.id)
        ? note.position + m_moveDelta
        : note.position;
    const QRectF r(fromGrid(pos), note.size * s);
    const bool selected = m_session->selectedNotes().contains(note.id);
    const QColor base = note.color.isValid() ? note.color : sc.neutral;
    if (note.underlay) {
        // An Underlay: a see-through box behind the nodes with its title on top.
        p.setPen(QPen(selected ? sc.selection : withAlpha(base, 200), selected ? 2.0 : 1.0, Qt::DashLine));
        p.setBrush(withAlpha(base, 70));
        p.drawRoundedRect(r, 4, 4);
        if (m_zoom >= kMinTextZoom) {
            p.setPen(sc.text);
            p.drawText(r.adjusted(8, 4, -8, -4), Qt::AlignLeft | Qt::AlignTop,
                note.text.isEmpty() ? tr("Underlay") : note.text);
        }
        return;
    }
    p.setPen(QPen(selected ? sc.selection : withAlpha(base, 180), selected ? 2.0 : 1.0));
    p.setBrush(withAlpha(mixColors(sc.view, base, 0.25), 230));
    p.drawRoundedRect(r, 3, 3);
    if (m_zoom >= kMinTextZoom) {
        p.setPen(sc.text);
        p.drawText(r.adjusted(6, 4, -6, -4), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
            note.text.isEmpty() ? tr("Note") : note.text);
    }
}

void NodeEditor::paintDragOverlay(QPainter& p) const
{
    const SchemeColors& sc = schemeColors();
    const Composition& c = m_session->composition();
    switch (m_drag) {
    case Drag::Box: {
        const QRectF box = QRectF(m_pressPos, m_mousePos).normalized();
        p.setPen(QPen(sc.highlight, 1.0));
        p.setBrush(withAlpha(sc.highlight, 40));
        p.drawRect(box);
        return;
    }
    case Drag::CutLink: {
        // The pulled-off link: a dashed red stroke from the press to the cursor.
        p.setPen(QPen(sc.negative, 1.5, Qt::DashLine));
        p.drawLine(m_pressPos, m_mousePos);
        return;
    }
    case Drag::Connect:
    case Drag::ConnectReverse:
    case Drag::Reconnect: {
        QPointF from, to;
        int side = 0;
        QColor color = sc.text;
        if (m_drag == Drag::Connect) {
            const CompNode* n = c.node(m_pressNode);
            if (!n)
                return;
            from = outputPos(*n);
            to = m_mousePos;
        } else {
            const CompNode* target = c.node(m_pressNode);
            const compadapter::NodeTypeInfo* info
                = target ? compadapter::nodeType(target->type) : nullptr;
            color = roleColor(roleOf(info, m_pressPort));
            if (m_drag == Drag::ConnectReverse) {
                if (!target)
                    return;
                from = m_mousePos;
                to = inputPos(*target, m_pressPort);
                side = inputSide(*target, m_pressPort);
            } else {
                const CompNode* source = c.node(m_linkSource);
                if (!source)
                    return;
                from = outputPos(*source);
                to = m_mousePos;
            }
        }
        QPointF b, cc;
        linkCurve(from, to, side, b, cc);
        QPainterPath path(from);
        path.cubicTo(b, cc, to);
        p.setPen(QPen(color, 2.0, Qt::DashLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        return;
    }
    default:
        return;
    }
}

} // namespace kk
