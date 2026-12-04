// SPDX-License-Identifier: GPL-3.0-or-later
// EmbeddedAudioPanel implementation.
#include "ui/mediapool/EmbeddedAudioPanel.h"

#include "ui/common/ChromeBar.h"
#include "ui/common/PanelInfo.h"
#include "ui/common/UiFonts.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>
#include <QWidget>

namespace kk {

/// The strips: numbers on top, a dB scale at the left, one bar per channel, "Monitor" at the end.
class ChannelMeters final : public QWidget
{
public:
    explicit ChannelMeters(QWidget* parent = nullptr)
        : QWidget(parent)
    {
        setMinimumSize(200, 120);
        setAutoFillBackground(false);
    }

    QString m_monitor; ///< label of the last strip

    void setChannels(int channels)
    {
        m_channels = channels;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        const QPalette& pal = palette();
        const QColor text = pal.color(QPalette::WindowText);
        QColor dim = text;
        dim.setAlphaF(0.7f);
        QColor scale = text;
        scale.setAlphaF(0.4f);
        const QColor barFill = pal.color(QPalette::Window);
        const QColor barLine = pal.color(QPalette::Window).darker(300);

        // Measured on a 1920 x 1080 screen, relative to the area under the tab row: the bars
        // are 10 px wide outlines on a 21 px pitch starting 28 px in, 48 px below the top and
        // 13 px above the bottom; numbers sit above them, the dB scale at the left.
        constexpr int kFirstBarX = 28;
        constexpr int kPitch = 21;
        constexpr int kBarW = 10;
        constexpr int kBarTop = 48;
        constexpr int kBottom = 13;
        constexpr int kNumberTop = 23;
        const int n = EmbeddedAudioPanel::kStrips;
        const int barH = height() - kBarTop - kBottom;

        p.setFont(uifonts::font(uifonts::Role::Small));
        for (int i = 0; i < n; ++i) {
            const QRect bar(kFirstBarX + kPitch * i, kBarTop, kBarW, barH);
            p.fillRect(bar, barFill);
            p.setPen(barLine);
            p.drawRect(bar.adjusted(0, 0, -1, -1));
            p.setPen(i < m_channels ? text : dim);
            p.drawText(QRect(bar.center().x() - kPitch / 2, kNumberTop - 4, kPitch, 14),
                Qt::AlignHCenter | Qt::AlignTop, QString::number(i + 1));
        }
        // The Monitor strip: two bars of 17 px after the channels.
        const int monX = 373;
        p.setPen(barLine);
        p.drawLine(360, 0, 360, height()); // between the channels and the Monitor strip
        p.setPen(text);
        p.drawText(QRect(monX - 14, kNumberTop - 6, 70, 14), Qt::AlignHCenter | Qt::AlignTop, m_monitor);
        for (int i = 0; i < 2; ++i) {
            const QRect bar(monX + 17 * i, kBarTop, 18, barH);
            p.fillRect(bar, barFill);
            p.setPen(barLine);
            p.drawRect(bar.adjusted(0, 0, -1, -1));
        }

        // dB scale (right aligned, ending 23 px in), marks at the measured heights of a
        // 373 px bar: 0 at the top, -50 near the bottom, compressed below -20.
        struct Mark { int db; double at; };
        static constexpr Mark kMarks[] = {{0, 0.0}, {-5, 0.126}, {-10, 0.252}, {-15, 0.379},
            {-20, 0.501}, {-30, 0.700}, {-40, 0.853}, {-50, 0.928}};
        p.setFont(uifonts::font(uifonts::Role::Tiny));
        p.setPen(scale);
        for (const Mark& m : kMarks) {
            const int y = kBarTop + int(barH * m.at);
            p.drawText(QRect(0, y - 7, 17, 14), Qt::AlignRight | Qt::AlignVCenter, QString::number(m.db));
            p.drawLine(20, y, 23, y);
        }
    }

private:
    int m_channels = 0;
};

EmbeddedAudioPanel::EmbeddedAudioPanel(QWidget* parent)
    : PanelFrame(tr("Embedded Audio"), parent)
{
    setObjectName(QStringLiteral("EmbeddedAudioPanel"));
    setPanelInfo(this, tr("Embedded Audio"),
        tr("Meters and waveform of the audio inside the clip shown in the source viewer."));
    auto* content = new QWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_tabs = new QTabBar;
    m_tabs->setObjectName(QStringLiteral("EmbeddedAudioTabs"));
    m_tabs->setDrawBase(false);
    m_tabs->setExpanding(false);
    m_tabs->setFont(uifonts::font(uifonts::Role::SectionHeader)); // 13 px
    m_tabs->addTab(tr("Meters"));
    m_tabs->addTab(tr("Waveform"));
    // Tab row: the title bar's fill and line, 30 px, tabs centred (Resolve 21).
    auto* tabRow = new ChromeBar(ChromeBar::Fill::PanelTitle, ChromeBar::BottomLine);
    tabRow->setFixedHeight(30);
    auto* tabLayout = new QHBoxLayout(tabRow);
    tabLayout->setContentsMargins(0, 0, 0, 0);
    tabLayout->addStretch(1);
    tabLayout->addWidget(m_tabs);
    tabLayout->addStretch(1);
    layout->addWidget(tabRow);

    m_meters = new ChannelMeters;
    m_meters->m_monitor = tr("Monitor");
    auto* waveform = new QLabel(tr("The waveform appears while the clip plays."));
    waveform->setAlignment(Qt::AlignCenter);
    waveform->setEnabled(false);
    m_pages = new QStackedWidget;
    m_pages->addWidget(m_meters);
    m_pages->addWidget(waveform);
    layout->addWidget(m_pages, 1);
    setContentWidget(content);

    connect(m_tabs, &QTabBar::currentChanged, m_pages, &QStackedWidget::setCurrentIndex);
}

void EmbeddedAudioPanel::setChannelCount(int channels)
{
    m_channels = channels;
    m_meters->setChannels(channels);
}

} // namespace kk
