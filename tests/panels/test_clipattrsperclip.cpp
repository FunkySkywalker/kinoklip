// SPDX-License-Identifier: GPL-3.0-or-later
// Clip Attributes opened from a timeline clip: the audio channel routing is per clip (spec
// 31.16); the media pool's setting is the default that clips without their own follow.
#include "PanelTestUtils.h"
#include "core/MediaPool.h"
#include "core/Serialization.h"
#include "ui/dialogs/ClipAttributesDialog.h"

#include <QTemporaryDir>
#include <QTest>

using namespace kk;
using namespace kk::test;

namespace {

ClipAttributes withFormat(ChannelFormat format, int left = 0, int right = 1)
{
    ClipAttributes a;
    a.channelFormat = format;
    a.left = left;
    a.right = right;
    return a;
}

} // namespace

class TestClipAttrsPerClip : public QObject
{
    Q_OBJECT

    static QString addAudioItem(Project& project)
    {
        MediaItem item;
        item.id = QStringLiteral("m1");
        item.path = QStringLiteral("/nonexistent/a.wav");
        item.info.valid = true;
        item.info.hasAudio = true;
        item.info.audioChannels = 2;
        item.info.durationUs = 10'000'000;
        project.beginEdit(QStringLiteral("add"));
        project.mediaPool()->addItem(item);
        project.endEdit();
        return item.id;
    }

    /// Duplicates clip @p id with copy / paste right behind it; returns the copy's id.
    static quint64 duplicate(PanelFixture& f, quint64 id)
    {
        const editops::Clipboard cb = editops::copyClips(f.project.timeline()->data(), {id});
        f.project.beginEdit(QStringLiteral("Paste"));
        const QVector<quint64> ids = editops::pasteClips(f.project.timeline()->mutableData(), cb, 100);
        f.project.endEdit();
        return ids.value(0);
    }

private slots:
    void timelineChangeIsPerClipAndUndoable()
    {
        PanelFixture f;
        const QString item = addAudioItem(f.project);
        const quint64 a = f.addClip({TrackType::Audio, 0}, 0, 50);
        const quint64 b = duplicate(f, a);
        QVERIFY(b != 0 && b != a);

        const ClipAttributes mono = withFormat(ChannelFormat::Mono, 1);
        QVERIFY(clipattributes::applyToClips(f.project, {b}, mono, true));
        QCOMPARE(f.clip(b)->attributes.channelFormat, ChannelFormat::Mono);
        QCOMPARE(f.clip(b)->attributes.left, 1);
        QCOMPARE(f.clip(a)->attributes.channelFormat, ChannelFormat::Auto); // original untouched
        QVERIFY(f.project.mediaPool()->item(item)->attributes.isDefault()); // so is the item
        QVERIFY(f.project.timeline()->snapshot()->audioTracks[0].clips[1].attributes == mono
            || f.project.timeline()->snapshot()->audioTracks[0].clips[0].attributes == mono);

        // Same values again: nothing to do.
        QVERIFY(!clipattributes::applyToClips(f.project, {b}, mono, true));

        f.project.undo(); // one step
        QVERIFY(!f.clip(b)->audioMapping);
        QCOMPARE(f.clip(b)->attributes.channelFormat, ChannelFormat::Auto);
        f.project.redo();
        QCOMPARE(f.clip(b)->attributes.channelFormat, ChannelFormat::Mono);
        QCOMPARE(f.clip(a)->attributes.channelFormat, ChannelFormat::Auto);
    }

    void nonAudioChangesStayPerItem()
    {
        PanelFixture f;
        const QString item = addAudioItem(f.project);
        const quint64 a = f.addClip({TrackType::Audio, 0}, 0, 50);
        const quint64 b = duplicate(f, a);
        ClipAttributes r = withFormat(ChannelFormat::Mono);
        r.rotation = 90;
        QVERIFY(clipattributes::applyToClips(f.project, {b}, r, true));
        QCOMPARE(f.project.mediaPool()->item(item)->attributes.rotation, 90);
        QCOMPARE(f.project.mediaPool()->item(item)->attributes.channelFormat, ChannelFormat::Auto);
        QCOMPARE(f.clip(a)->attributes.rotation, 90);
        QCOMPARE(f.clip(a)->attributes.channelFormat, ChannelFormat::Auto);
        QCOMPARE(f.clip(b)->attributes.channelFormat, ChannelFormat::Mono);
        // The dialog's audio fields untouched (audioChanged false): no override is made.
        QVERIFY(clipattributes::applyToClips(f.project, {a}, withFormat(ChannelFormat::Stereo), false));
        QVERIFY(!f.clip(a)->audioMapping);
        QCOMPARE(f.clip(a)->attributes.channelFormat, ChannelFormat::Auto);
    }

    void mediaPoolIsTheDefaultForClipsWithoutOverride()
    {
        PanelFixture f;
        const QString item = addAudioItem(f.project);
        const quint64 a = f.addClip({TrackType::Audio, 0}, 0, 50);
        const quint64 b = duplicate(f, a);
        QVERIFY(clipattributes::applyToClips(f.project, {b}, withFormat(ChannelFormat::Mono), true));

        QVERIFY(clipattributes::apply(f.project, {item}, withFormat(ChannelFormat::Stereo, 1, 0)));
        QCOMPARE(f.clip(a)->attributes.channelFormat, ChannelFormat::Stereo); // follows
        QCOMPARE(f.clip(a)->attributes.left, 1);
        QCOMPARE(f.clip(b)->attributes.channelFormat, ChannelFormat::Mono); // keeps its own
        f.project.undo();
        QCOMPARE(f.clip(a)->attributes.channelFormat, ChannelFormat::Auto);
        QCOMPARE(f.clip(b)->attributes.channelFormat, ChannelFormat::Mono);
    }

    void copiesKeepAnIndependentOverride()
    {
        PanelFixture f;
        addAudioItem(f.project);
        const quint64 a = f.addClip({TrackType::Audio, 0}, 0, 50);
        QVERIFY(clipattributes::applyToClips(f.project, {a}, withFormat(ChannelFormat::Mono), true));
        const quint64 b = duplicate(f, a);
        QCOMPARE(f.clip(b)->attributes.channelFormat, ChannelFormat::Mono);
        QVERIFY(f.clip(b)->audioMapping.has_value());
        // Changing the copy leaves the original.
        QVERIFY(clipattributes::applyToClips(
            f.project, {b}, withFormat(ChannelFormat::Stereo, 1, 0), true));
        QCOMPARE(f.clip(a)->attributes.channelFormat, ChannelFormat::Mono);
        QCOMPARE(f.clip(b)->attributes.channelFormat, ChannelFormat::Stereo);
    }

    void saveLoadRoundTripAndOlderProjects()
    {
        PanelFixture f;
        addAudioItem(f.project);
        const quint64 a = f.addClip({TrackType::Audio, 0}, 0, 50);
        const quint64 b = duplicate(f, a);
        QVERIFY(clipattributes::applyToClips(
            f.project, {b}, withFormat(ChannelFormat::Stereo, 1, kMutedChannel), true));
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("p.kkproj"));
        QVERIFY(f.project.save(path));
        Project loaded;
        QString error;
        QVERIFY2(loaded.load(path, &error), qPrintable(error));
        const TimelineData& t = loaded.timeline()->data();
        const ClipData* la = editops::clipById(t, a);
        const ClipData* lb = editops::clipById(t, b);
        QVERIFY(la && lb);
        QVERIFY(!la->audioMapping);
        QVERIFY(lb->audioMapping.has_value());
        QCOMPARE(lb->attributes.channelFormat, ChannelFormat::Stereo);
        QCOMPARE(lb->attributes.right, kMutedChannel);
        QCOMPARE(la->attributes.channelFormat, ChannelFormat::Auto);
        // A clip without the key (older projects) has no override.
        const QJsonObject o = serialization::clipToJson(*la);
        QVERIFY(!o.contains(QLatin1String("audioMapping")));
    }
};

QTEST_MAIN(TestClipAttrsPerClip)
#include "test_clipattrsperclip.moc"
