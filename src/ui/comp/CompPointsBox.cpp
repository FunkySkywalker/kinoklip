// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/comp/CompPointsBox.h"

#include "core/CompOps.h"
#include "ui/comp/CompSession.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QToolButton>

namespace kk {

CompPointsBox::CompPointsBox(CompSession* session, quint64 node, QWidget* parent)
    : ParamGroupBox(tr("Points"), parent)
    , m_session(session)
    , m_node(node)
{
    setObjectName(QStringLiteral("CompPoints"));
    m_point = new QComboBox;
    m_point->setObjectName(QStringLiteral("CompPointIndex"));
    m_point->setToolTip(tr("The point to edit. Clicking a point in the viewer selects it here."));
    addWidgetRow(tr("Point"), m_point);
    const auto field = [this](const QString& name, const QString& tip) {
        auto* box = new QDoubleSpinBox;
        box->setObjectName(name);
        box->setRange(-100000.0, 100000.0);
        box->setDecimals(2);
        box->setKeyboardTracking(false);
        box->setSuffix(tr(" px"));
        box->setToolTip(tip);
        return box;
    };
    m_x = field(QStringLiteral("CompPointX"),
        tr("Horizontal position of the point, in pixels from the shape's centre"));
    m_y = field(QStringLiteral("CompPointY"),
        tr("Vertical position of the point, in pixels from the shape's centre (up is positive)"));
    addWidgetRow(tr("X"), m_x);
    addWidgetRow(tr("Y"), m_y);
    auto* buttons = new QWidget;
    auto* h = new QHBoxLayout(buttons);
    h->setContentsMargins(0, 0, 0, 0);
    const auto button = [h](const QString& name, const QString& text, const QString& tip) {
        auto* b = new QToolButton;
        b->setObjectName(name);
        b->setText(text);
        b->setToolTip(tip);
        b->setToolButtonStyle(Qt::ToolButtonTextOnly);
        h->addWidget(b);
        return b;
    };
    m_draw = button(QStringLiteral("CompPointsDraw"), tr("Draw"),
        tr("Draw a new shape in the viewer: click to place points, click the first point (or "
           "press Enter) to close it, hold Shift to keep a side horizontal, vertical or at 45 "
           "degrees. This replaces the current shape and its shape keyframes."));
    m_add = button(QStringLiteral("CompPointsAdd"), tr("Add"),
        tr("Add a point in the middle of the side after the selected point. "
           "You can also click a side in the viewer."));
    m_delete = button(QStringLiteral("CompPointsDelete"), tr("Delete"),
        tr("Delete the selected point (a shape keeps at least three). "
           "In the viewer: select a point and press Delete."));
    h->addStretch(1);
    addWidgetRow(QString(), buttons);

    connect(m_point, &QComboBox::activated, this, [this](int index) {
        if (m_session)
            m_session->setPointSelection(index);
    });
    connect(m_x, &QDoubleSpinBox::valueChanged, this, &CompPointsBox::commitPosition);
    connect(m_y, &QDoubleSpinBox::valueChanged, this, &CompPointsBox::commitPosition);
    connect(m_draw, &QToolButton::clicked, this, [this] {
        if (m_session)
            m_session->requestDrawPolygon();
    });
    connect(m_add, &QToolButton::clicked, this, &CompPointsBox::addPoint);
    connect(m_delete, &QToolButton::clicked, this, &CompPointsBox::deletePoint);
    if (session) {
        connect(session, &CompSession::compositionChanged, this, &CompPointsBox::refresh);
        connect(session, &CompSession::pointSelectionChanged, this, &CompPointsBox::refresh);
        connect(session, &CompSession::selectionChanged, this, &CompPointsBox::refresh);
    }
    refresh();
}

int CompPointsBox::shownPoint() const
{
    return m_point->currentIndex();
}

void CompPointsBox::refresh()
{
    const CompNode* n = m_session ? m_session->composition().node(m_node) : nullptr;
    m_refreshing = true;
    const int count = n ? int(n->path.pointCount()) : 0;
    if (m_point->count() != count) {
        m_point->clear();
        for (int i = 0; i < count; ++i)
            m_point->addItem(QString::number(i + 1));
    }
    int index = m_session ? m_session->pointSelection() : -1;
    if (index >= count)
        index = -1;
    m_point->setCurrentIndex(index);
    const bool have = n && index >= 0 && !n->locked;
    MaskPath path = n ? n->path.at(double(m_session->compFrame())) : MaskPath {};
    const bool valid = have && index < path.size();
    if (valid) {
        m_x->setValue(path[index].x);
        m_y->setValue(-path[index].y);
    } else {
        m_x->setValue(0.0);
        m_y->setValue(0.0);
    }
    m_x->setEnabled(valid);
    m_y->setEnabled(valid);
    m_add->setEnabled(valid);
    m_delete->setEnabled(valid && count > 3);
    m_draw->setEnabled(n && !n->locked);
    m_point->setEnabled(count > 0);
    m_refreshing = false;
}

void CompPointsBox::commitPosition()
{
    if (m_refreshing || !m_session)
        return;
    const int index = m_session->pointSelection();
    const QPointF pos(m_x->value(), -m_y->value());
    const quint64 id = m_node;
    const int64_t frame = m_session->compFrame();
    m_session->edit(tr("Move Point"), [=](Composition& c) {
        CompNode* n = c.node(id);
        if (!n || n->locked)
            return false;
        const MaskPath now = n->path.at(double(frame));
        if (index < 0 || index >= now.size() || now[index].pos() == pos)
            return false;
        return compops::setPolygonPoint(*n, frame, index, pos);
    });
}

void CompPointsBox::addPoint()
{
    if (!m_session)
        return;
    const int index = m_session->pointSelection();
    const quint64 id = m_node;
    int added = -1;
    m_session->edit(tr("Add Point"), [&](Composition& c) {
        CompNode* n = c.node(id);
        if (!n || n->locked || index < 0)
            return false;
        added = compops::insertPolygonPoint(*n, index, 0.5);
        return added >= 0;
    });
    if (added >= 0)
        m_session->setPointSelection(added);
}

void CompPointsBox::deletePoint()
{
    if (!m_session)
        return;
    const int index = m_session->pointSelection();
    const quint64 id = m_node;
    const bool done = m_session->edit(tr("Delete Point"), [&](Composition& c) {
        CompNode* n = c.node(id);
        return n && !n->locked && compops::removePolygonPoint(*n, index);
    });
    if (done)
        m_session->setPointSelection(-1);
}

} // namespace kk
