// SPDX-License-Identifier: GPL-3.0-or-later
// StyleTokens — the one source of sizes and colours of the Kinoklip widget style.
#pragma once

#include <QColor>
#include <QPalette>

class QAbstractButton;

namespace kk::style {

/// Sizes in device-independent pixels, measured from the reference look (a 1080p interface:
/// the 1280x720 reference shots times 1.5). Every control of KinoklipStyle and every widget that
/// has to look like one (mixer strips, keyframe rows, toggles in panels) reads these.
inline constexpr int kRadius = 3;           ///< push buttons, tool buttons, popups
inline constexpr int kWellRadius = 2;       ///< value fields, combo boxes, spin boxes
inline constexpr int kLine = 1;             ///< borders, separators
inline constexpr int kControlHeight = 20;   ///< smallest button / field height; the real one follows the font (controlHeight())
inline constexpr int kPaddingH = 8;         ///< text to the edge of a button or field
inline constexpr int kPaddingV = 3;
inline constexpr int kGroove = 2;           ///< slider groove thickness
inline constexpr int kHandle = 10;          ///< slider handle diameter (drawn 8 inside a 10 px hit box)
inline constexpr int kHandleHit = 12;       ///< slider handle extent along the groove
inline constexpr int kScrollBar = 11;       ///< scroll bar thickness: 1 track, 1 outline, 7 thumb, 1 outline, 1 track (R21)
inline constexpr int kScrollMinSlider = 24;
inline constexpr int kIndicator = 14;       ///< check box / radio button box
inline constexpr int kToggleWidth = 22;     ///< pill switch
inline constexpr int kToggleHeight = 12;
inline constexpr int kToggleDot = 8;
inline constexpr int kTabUnderline = 2;     ///< active tab underline
inline constexpr int kMenuArrowWidth = 14;  ///< room for the chevron of a tool button that opens a menu
inline constexpr int kTabHeight = 26;
inline constexpr int kMenuItemHeight = 20;
inline constexpr int kMenuBarPadding = 10;  ///< each side of a menu bar title (about 20 px between words)
inline constexpr int kMenuPadding = 4;
inline constexpr int kMenuTextIndent = 26;  ///< item left edge to the label (check mark / icon column before it)
inline constexpr int kMenuShortcutPad = 32; ///< shortcut column to the menu's right edge
inline constexpr int kMenuSeparator = 7;    ///< separator row height, the line in its middle
inline constexpr int kIconMax = 24;         ///< largest glyph of a bar or panel tool button while the Kinoklip style is active
inline constexpr int kFocusLine = 1;        ///< focus ring width
inline constexpr int kSpinButtons = 12;     ///< width of the spin box arrow column
inline constexpr int kComboArrow = 16;      ///< width of the combo box arrow column
inline constexpr int kProgressHeight = 6;
inline constexpr int kHeaderHeight = 22;
inline constexpr int kPanelTitleHeight = 30;   ///< panel title bars (R21 at 1920x1080: 29 + 1 line); see panelTitleHeight()
inline constexpr int kPanelTitleHeightClassic = 26; ///< the Kinoklip style's title bars without the Resolve look
inline constexpr int kBarButtonPad = 10;       ///< extra room each side of an interface bar button
inline constexpr int kMenuBarHeight = 20;      ///< menu bar, bottom line included (19 + 1)
inline constexpr int kInterfaceBarHeight = 36; ///< top panel-toggle bar, bottom line included (35 + 1)
inline constexpr int kTimelineToolbarHeight = 51; ///< timeline tool bar, its lines included (R21: 50 + the line below)
inline constexpr int kToolbarRowHeight = 24;   ///< second row (media pool / viewer toolbars), line included (23 + 1)
inline constexpr int kPageBarHeight = 48;      ///< bottom page bar, top line included (R21 at 1920x1080: 1 + 47)
inline constexpr int kPageButtonWidth = 100;   ///< page bar button (icon above the label); R21 pitch is 102
inline constexpr int kPageButtonGap = 2;
inline constexpr int kPageIcon = 20;
inline constexpr int kPageBarHeightClassic = 36;    ///< page bar without the Resolve look
inline constexpr int kPageButtonWidthClassic = 77;
inline constexpr int kPageIconClassic = 16;
inline constexpr int kPageUnderline = 2;       ///< red line under the current page
/// Custom-painted controls (Fairlight faders and knobs, Color wheels, node tiles).
inline constexpr int kFaderGroove = 3;
inline constexpr int kFaderCapWidth = 12;
inline constexpr int kFaderCapHeight = 20;
inline constexpr int kFaderCapRadius = 2;
inline constexpr int kKnobArc = 2;             ///< value arc width
inline constexpr int kKnobPointer = 2;
inline constexpr int kWheelRing = 4;           ///< hue ring thickness
inline constexpr int kWheelLine = 1;           ///< crosshair, outer ring
inline constexpr int kWheelPuck = 4;           ///< puck radius
inline constexpr int kWheelStrip = 4;          ///< master level groove height
inline constexpr int kNodeRadius = 3;
inline constexpr int kNodeLine = 1;
inline constexpr int kNodeLineSelected = 2;
inline constexpr int kNodeStripe = 2;          ///< colour line along the bottom of a tile

/// The colours of the style, all derived from the current palette so every colour scheme (the
/// Kinoklip scheme, Breeze Dark and Light, user schemes) keeps working.
struct Colors
{
    QColor window, text, textDisabled;
    QColor well;        ///< value fields: darker than the panel, no bevel
    QColor wellHover;
    QColor button;      ///< push button face
    QColor buttonHover;
    QColor buttonPressed;
    QColor border;      ///< hairlines (wells and menus; buttons have none)
    QColor accent;      ///< selection / on state (red in the Kinoklip scheme)
    QColor accentText;  ///< text on the accent
    QColor focus;
    QColor groove;      ///< slider groove, unchecked toggle
    QColor handle;
    QColor popup;       ///< menus, combo lists, tooltips: darker than the panel
    QColor header;      ///< group and section header bars, table headers
    QColor toolHover;   ///< flat tool button background on hover
    QColor toolPressed;
    QColor mark;         ///< the scheme's focus colour (red in Kinoklip): tab and page underlines, selected nodes, knob arcs
    QColor bar;          ///< menu bar, interface bar, page bar (R21 #17181a on a #28282e window)
    QColor barLine;      ///< the near-black line between bars and rows (R21 #090909)
    QColor pageActive;   ///< page bar button of the current page (near black)
    QColor faderCap, faderCapLine, faderGroove;
    QColor knobBody, knobArc;
    QColor wheelDisc, wheelRingOuter, wheelLine;
    QColor nodeFill, nodeBorder;
    // Resolve 21 widget states (measured from the reference shots; derived from the palette).
    QColor field;          ///< text fields, combo boxes, check boxes: near-black well (#1f1f1f)
    QColor fieldBorder;    ///< their 1 px outline (#070707)
    QColor hot;            ///< focus outline, hovered dialog button outline, selected tool (#e64b3d)
    QColor toolIcon;       ///< tool bar glyph at rest (#7d7d7d)
    QColor toolIconHover;  ///< hovered or pressed (#dcdcdd)
    QColor toolIconOn;     ///< toggle that is on (white)
    QColor menuHighlight;  ///< highlighted menu item band: darker than the menu (#1f1f1f)
    QColor menuText, menuTextSel, menuTextDisabled;
    QColor scrollTrack, scrollThumb; ///< scroll bar: #2d2f33 track, #5a5f66 thumb in a near-black outline, no hover change
    QColor tipBase, tipText; ///< tooltips: black box, white-blue text
    bool dark = true;
};

/// Colours for @p palette (Active group).
Colors colors(const QPalette& palette);

/// True when the "Resolve look" setting is on (Preferences > Appearance, Settings menu): the
/// Kinoklip widget style, colour scheme and icon set, and the Resolve 21 page layouts and
/// metrics, all together. The value at start comes from QSettings (prefs::kResolveLook) or the
/// environment variable KK_RESOLVE_LOOK=0/1 (a start-up override for tests and screenshots);
/// afterwards theme::setResolveLook() changes it live (the main window rebuilds its pages).
/// Off is the look before the Resolve 21 pass: the user's own style, colours and icons.
bool resolveLook();
/// Sets the value of the running session (use theme::setResolveLook(), which also applies it).
void setResolveLook(bool on);
/// Overrides resolveLook() for this process (tests, screenshots); -1 goes back to the setting.
void setResolveLookOverride(int on);

/// Panel title bar height of the Kinoklip style: R21's 30 px with the Resolve look, else 26.
int panelTitleHeight();
/// Page bar metrics of the Kinoklip style (R21's bigger bar with the Resolve look).
int pageBarHeight();
int pageButtonWidth();
int pageButtonGap();
int pageIcon();

/// True when the application's widget style is KinoklipStyle (custom-painted controls and
/// title bars follow Resolve's look only then; every other style keeps its own drawing).
bool kinoklipActive();

/// Height of a button, field or combo box for a font of @p fontHeight px: text plus padding, never
/// below kControlHeight (Resolve: 22 px at its 9 pt text).
int controlHeight(int fontHeight);

/// Mix of @p a and @p b, @p t = weight of @p b.
QColor mix(const QColor& a, const QColor& b, double t);

/// Marks a check box so KinoklipStyle draws it as a pill switch (red dot = on) instead of a box.
void setToggle(QAbstractButton* button, bool toggle = true);
bool isToggle(const QAbstractButton* button);

} // namespace kk::style
