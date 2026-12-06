// SPDX-License-Identifier: GPL-3.0-or-later
// Widget states of the Kinoklip style as in DaVinci Resolve 21: menu highlight band, focus outline,
// tool bar glyph tint (rest / hover / on / selected tool), tooltip box. With KK_GALLERY_DIR set the
// test also renders a gallery of every widget kind in its states (PNG files) for side-by-side
// comparison with the reference shots.
#include "app/KinoklipStyle.h"
#include "ui/common/Icons.h"
#include "ui/common/Resources.h"
#include "ui/common/StyleTokens.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QImage>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QSlider>
#include <QAbstractItemView>
#include <QSpinBox>
#include <QStyleOption>
#include <QStyleOptionComboBox>
#include <QStyleOptionMenuItem>
#include <QStyleOptionToolButton>
#include <QTabBar>
#include <QTest>
#include <QToolBar>
#include <QToolButton>

using namespace kk;
namespace tk = kk::style;

namespace {

QPalette resolvePalette()
{
    QPalette p;
    p.setColor(QPalette::Window, QColor(0x28, 0x28, 0x2e));
    p.setColor(QPalette::WindowText, QColor(214, 213, 218));
    p.setColor(QPalette::Base, QColor(0x1f, 0x1f, 0x1f));
    p.setColor(QPalette::Button, QColor(0x34, 0x32, 0x3a));
    p.setColor(QPalette::ButtonText, QColor(214, 213, 218));
    p.setColor(QPalette::Text, QColor(214, 213, 218));
    p.setColor(QPalette::Highlight, QColor(190, 56, 52));
    p.setColor(QPalette::HighlightedText, Qt::white);
    return p;
}

QImage canvas(QSize size, const QColor& fill)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(fill);
    return image;
}

/// The pixel of @p image closest to @p wanted, as a distance.
int nearest(const QImage& image, const QColor& wanted)
{
    int best = 1 << 20;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            best = std::min(best, std::abs(c.red() - wanted.red()) + std::abs(c.green() - wanted.green())
                                       + std::abs(c.blue() - wanted.blue()));
        }
    return best;
}

QIcon glyph()
{
    QPixmap pm(48, 48);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.fillRect(QRect(8, 8, 32, 32), Qt::white);
    return QIcon(pm);
}

QImage toolButton(QToolButton& b, QStyle::State state)
{
    QImage image = canvas(QSize(40, 40), QColor(0x21, 0x21, 0x26));
    QPainter p(&image);
    QStyleOptionToolButton opt;
    opt.initFrom(&b);
    opt.rect = QRect(0, 0, 40, 40);
    opt.state = QStyle::State_Enabled | QStyle::State_AutoRaise | state;
    opt.icon = b.icon();
    opt.iconSize = QSize(24, 24);
    opt.toolButtonStyle = Qt::ToolButtonIconOnly;
    opt.features = QStyleOptionToolButton::None;
    b.style()->drawComplexControl(QStyle::CC_ToolButton, &opt, &p, &b);
    return image;
}

QImage menuItem(const QString& text, QStyle::State state, QStyleOptionMenuItem::CheckType check = QStyleOptionMenuItem::NotCheckable,
    bool checked = false, QStyleOptionMenuItem::MenuItemType type = QStyleOptionMenuItem::Normal, int width = 320)
{
    QImage image = canvas(QSize(width, type == QStyleOptionMenuItem::Separator ? 7 : 20), QColor(0x28, 0x28, 0x2e));
    QPainter p(&image);
    QStyleOptionMenuItem opt;
    opt.rect = image.rect();
    opt.state = QStyle::State_Enabled | state;
    opt.palette = QApplication::palette();
    opt.font = QApplication::font();
    opt.text = text;
    opt.menuItemType = type;
    opt.checkType = check;
    opt.checked = checked;
    opt.menuHasCheckableItems = true;
    opt.reservedShortcutWidth = 90;
    QApplication::style()->drawControl(QStyle::CE_MenuItem, &opt, &p, nullptr);
    return image;
}

QString galleryDir()
{
    return qEnvironmentVariable("KK_GALLERY_DIR");
}

void save(const QImage& image, const QString& name)
{
    const QString dir = galleryDir();
    if (dir.isEmpty())
        return;
    QDir().mkpath(dir);
    image.save(dir + QLatin1Char('/') + name + QStringLiteral(".png"));
}

/// A strip of @p images side by side, 8 px apart on the window colour.
QImage strip(const QList<QImage>& images)
{
    int w = 8, h = 0;
    for (const QImage& i : images) {
        w += i.width() + 8;
        h = std::max(h, i.height());
    }
    QImage out = canvas(QSize(w, h + 16), QColor(0x28, 0x28, 0x2e));
    QPainter p(&out);
    int x = 8;
    for (const QImage& i : images) {
        p.drawImage(x, 8, i);
        x += i.width() + 8;
    }
    return out;
}

QImage grabWidget(QWidget& w)
{
    w.setPalette(QApplication::palette());
    w.ensurePolished();
    w.resize(w.sizeHint());
    return w.grab().toImage();
}

} // namespace

class TestWidgetStates : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        initResources();
        QApplication::setStyle(new KinoklipStyle);
        QApplication::setPalette(resolvePalette());
    }

    void menu_highlight_is_a_darker_band_with_brighter_text()
    {
        const tk::Colors c = tk::colors(QApplication::palette());
        const QImage rest = menuItem(QStringLiteral("Save Project\tCtrl+S"), QStyle::State_None);
        const QImage hot = menuItem(QStringLiteral("Save Project\tCtrl+S"), QStyle::State_Selected);
        QCOMPARE(rest.pixelColor(2, 2), QApplication::palette().color(QPalette::Window));
        QCOMPARE(hot.pixelColor(2, 2).rgb(), c.menuHighlight.rgb());
        QVERIFY(c.menuHighlight.lightness() < c.window.lightness());
        QVERIFY(c.menuTextSel.lightness() > c.menuText.lightness());
        QVERIFY(nearest(hot, c.menuTextSel) < 60);
        // the shortcut starts at one column, left aligned: both rows ink at the same x
        const auto firstInk = [&](const QImage& image, int fromX) {
            for (int x = fromX; x < image.width(); ++x)
                for (int y = 0; y < image.height(); ++y)
                    if (image.pixelColor(x, y).lightness() > 120)
                        return x;
            return -1;
        };
        const QImage longer = menuItem(QStringLiteral("Save As\tCtrl+Shift+S"), QStyle::State_None);
        QVERIFY(std::abs(firstInk(rest, 150) - firstInk(longer, 150)) <= 1);
        // separator: a one pixel line across the whole width, in a 7 px row
        const QImage sep = menuItem(QString(), QStyle::State_None, QStyleOptionMenuItem::NotCheckable, false, QStyleOptionMenuItem::Separator);
        QCOMPARE(sep.pixelColor(0, 3).rgb(), c.border.rgb());
        QCOMPARE(sep.pixelColor(319, 3).rgb(), c.border.rgb());
        QCOMPARE(sep.pixelColor(100, 2).rgb(), c.window.rgb());
    }

    void focused_field_has_the_red_outline()
    {
        const tk::Colors c = tk::colors(QApplication::palette());
        QCOMPARE(c.hot, QColor(230, 75, 61));
        QImage image = canvas(QSize(80, 20), c.window);
        QPainter p(&image);
        QStyleOptionFrame opt;
        opt.rect = image.rect();
        opt.palette = QApplication::palette();
        opt.lineWidth = 1;
        opt.state = QStyle::State_Enabled | QStyle::State_HasFocus;
        QApplication::style()->drawPrimitive(QStyle::PE_PanelLineEdit, &opt, &p, nullptr);
        QCOMPARE(image.pixelColor(0, 10), c.hot);
        QCOMPARE(image.pixelColor(40, 10).rgb(), c.field.rgb());
        opt.state = QStyle::State_Enabled;
        image.fill(c.window);
        QApplication::style()->drawPrimitive(QStyle::PE_PanelLineEdit, &opt, &p, nullptr);
        QCOMPARE(image.pixelColor(0, 10).rgb(), c.fieldBorder.rgb());
    }

    void tool_glyph_tint_follows_the_state()
    {
        const tk::Colors c = tk::colors(QApplication::palette());
        QActionGroup group(this);
        QAction select(QStringLiteral("Select")), blade(QStringLiteral("Blade")), snap(QStringLiteral("Snap"));
        for (QAction* a : {&select, &blade, &snap})
            a->setCheckable(true);
        group.addAction(&select);
        group.addAction(&blade);
        QToolButton rest, selected, toggle;
        for (QToolButton* b : {&rest, &selected, &toggle}) {
            b->setIcon(glyph());
            b->setAutoRaise(true);
            b->setToolButtonStyle(Qt::ToolButtonIconOnly);
        }
        selected.setDefaultAction(&blade);
        selected.setIcon(glyph());
        toggle.setDefaultAction(&snap);
        toggle.setIcon(glyph());
        const QImage normal = toolButton(rest, QStyle::State_None);
        const QImage hover = toolButton(rest, QStyle::State_MouseOver);
        const QImage tool = toolButton(selected, QStyle::State_On);
        const QImage on = toolButton(toggle, QStyle::State_On);
        QVERIFY(nearest(normal, c.toolIcon) <= 3);
        QVERIFY(nearest(hover, QColor(208, 208, 209)) <= 3); // loose glyph (panel header, viewer)
        QVERIFY(nearest(tool, c.hot) <= 3);
        QVERIFY(nearest(on, c.toolIconOn) <= 3);
        // no plate behind the glyph on hover
        QCOMPARE(hover.pixelColor(1, 1), QColor(0x21, 0x21, 0x26));
        // hovering the selected tool keeps it red
        QVERIFY(nearest(toolButton(selected, QStyle::State_On | QStyle::State_MouseOver), c.hot) <= 3);
    }

    void tooltips_are_black_boxes()
    {
        const tk::Colors c = tk::colors(QApplication::palette());
        QImage image = canvas(QSize(40, 20), c.window);
        QPainter p(&image);
        QStyleOption opt;
        opt.rect = image.rect();
        opt.palette = QApplication::palette();
        QApplication::style()->drawPrimitive(QStyle::PE_PanelTipLabel, &opt, &p, nullptr);
        QCOMPARE(image.pixelColor(0, 0), QColor(Qt::black));
        QCOMPARE(image.pixelColor(20, 10), QColor(Qt::black));
    }

    void spin_boxes_have_no_arrows()
    {
        QSpinBox spin;
        QStyleOptionSpinBox opt;
        opt.initFrom(&spin);
        opt.buttonSymbols = QAbstractSpinBox::UpDownArrows;
        QVERIFY(spin.style()->subControlRect(QStyle::CC_SpinBox, &opt, QStyle::SC_SpinBoxUp, &spin).isEmpty());
    }

    void pressed_glyph_dims_and_red_is_kept_with_the_scheme_highlight()
    {
        // Measured from the Resolve 21 state shots: tool bar glyph #858585 rest, #dcdcdd hovered,
        // #909092 held down; red (#e64b3d) for the selected tool even when the scheme's highlight is grey.
        QPalette violet = resolvePalette();
        violet.setColor(QPalette::Highlight, QColor(70, 68, 80));
        tk::setResolveLookOverride(1);
        const tk::Colors c = tk::colors(violet);
        QCOMPARE(c.hot, QColor(230, 75, 61));
        QVERIFY(std::abs(c.toolIcon.red() - 0x85) <= 6);
        tk::setResolveLookOverride(-1);
        QToolButton rest;
        rest.setIcon(glyph());
        rest.setAutoRaise(true);
        rest.setToolButtonStyle(Qt::ToolButtonIconOnly);
        QVERIFY(nearest(toolButton(rest, QStyle::State_Sunken), QColor(0x90, 0x90, 0x92)) <= 3);
        QToolBar bar;
        auto* inBar = new QToolButton(&bar);
        inBar->setIcon(glyph());
        inBar->setAutoRaise(true);
        inBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
        QVERIFY(nearest(toolButton(*inBar, QStyle::State_MouseOver), QColor(0xdc, 0xdc, 0xdd)) <= 3);
    }

    QImage pushButton(QStyle::State state, bool isDefault)
    {
        QPushButton button;
        QImage image = canvas(QSize(80, 24), QColor(0x28, 0x28, 0x2e));
        QPainter p(&image);
        QStyleOptionButton opt;
        opt.initFrom(&button);
        opt.rect = image.rect();
        opt.state = QStyle::State_Enabled | state;
        opt.features = isDefault ? QStyleOptionButton::DefaultButton : QStyleOptionButton::None;
        button.style()->drawPrimitive(QStyle::PE_PanelButtonCommand, &opt, &p, &button);
        return image;
    }

    void push_button_outline_is_grey_then_light_then_white_when_held()
    {
        // Resolve 21: rest #43474d, hover #ababab, pressed a #17181a fill in a white outline; the
        // default button keeps its red outline.
        const int y = 12;
        QCOMPARE(pushButton(QStyle::State_None, false).pixelColor(40, 0).rgb(), QColor(0x43, 0x47, 0x4d).rgb());
        QCOMPARE(pushButton(QStyle::State_MouseOver, false).pixelColor(40, 0).rgb(), QColor(0xab, 0xab, 0xab).rgb());
        const QImage down = pushButton(QStyle::State_Sunken, false);
        QCOMPARE(down.pixelColor(40, 0).rgb(), QColor(Qt::white).rgb());
        QCOMPARE(down.pixelColor(40, y).rgb(), QColor(0x17, 0x18, 0x1a).rgb());
        QCOMPARE(pushButton(QStyle::State_None, true).pixelColor(40, 0).rgb(), QColor(230, 75, 61).rgb());
        QCOMPARE(pushButton(QStyle::State_MouseOver, true).pixelColor(40, 0).rgb(), QColor(230, 75, 61).rgb());
    }

    void hovered_page_keeps_a_dim_label_and_gets_a_grey_line()
    {
        tk::setResolveLookOverride(1);
        QToolButton page;
        page.setProperty("kkPage", true);
        page.setCheckable(true);
        page.setIcon(glyph());
        page.setText(QStringLiteral("Cut"));
        QImage image = canvas(QSize(100, 48), QColor(0x17, 0x18, 0x1a));
        QPainter p(&image);
        QStyleOptionToolButton opt;
        opt.initFrom(&page);
        opt.rect = image.rect();
        opt.state = QStyle::State_Enabled | QStyle::State_AutoRaise | QStyle::State_MouseOver;
        opt.icon = page.icon();
        opt.iconSize = QSize(24, 24);
        opt.text = page.text();
        opt.toolButtonStyle = Qt::ToolButtonTextUnderIcon;
        page.style()->drawComplexControl(QStyle::CC_ToolButton, &opt, &p, &page);
        tk::setResolveLookOverride(-1);
        QCOMPARE(image.pixelColor(50, 47).rgb(), QColor(0x92, 0x92, 0x92).rgb());
    }

    void gallery()
    {
        if (galleryDir().isEmpty())
            QSKIP("KK_GALLERY_DIR not set");
        const QColor bar(0x21, 0x21, 0x26);
        // tool bar glyphs: rest, hover, pressed, on, selected tool, disabled
        QActionGroup group(this);
        QAction a(QStringLiteral("a")), b(QStringLiteral("b")), snap(QStringLiteral("s"));
        for (QAction* x : {&a, &b, &snap})
            x->setCheckable(true);
        group.addAction(&a);
        group.addAction(&b);
        QToolButton plain, tool, toggle;
        for (QToolButton* t : {&plain, &tool, &toggle}) {
            t->setIcon(kk::icon(QStringLiteral("blade")));
            t->setAutoRaise(true);
            t->setToolButtonStyle(Qt::ToolButtonIconOnly);
        }
        tool.setDefaultAction(&b);
        tool.setIcon(kk::icon(QStringLiteral("blade")));
        toggle.setDefaultAction(&snap);
        toggle.setIcon(kk::icon(QStringLiteral("blade")));
        save(strip({toolButton(plain, QStyle::State_None), toolButton(plain, QStyle::State_MouseOver),
                       toolButton(plain, QStyle::State_Sunken | QStyle::State_MouseOver), toolButton(toggle, QStyle::State_On),
                       toolButton(toggle, QStyle::State_On | QStyle::State_MouseOver), toolButton(tool, QStyle::State_On)}),
            QStringLiteral("toolbar"));
        // menu items
        save(strip({menuItem(QStringLiteral("Save Project\tCtrl+S"), QStyle::State_Selected),
                       menuItem(QStringLiteral("Save Project As...\tCtrl+Shift+S"), QStyle::State_None),
                       menuItem(QString(), QStyle::State_None, QStyleOptionMenuItem::NotCheckable, false, QStyleOptionMenuItem::Separator),
                       menuItem(QStringLiteral("Show Subtitle Regions"), QStyle::State_None, QStyleOptionMenuItem::NonExclusive, true),
                       menuItem(QStringLiteral("Show File Names"), QStyle::State_Selected, QStyleOptionMenuItem::NonExclusive, true),
                       menuItem(QStringLiteral("Open Recent Project"), QStyle::State_None, QStyleOptionMenuItem::NotCheckable, false, QStyleOptionMenuItem::SubMenu),
                       menuItem(QStringLiteral("New Bin\tCtrl+Shift+N"), QStyle::State_None)}),
            QStringLiteral("menu-items"));
        // a real menu
        QMenu menu;
        menu.addAction(QStringLiteral("New Project..."));
        menu.addAction(QStringLiteral("Save Project"))->setShortcut(QKeySequence(QStringLiteral("Ctrl+S")));
        menu.addSeparator();
        QAction* chk = menu.addAction(QStringLiteral("Show Subtitle Regions"));
        chk->setCheckable(true);
        chk->setChecked(true);
        menu.addAction(QStringLiteral("Disabled item"))->setEnabled(false);
        menu.addMenu(QStringLiteral("Submenu"));
        menu.setActiveAction(menu.actions().at(1));
        menu.show();
        QTest::qWait(30);
        save(menu.grab().toImage(), QStringLiteral("menu"));
        menu.hide();
        // controls (real widgets, rest state) in a form
        QWidget form;
        form.setPalette(QApplication::palette());
        form.setAutoFillBackground(true);
        auto* edit = new QLineEdit(QStringLiteral("Untitled"), &form);
        auto* editFocus = new QLineEdit(QStringLiteral("Untitled"), &form);
        auto* combo = new QComboBox(&form);
        combo->addItems({QStringLiteral("QuickTime"), QStringLiteral("MP4")});
        auto* spin = new QSpinBox(&form);
        spin->setRange(0, 9999);
        spin->setValue(1920);
        auto* ok = new QPushButton(QStringLiteral("Ok"), &form);
        auto* cancel = new QPushButton(QStringLiteral("Cancel"), &form);
        auto* check = new QCheckBox(QStringLiteral("Interlaced rendering"), &form);
        auto* checked = new QCheckBox(QStringLiteral("Interlaced rendering"), &form);
        checked->setChecked(true);
        auto* radio = new QRadioButton(QStringLiteral("Single clip"), &form);
        radio->setChecked(true);
        auto* radio2 = new QRadioButton(QStringLiteral("Individual clips"), &form);
        auto* tabs = new QTabBar(&form);
        for (const char* t : {"Video", "Audio", "File"})
            tabs->addTab(QLatin1String(t));
        int y = 8;
        for (QWidget* w : QList<QWidget*> {edit, editFocus, combo, spin, ok, cancel, check, checked, radio, radio2, tabs}) {
            w->ensurePolished();
            const QSize s = w->sizeHint();
            const int x = (w == cancel) ? 110 : (w == radio2) ? 110 : 8;
            w->setGeometry(x, (w == cancel || w == radio2) ? y - 30 : y, std::max(s.width(), 90), s.height());
            y += s.height() + 10;
        }
        form.resize(240, y);
        form.show();
        editFocus->setFocus();
        QTest::qWait(30);
        save(form.grab().toImage(), QStringLiteral("form"));
        // scroll bars, a slider
        QWidget bars;
        bars.setPalette(QApplication::palette());
        bars.setAutoFillBackground(true);
        auto* hbar = new QScrollBar(Qt::Horizontal, &bars);
        hbar->setRange(0, 100);
        hbar->setPageStep(60);
        hbar->setGeometry(8, 8, 200, tk::kScrollBar);
        auto* vbar = new QScrollBar(Qt::Vertical, &bars);
        vbar->setRange(0, 100);
        vbar->setPageStep(50);
        vbar->setGeometry(220, 8, tk::kScrollBar, 80);
        auto* slider = new QSlider(Qt::Horizontal, &bars);
        slider->setGeometry(8, 40, 200, 16);
        slider->setValue(50);
        bars.resize(240, 100);
        bars.show();
        QTest::qWait(30);
        save(bars.grab().toImage(), QStringLiteral("bars"));
        // combo popup
        combo->setCurrentIndex(0);
        combo->addItems({QStringLiteral("MXF"), QStringLiteral("PNG")});
        combo->showPopup();
        QTest::qWait(60);
        if (auto* view = combo->view(); view && view->window())
            save(view->window()->grab().toImage(), QStringLiteral("combo-popup"));
        combo->hidePopup();
    }
};

QTEST_MAIN(TestWidgetStates)
#include "test_widgetstates.moc"
