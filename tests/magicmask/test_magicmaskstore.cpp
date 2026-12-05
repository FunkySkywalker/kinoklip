// SPDX-License-Identifier: GPL-3.0-or-later
// Tests of the Magic Mask store and of how a node uses its mask (spec 226): frames held at the
// ends and between masks, the disk copy surviving a new session, removal, the node's JSON round
// trip and the CPU reference limiting a grade by the mask (also inverted).
#include "core/Grade.h"
#include "core/GradeMath.h"
#include "core/Serialization.h"
#include "magicmask/MagicMaskStore.h"
#include "render/GradeEval.h"

#include <QTemporaryDir>
#include <QTest>

using namespace kk;
using namespace kk::magicmask;

namespace {

QImage solid(int w, int h, uchar v)
{
    QImage i(w, h, QImage::Format_Grayscale8);
    i.fill(v);
    return i;
}

} // namespace

class TestMagicMaskStore : public QObject
{
    Q_OBJECT
private slots:
    void framesAreHeldAtTheEndsAndBetween()
    {
        MagicMaskStore& s = MagicMaskStore::instance();
        const quint64 id = MagicMaskStore::newId();
        QVERIFY(id != 0);
        QVERIFY(!s.get(id, 5));
        s.put(id, 10, solid(8, 4, 10));
        s.put(id, 20, solid(8, 4, 20));
        int64_t a = 0, b = 0;
        QVERIFY(s.range(id, &a, &b));
        QCOMPARE(a, int64_t(10));
        QCOMPARE(b, int64_t(20));
        QCOMPARE(s.get(id, 0)->constScanLine(0)[0], uchar(10)); // before the first
        QCOMPARE(s.get(id, 10)->constScanLine(0)[0], uchar(10));
        QCOMPARE(s.get(id, 15)->constScanLine(0)[0], uchar(10)); // between: the earlier holds
        QCOMPARE(s.get(id, 20)->constScanLine(0)[0], uchar(20));
        QCOMPARE(s.get(id, 99)->constScanLine(0)[0], uchar(20)); // after the last
        QVERIFY(s.has(id, 10) && !s.has(id, 15));
        s.remove(id);
        QVERIFY(!s.get(id, 10));
    }

    void diskCopySurvivesANewSession()
    {
        QTemporaryDir dir;
        MagicMaskStore& s = MagicMaskStore::instance();
        s.setRoot(dir.path());
        const quint64 id = MagicMaskStore::newId();
        s.put(id, 3, solid(8, 4, 77));
        s.put(id, 4, solid(8, 4, 88));
        s.dropMemory();
        const MaskPtr m = s.get(id, 3);
        QVERIFY(m);
        QCOMPARE(m->constScanLine(1)[1], uchar(77));
        int64_t a = 0, b = 0;
        QVERIFY(s.range(id, &a, &b));
        QCOMPARE(b, int64_t(4));
        const quint64 gen = s.generation();
        s.remove(id);
        QVERIFY(s.generation() > gen);
        QVERIFY(!QDir(dir.path() + QLatin1Char('/') + QString::number(id)).exists());
        s.setRoot(QString());
    }

    void nodeJsonRoundTrip()
    {
        ClipGrade g;
        const quint64 n = gradeops::initialize(g);
        g.node(n)->magic = {0x7123456789abcdefULL, true, true, 30.0};
        const ClipGrade back = serialization::gradeFromJson(serialization::gradeToJson(g));
        QCOMPARE(back.nodes[0].magic.id, quint64(0x7123456789abcdefULL));
        QVERIFY(back.nodes[0].magic.invert);
        QCOMPARE(back.nodes[0].magic.softness, 30.0);
        QVERIFY(back.nodes[0].hasKey());
        QVERIFY(back.nodes[0].isAnimated());
        // A node without one writes nothing.
        ClipGrade plain;
        gradeops::initialize(plain);
        QVERIFY(!serialization::gradeToJson(plain)[QLatin1String("nodes")].toArray()[0].toObject().contains(
            QLatin1String("magicMask")));
    }

    void cpuGradeIsLimitedByTheMask()
    {
        MagicMaskStore& s = MagicMaskStore::instance();
        const quint64 id = MagicMaskStore::newId();
        QImage m = solid(4, 2, 0);
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 2; ++x) // the left half
                m.scanLine(y)[x] = 255;
        s.put(id, 0, m);
        QImage base(40, 20, QImage::Format_ARGB32_Premultiplied);
        base.fill(QColor(100, 100, 100));
        for (const bool invert : {false, true}) {
            ClipGrade g;
            const quint64 n = gradeops::initialize(g);
            g.node(n)->params.setBase(gradekeys::GainR, 1.5);
            g.node(n)->magic = {id, true, invert, 0.0};
            QImage out = base;
            render::applyGrade(g, 0, out);
            const int left = qRed(out.pixel(5, 10)), right = qRed(out.pixel(35, 10));
            QVERIFY(std::abs((invert ? right : left) - 150) <= 1);
            QVERIFY(std::abs((invert ? left : right) - 100) <= 1);
        }
        // Disabled: the whole picture is graded.
        ClipGrade g;
        const quint64 n = gradeops::initialize(g);
        g.node(n)->params.setBase(gradekeys::GainR, 1.5);
        g.node(n)->magic = {id, false, false, 0.0};
        QImage out = base;
        render::applyGrade(g, 0, out);
        QVERIFY(std::abs(qRed(out.pixel(35, 10)) - 150) <= 1);
        s.remove(id);
    }
};

QTEST_MAIN(TestMagicMaskStore)
#include "test_magicmaskstore.moc"
