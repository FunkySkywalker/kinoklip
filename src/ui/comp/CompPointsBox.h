// SPDX-License-Identifier: GPL-3.0-or-later
// CompPointsBox — the Inspector section "Points" of a Polygon / B-Spline node: pick a point,
// type its exact X / Y, add a point after it, delete it, or draw a whole new shape in the viewer.
#pragma once

#include "ui/inspector/ParamGroupBox.h"

#include <QPointer>

class QComboBox;
class QDoubleSpinBox;
class QToolButton;

namespace kk {

class CompSession;

/// Edits the points of the current node's shape at the comp frame (a key is made when the shape
/// is animated, like dragging in the viewer). X and Y are in timeline pixels around the node's
/// centre, Y up like the Center parameter; the point list is shared with the viewer's selection
/// (CompSession::pointSelection()). Every edit is one undo step.
///
/// Thread-safety: GUI thread only.
class CompPointsBox : public ParamGroupBox
{
    Q_OBJECT
public:
    CompPointsBox(CompSession* session, quint64 node, QWidget* parent = nullptr);

    /// The point shown in the fields (-1 = none).
    [[nodiscard]] int shownPoint() const;
    [[nodiscard]] QComboBox* pointCombo() const { return m_point; }
    [[nodiscard]] QDoubleSpinBox* xField() const { return m_x; }
    [[nodiscard]] QDoubleSpinBox* yField() const { return m_y; }

private:
    void refresh();
    void commitPosition();
    void addPoint();
    void deletePoint();

    QPointer<CompSession> m_session;
    quint64 m_node = 0;
    QComboBox* m_point = nullptr;
    QDoubleSpinBox* m_x = nullptr;
    QDoubleSpinBox* m_y = nullptr;
    QToolButton* m_draw = nullptr;
    QToolButton* m_add = nullptr;
    QToolButton* m_delete = nullptr;
    bool m_refreshing = false;
};

} // namespace kk
