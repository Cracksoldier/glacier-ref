#include "GlacierTestMain.h"
#include "TestBoards.h"

#include "glacier/core/BoardDocument.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QObject>
#include <QSignalSpy>

#include <limits>

using namespace Qt::StringLiterals;
using namespace glacier;

Q_DECLARE_METATYPE(glacier::DocumentDelta)

namespace {

QByteArray digestOf(const QByteArray &content)
{
    return QCryptographicHash::hash(content, QCryptographicHash::Sha256).toHex();
}

NewImage image(const QByteArray &content, QPointF pos = {}, QSize size = {100, 50})
{
    NewImage n;
    n.sha256 = digestOf(content);
    n.mediaType = u"image/png"_s;
    n.orientedSize = size;
    n.byteLength = content.size() + 1;
    n.position = pos;
    return n;
}

} // namespace

class TestBoardDocument : public QObject
{
    Q_OBJECT

private slots:
    void startsEmptyAndClean()
    {
        BoardDocument doc;
        QCOMPARE(doc.itemCount(), 0);
        QCOMPARE(doc.revision(), 0u);
        QVERIFY(!doc.isDirty());
        QVERIFY(!doc.documentToken().isNull());
        QVERIFY(doc.boundingRect().isNull());
        QCOMPARE(doc.validate(), QString());
    }

    void addImagesIsOneRevisionAndSignal()
    {
        BoardDocument doc;
        QSignalSpy changed(&doc, &BoardDocument::changed);
        QString error;
        const auto result = doc.addImages({image("a", {0, 0}), image("b", {200, 0})}, &error);
        QVERIFY2(result.has_value(), qPrintable(error));
        QCOMPARE(result->itemIds.size(), 2);
        QCOMPARE(result->newAssetIds.size(), 2);
        QCOMPARE(doc.revision(), 1u);
        QVERIFY(doc.isDirty());
        QCOMPARE(changed.size(), 1);
        const auto delta = changed.first().first().value<DocumentDelta>();
        QCOMPARE(delta.inserted.size(), 4); // two assets, two items
        for (const Id &id : result->itemIds)
            QVERIFY(delta.inserted.contains(id));
        QCOMPARE(doc.boundingRect(), QRectF(0, 0, 300, 50));
        QCOMPARE(doc.validate(), QString());
    }

    void displaySizeDefaultsToOrientedSize()
    {
        BoardDocument doc;
        const auto result = doc.addImages({image("a", {5, 6}, {640, 480})});
        QVERIFY(result);
        const ImageItemData *item = doc.item(result->itemIds.first());
        QVERIFY(item);
        QCOMPARE(item->displaySize, QSizeF(640, 480));
        QCOMPARE(item->transform.translationPart(), QPointF(5, 6));
        QCOMPARE(item->crop, QRectF(0, 0, 1, 1));
        QVERIFY(!item->locked);
    }

    void assetsAreDeduplicatedByDigest()
    {
        BoardDocument doc;
        const auto first = doc.addImages({image("same"), image("same", {300, 0})});
        QVERIFY(first);
        QCOMPARE(first->itemIds.size(), 2);
        QCOMPARE(first->newAssetIds.size(), 1);
        const auto second = doc.addImages({image("same", {600, 0})});
        QVERIFY(second);
        QVERIFY(second->newAssetIds.isEmpty());
        QCOMPARE(doc.assetCount(), 1);
        QCOMPARE(doc.item(second->itemIds.first())->assetId, first->newAssetIds.first());
    }

    // Frame geometry (spec §3): proportional to the content, title on top,
    // in group-local units, so it follows the group transform.
    void groupFrameGeometry()
    {
        const QRectF small(0, 0, 100, 50);
        GroupFrameGeometry g = glacier::groupFrameGeometry(GroupFrame{}, small);
        QCOMPARE(g.padding, 8.0); // minimums for small content
        QCOMPARE(g.outer, small.adjusted(-8, -8, 8, 8));
        QVERIFY(g.title.isNull());

        const QRectF large(0, 0, 4000, 1000);
        g = glacier::groupFrameGeometry(GroupFrame{true, DefaultGroupColor, true}, large);
        QCOMPARE(g.padding, 80.0); // 2 % of the longer side
        QCOMPARE(g.title.height(), 180.0); // 4.5 %
        QCOMPARE(g.outer, large.adjusted(-80, -80 - 180, 80, 80));
        QCOMPARE(g.title.top(), g.outer.top());
        QVERIFY(g.titleFontPixelSize > 0);

        QVERIFY(glacier::groupFrameGeometry(GroupFrame{false, DefaultGroupColor, true}, large).outer.isNull());
        QVERIFY(glacier::groupFrameGeometry(GroupFrame{}, QRectF()).outer.isNull());

        // Extent on the board follows the group transform (scale 2).
        BoardDocument doc;
        const QList<Id> ids = doc.addImages({test::fakeImage(1, {0, 0}), test::fakeImage(2, {200, 0})})->itemIds;
        GroupData group;
        group.id = Id::generate();
        group.name = u"g"_s;
        group.transform = Affine2D::scaling(2, 2);
        group.children = ids;
        DocumentChange change;
        change.insert.groups.append(group);
        for (const Id &id : ids) {
            ImageItemData child = *doc.image(id);
            child.groupId = group.id;
            child.transform = Affine2D::translation(child.transform.dx / 2, child.transform.dy / 2);
            change.update.images.append(child);
        }
        QVERIFY(doc.apply(change));
        QCOMPARE(doc.validate(), QString());
        QCOMPARE(doc.groupContentLocalBounds(group.id), QRectF(0, 0, 200, 100));
        QCOMPARE(doc.worldBounds(group.id), QRectF(0, 0, 400, 200));
        QCOMPARE(doc.extentBounds(group.id), QRectF(-16, -16, 432, 232)); // 8 local units of padding, scaled
        QCOMPARE(doc.boundingRect(), doc.extentBounds(group.id));
    }

    // Connections (spec §3): only between two different groups, once per pair;
    // a group cannot disappear while a connection references it.
    void connectorsValidateAndUndo()
    {
        BoardDocument doc;
        const QList<Id> ids = doc.addImages({test::fakeImage(1, {0, 0}), test::fakeImage(2, {200, 0}),
                                             test::fakeImage(3, {0, 300}), test::fakeImage(4, {200, 300})})->itemIds;
        auto makeGroup = [&](QList<Id> members) {
            GroupData g;
            g.id = Id::generate();
            g.name = u"g"_s;
            g.children = members;
            DocumentChange change;
            change.insert.groups.append(g);
            for (const Id &m : members) {
                ImageItemData child = *doc.image(m);
                child.groupId = g.id;
                change.update.images.append(child);
            }
            return doc.apply(change) ? g.id : Id();
        };
        const Id a = makeGroup({ids[0], ids[1]}), b = makeGroup({ids[2], ids[3]});
        QVERIFY(!a.isNull() && !b.isNull());

        ConnectorData c;
        c.id = Id::generate();
        c.from = a;
        c.to = b;
        c.label = u"inspired by"_s;
        DocumentChange insert;
        insert.insert.connectors.append(c);
        const auto inverse = doc.apply(insert);
        QVERIFY(inverse);
        QCOMPARE(doc.kind(c.id), EntityKind::Connector);
        QCOMPARE(doc.connectorsOf(a), QList<Id>{c.id});
        QCOMPARE(doc.snapshotAll().connectors, QList<ConnectorData>{c});
        QCOMPARE(doc.snapshot({a, b}).connectors, QList<ConnectorData>{c});
        QVERIFY(doc.snapshot({a}).connectors.isEmpty()); // only with both groups

        auto rejected = [&](ConnectorData bad) {
            bad.id = Id::generate();
            DocumentChange change;
            change.insert.connectors.append(bad);
            QString error;
            return !doc.apply(change, &error) && !error.isEmpty();
        };
        ConnectorData bad = c;
        bad.to = a;
        QVERIFY(rejected(bad)); // to itself
        bad = c;
        bad.from = b;
        bad.to = a;
        QVERIFY(rejected(bad)); // same pair, other direction
        bad = c;
        bad.to = ids[0];
        QVERIFY(rejected(bad)); // not a group
        bad = c;
        bad.label = QString(BoardDocument::MaxConnectorLabelLength + 1, u'x');
        QVERIFY(rejected(bad));

        DocumentChange dropGroup;
        dropGroup.remove = {a, ids[0], ids[1]};
        QVERIFY(!doc.apply(dropGroup)); // still referenced
        // The inverse of the insertion removes the connection again.
        QVERIFY(inverse->remove.contains(c.id));
        QVERIFY(doc.apply(*inverse));
        QVERIFY(!doc.connector(c.id));
        dropGroup.remove.removeAll(c.id);
        QVERIFY(doc.apply(dropGroup)); // nothing references the group now
    }

    void zOrderFollowsInsertion()
    {
        BoardDocument doc;
        const auto a = doc.addImages({image("a"), image("b")});
        const auto b = doc.addImages({image("c")});
        QVERIFY(a && b);
        const QList<Id> expected{a->itemIds[0], a->itemIds[1], b->itemIds[0]};
        QCOMPARE(doc.itemIdsByZ(), expected);
    }

    void rejectsInvalidBatchAtomically_data()
    {
        QTest::addColumn<int>("defect");
        QTest::newRow("bad digest") << 0;
        QTest::newRow("unsupported media type") << 1;
        QTest::newRow("zero size") << 2;
        QTest::newRow("too many pixels") << 3;
        QTest::newRow("non-finite position") << 4;
        QTest::newRow("outside coordinate range") << 5;
        QTest::newRow("asset too large") << 6;
    }

    void rejectsInvalidBatchAtomically()
    {
        QFETCH(int, defect);
        Limits limits;
        limits.maxDecodedPixels = 1000 * 1000;
        BoardDocument doc(limits);
        NewImage bad = image("bad");
        switch (defect) {
        case 0: bad.sha256 = "not-a-digest"; break;
        case 1: bad.mediaType = u"image/x-photoshop"_s; break;
        case 2: bad.orientedSize = QSize(0, 10); break;
        case 3: bad.orientedSize = QSize(2000, 1000); break;
        case 4: bad.position = QPointF(std::numeric_limits<double>::quiet_NaN(), 0); break;
        case 5: bad.position = QPointF(Limits::CoordinateLimit - 10, 0); break;
        case 6: bad.byteLength = limits.maxAssetBytes + 1; break;
        }
        QSignalSpy added(&doc, &BoardDocument::changed);
        QString error;
        QVERIFY(!doc.addImages({image("good"), bad}, &error).has_value());
        QVERIFY(!error.isEmpty());
        QCOMPARE(doc.itemCount(), 0);
        QCOMPARE(doc.assetCount(), 0);
        QCOMPARE(doc.revision(), 0u);
        QCOMPARE(added.size(), 0);
        QCOMPARE(doc.validate(), QString());
    }

    void enforcesItemLimit()
    {
        Limits limits;
        limits.maxItems = 3;
        BoardDocument doc(limits);
        QVERIFY(doc.addImages({image("a"), image("b")}));
        QString error;
        QVERIFY(!doc.addImages({image("c"), image("d")}, &error));
        QVERIFY(error.contains(u"3"_s));
        QCOMPARE(doc.itemCount(), 2);
        QVERIFY(doc.addImages({image("c")}));
    }

    void removeItemsKeepsAssetsUntilRemoved()
    {
        BoardDocument doc;
        const auto result = doc.addImages({image("a"), image("b")});
        QVERIFY(result);
        QSignalSpy removed(&doc, &BoardDocument::changed);

        QString error;
        QVERIFY(!doc.removeAssets({result->newAssetIds.first()}, &error)); // still referenced
        QVERIFY(doc.removeItems({result->itemIds.first()}));
        QCOMPARE(removed.size(), 1);
        QCOMPARE(doc.itemCount(), 1);
        QCOMPARE(doc.assetCount(), 2);
        QVERIFY(doc.removeAssets({result->newAssetIds.first()}));
        QCOMPARE(doc.assetCount(), 1);
        QVERIFY(!doc.assetByDigest(digestOf("a")));
        QCOMPARE(doc.validate(), QString());

        QVERIFY(!doc.removeItems({Id::generate()}, &error)); // unknown item: nothing removed
        QCOMPARE(doc.itemCount(), 1);
    }

    void markCleanTracksRevision()
    {
        BoardDocument doc;
        QVERIFY(doc.addImages({image("a")}));
        doc.markClean();
        QVERIFY(!doc.isDirty());
        QVERIFY(doc.addImages({image("b")}));
        QVERIFY(doc.isDirty());
    }
};

GLACIER_TEST_CORE_MAIN(TestBoardDocument)
#include "tst_boarddocument.moc"
