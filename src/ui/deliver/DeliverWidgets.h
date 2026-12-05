// SPDX-License-Identifier: GPL-3.0-or-later
// DeliverWidgets — the small painted pieces of the Deliver page's Resolve 21 look: flat bands
// with hairlines, outline pill buttons, the three-part tab strip and the preset button.
#pragma once

#include <QAbstractButton>
#include <QColor>
#include <QIcon>
#include <QPushButton>
#include <QStringList>
#include <QWidget>

namespace kk::deliver {

/// The dim colour of form labels (Resolve: mid grey labels, white values).
[[nodiscard]] QColor labelColor();
/// Right-aligned label of a form row in the dim label colour.
void dimLabel(QWidget* label);

/// A band of a panel: a flat fill and optional one-pixel lines at the top and bottom.
class Band : public QWidget
{
    Q_OBJECT
public:
    enum class Fill {
        Panel, ///< the window colour
        Title, ///< the darker panel title / toolbar colour
    };
    explicit Band(Fill fill = Fill::Panel, QWidget* parent = nullptr);
    void setLines(bool top, bool bottom);
    void setFill(Fill fill);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    Fill m_fill;
    bool m_top = false;
    bool m_bottom = false;
};

/// A button drawn as an outline pill (Browse, Add to Render Queue, Render All).
class PillButton : public QPushButton
{
    Q_OBJECT
public:
    explicit PillButton(const QString& text, QWidget* parent = nullptr);
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

/// Three (or more) tabs in one outlined strip, the current one dark.
class SegmentedTabs : public QWidget
{
    Q_OBJECT
public:
    explicit SegmentedTabs(const QStringList& names, QWidget* parent = nullptr);
    [[nodiscard]] int currentIndex() const { return m_current; }
    void setCurrentIndex(int index);
    void setTabEnabled(int index, bool enabled);
    void setTabToolTip(int index, const QString& tip);
    [[nodiscard]] QSize sizeHint() const override;

signals:
    void currentChanged(int index);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    bool event(QEvent* event) override;

private:
    [[nodiscard]] int indexAt(int x) const;
    int m_hover = -1; ///< tab under the mouse (Resolve look: its label turns bright)

    QStringList m_names;
    QList<bool> m_enabled;
    QStringList m_tips;
    int m_current = 0;
};

/// A collapsible section's heading: a chevron, the name and a hairline to the right edge.
class SectionHeading : public QWidget
{
    Q_OBJECT
public:
    explicit SectionHeading(const QString& text, bool open = false, QWidget* parent = nullptr);
    [[nodiscard]] bool isOpen() const { return m_open; }
    void setOpen(bool open);
    [[nodiscard]] QSize sizeHint() const override;

signals:
    void toggled(bool open);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    QString m_text;
    bool m_open;
};

/// The Preset row's button: an icon, the preset name and a chevron in a rounded plate; the
/// menu opens under it.
class PresetButton : public QAbstractButton
{
    Q_OBJECT
public:
    explicit PresetButton(QWidget* parent = nullptr);
    [[nodiscard]] QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
};

} // namespace kk::deliver
