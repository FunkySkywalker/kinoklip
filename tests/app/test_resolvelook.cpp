// SPDX-License-Identifier: GPL-3.0-or-later
// The "Resolve look" setting: on, the Kinoklip style, colour scheme and icon set and the Resolve 21
// metrics are used together; off, the user's own saved style and colour scheme and the older
// metrics (the look before the Resolve 21 pass), and the saved choices are never overwritten.
#include "app/Theme.h"
#include "core/Preferences.h"
#include "ui/common/ActionRegistry.h"
#include "ui/common/Icons.h"
#include "ui/common/Resources.h"
#include "ui/common/StandardActions.h"
#include "ui/common/StyleTokens.h"
#include "ui/timeline/TimelineLayout.h"

#include <QAction>
#include <QApplication>
#include <QImage>
#include <QSettings>
#include <QStandardPaths>
#include <QTest>

using namespace kk;

class TestResolveLook : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("kinoklip-tests"));
        QCoreApplication::setApplicationName(QStringLiteral("test_resolvelook"));
        QSettings().clear();
        initResources();
        style::setResolveLookOverride(0);
        theme::apply(*qApp);
    }

    void cleanupTestCase() { style::setResolveLookOverride(-1); }

    void metricsFollowTheSetting()
    {
        style::setResolveLookOverride(0);
        QVERIFY(!style::resolveLook());
        QCOMPARE(style::panelTitleHeight(), 26);
        QCOMPARE(style::pageBarHeight(), 36);
        QCOMPARE(style::pageButtonWidth(), 77);
        QCOMPARE(style::pageIcon(), 16);
        QCOMPARE(timelinemetrics::rulerHeight(), 26);
        QCOMPARE(timelinemetrics::defaultHeaderWidth(), 196);
        QCOMPARE(timelinemetrics::trackTopPad(), 0);
        QCOMPARE(timelinemetrics::defaultVideoHeight(), 84);

        style::setResolveLookOverride(1);
        QVERIFY(style::resolveLook());
        QCOMPARE(style::panelTitleHeight(), 30);
        QCOMPARE(style::pageBarHeight(), 48);
        QCOMPARE(style::pageButtonWidth(), 100);
        QCOMPARE(style::pageIcon(), 20);
        QCOMPARE(timelinemetrics::rulerHeight(), 40);
        QCOMPARE(timelinemetrics::defaultHeaderWidth(), 260);
        QCOMPARE(timelinemetrics::trackTopPad(), 10);
        QCOMPARE(timelinemetrics::defaultVideoHeight(), 85);
    }

    void onForcesOurStyleSchemeAndIconsAndOffRestoresTheUsersChoice()
    {
        style::setResolveLookOverride(0);
        theme::setStyle(QStringLiteral("Fusion"));
        theme::setColorScheme(QStringLiteral("BreezeLight"));
        QCOMPARE(theme::currentStyle(), QStringLiteral("Fusion"));
        QCOMPARE(theme::currentColorScheme(), QStringLiteral("BreezeLight"));
        QVERIFY(!theme::isDark());
        QVERIFY(!style::kinoklipActive());
        const QImage offIcon = icon(QStringLiteral("blade")).pixmap(24, 24).toImage();

        style::setResolveLookOverride(1);
        theme::apply(*qApp);
        QCOMPARE(theme::currentStyle(), QStringLiteral("Kinoklip"));
        QCOMPARE(theme::currentColorScheme(), QStringLiteral("Kinoklip"));
        QVERIFY(style::kinoklipActive());
        QVERIFY(theme::isDark());
        // The user's saved choices are untouched.
        QCOMPARE(QSettings().value(QLatin1String(prefs::kWidgetStyle)).toString(),
            QStringLiteral("Fusion"));
        QCOMPARE(QSettings().value(QLatin1String(prefs::kColorScheme)).toString(),
            QStringLiteral("BreezeLight"));
        // The Kinoklip icon set draws the name differently from the older icon.
        const QImage onIcon = icon(QStringLiteral("blade")).pixmap(24, 24).toImage();
        QVERIFY(onIcon != offIcon);
        // A style chosen while the look is on is stored for later, not applied.
        theme::setStyle(QStringLiteral("Fusion"));
        QCOMPARE(theme::currentStyle(), QStringLiteral("Kinoklip"));

        style::setResolveLookOverride(0);
        theme::apply(*qApp);
        QCOMPARE(theme::currentStyle(), QStringLiteral("Fusion"));
        QCOMPARE(theme::currentColorScheme(), QStringLiteral("BreezeLight"));
        QVERIFY(!theme::isDark());
        QVERIFY(!style::kinoklipActive());
        QCOMPARE(icon(QStringLiteral("blade")).pixmap(24, 24).toImage(), offIcon);
    }

    void theActionStoresTheSettingForTheNextStart()
    {
        style::setResolveLookOverride(0);
        QSettings().remove(QLatin1String(prefs::kResolveLook));
        ActionRegistry registry;
        registerStandardActions(registry);
        theme::registerActions(registry);
        QVERIFY(registry.contains(QStringLiteral("view.resolve_look")));
        QAction* look = registry.action(QStringLiteral("view.resolve_look"));
        QVERIFY(look->isCheckable());
        QVERIFY(!look->isChecked());
        QVERIFY(registry.menuEntries(QStringLiteral("settings")).size() > 0);

        look->trigger();
        QVERIFY(look->isChecked());
        QVERIFY(QSettings().value(QLatin1String(prefs::kResolveLook)).toBool());
        QVERIFY(!style::resolveLook()); // read at start: this run keeps what it has
        look->trigger();
        QVERIFY(!QSettings().value(QLatin1String(prefs::kResolveLook)).toBool());
    }

    void styleAndSchemeActionsWaitWhileTheLookIsOn()
    {
        style::setResolveLookOverride(1);
        ActionRegistry registry;
        registerStandardActions(registry);
        theme::registerActions(registry);
        QVERIFY(!registry.action(theme::styleActionId(QStringLiteral("Fusion")))->isEnabled());
        QVERIFY(!registry.action(theme::colorSchemeActionId(QStringLiteral("BreezeDark")))->isEnabled());
        style::setResolveLookOverride(0);
        ActionRegistry registry2;
        registerStandardActions(registry2);
        theme::registerActions(registry2);
        QVERIFY(registry2.action(theme::styleActionId(QStringLiteral("Fusion")))->isEnabled());
    }
};

QTEST_MAIN(TestResolveLook)
#include "test_resolvelook.moc"
