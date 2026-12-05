#include "GlacierTestMain.h"
#include "TestBoards.h"

#include "glacier/canvas/BoardItems.h"
#include "glacier/canvas/BoardScene.h"
#include "glacier/canvas/BoardView.h"
#include "glacier/canvas/ConnectorItem.h"
#include "glacier/core/BoardDocument.h"
#include "glacier/editing/CommandController.h"
#include "glacier/editing/Geometry.h"
#include "glacier/editing/Operations.h"

#include <QAction>
#include <QApplication>
#include <QMimeData>
#include <QObject>
#include <QSignalSpy>
#include <QWheelEvent>

using namespace Qt::StringLiterals;
using namespace glacier;
using namespace glacier::canvas;
using namespace glacier::editing;
using glacier::test::fakeImage;

namespace {

void sendMouse(QWidget *target, QEvent::Type type, QPointF pos, Qt::MouseButton button,
               Qt::MouseButtons buttons, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    QMouseEvent event(type, pos, target->mapToGlobal(pos), button, buttons, modifiers);
    QApplication::sendEvent(target, &event);
}

void drag(QWidget *target, QPointF from, QPointF to, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    sendMouse(target, QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton, modifiers);
    sendMouse(target, QEvent::MouseMove, (from + to) / 2, Qt::NoButton, Qt::LeftButton, modifiers);
    sendMouse(target, QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton, modifiers);
    sendMouse(target, QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton, modifiers);
}

bool fuzzy(QPointF a, QPointF b, double tolerance)
{
    return std::abs(a.x() - b.x()) <= tolerance && std::abs(a.y() - b.y()) <= tolerance;
}

} // namespace

class TestBoardView : public QObject
{
    Q_OBJECT

    std::unique_ptr<BoardDocument> m_doc;
    std::unique_ptr<CommandController> m_controller;
    std::unique_ptr<BoardScene> m_scene;
    std::unique_ptr<BoardView> m_view;
    QList<Id> m_ids;

    QPointF toView(QPointF scenePos) const { return m_view->viewportTransform().map(scenePos); }
    QUndoStack *stack() const { return m_controller->undoStack(); }

private slots:
    void initTestCase() { qRegisterMetaType<const QMimeData *>(); }

    void init()
    {
        m_doc = std::make_unique<BoardDocument>();
        m_ids = m_doc->addImages({fakeImage(1, {0, 0}), fakeImage(2, {300, 0}), fakeImage(3, {0, 300})})->itemIds;
        m_controller = std::make_unique<CommandController>(m_doc.get());
        m_scene = std::make_unique<BoardScene>(m_doc.get(), nullptr);
        m_view = std::make_unique<BoardView>();
        m_view->setBoardScene(m_scene.get());
        m_view->setController(m_controller.get());
        m_view->resize(800, 600);
        m_view->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_view.get()));
        m_view->fitBoard();
    }

    void cleanup()
    {
        m_view.reset();
        m_scene.reset();
        m_controller.reset();
        m_doc.reset();
    }

    // --- M1 navigation and selection (unchanged behaviour) ---------------------

    void sceneMirrorsDocument()
    {
        QCOMPARE(m_scene->itemFor(m_ids[1])->sceneBoundingRect(), QRectF(300, 0, 100, 100));
        QVERIFY(m_doc->addImages({fakeImage(4, {600, 600})}));
        QCOMPARE(m_scene->items().size(), 4);
        QVERIFY(m_doc->removeItems({m_ids[0]}));
        QCOMPARE(m_scene->items().size(), 3);
        QVERIFY(!m_scene->itemFor(m_ids[0]));
    }

    void zoomIsClamped()
    {
        const QPointF centre = m_view->viewport()->rect().center();
        m_view->setZoom(1000, centre);
        QCOMPARE(m_view->zoom(), BoardView::MaxZoom);
        m_view->setZoom(0.00001, centre);
        QCOMPARE(m_view->zoom(), BoardView::MinZoom);
    }

    void zoomKeepsPointUnderCursor()
    {
        const QPointF cursor(130, 410);
        const QPointF before = m_view->mapToScene(cursor.toPoint());
        m_view->zoomBy(3.0, cursor);
        QVERIFY(fuzzy(before, m_view->mapToScene(cursor.toPoint()), 2.0 / m_view->zoom()));
    }

    void wheelZoomsAtCursor()
    {
        const double before = m_view->zoom();
        const QPointF pos(200, 150);
        QWheelEvent wheel(pos, m_view->viewport()->mapToGlobal(pos), QPoint(), QPoint(0, 120), Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(m_view->viewport(), &wheel);
        QVERIFY(std::abs(m_view->zoom() / before - BoardView::WheelStep) < 1e-9);
    }

    void fitBoardAndSelection()
    {
        const QRectF visible = m_view->mapToScene(m_view->viewport()->rect()).boundingRect();
        QVERIFY(visible.contains(m_doc->boundingRect()));
        m_scene->itemFor(m_ids[1])->setSelected(true);
        m_view->fitSelection();
        QVERIFY(fuzzy(m_view->viewCenter(), QPointF(350, 50), 2.0 / m_view->zoom()));
    }

    void shiftClickAndRubberBand()
    {
        QWidget *vp = m_view->viewport();
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView({50, 50}).toPoint());
        QCOMPARE(m_scene->selectedIds(), QList<Id>{m_ids[0]});
        QTest::mouseClick(vp, Qt::LeftButton, Qt::ShiftModifier, toView({350, 50}).toPoint());
        QCOMPARE(m_scene->selectedIds().size(), 2);
        QTest::mouseClick(vp, Qt::LeftButton, Qt::ShiftModifier, toView({50, 50}).toPoint());
        QCOMPARE(m_scene->selectedIds(), QList<Id>{m_ids[1]});
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView({250, 250}).toPoint());
        QVERIFY(m_scene->selectedIds().isEmpty());
        drag(vp, toView({-20, -20}), toView({420, 60}));
        QCOMPARE(m_scene->selectedIds().size(), 2);
        drag(vp, toView({-20, 280}), toView({60, 420}), Qt::ShiftModifier);
        QCOMPARE(m_scene->selectedIds().size(), 3);
    }

    void navigationDoesNotChangeGeometry()
    {
        const Snapshot before = m_doc->snapshotAll();
        const quint64 revision = m_doc->revision();
        m_view->zoomBy(4, {100, 100});
        m_view->fitBoard();
        sendMouse(m_view->viewport(), QEvent::MouseButtonPress, {400, 300}, Qt::MiddleButton, Qt::MiddleButton);
        sendMouse(m_view->viewport(), QEvent::MouseMove, {320, 250}, Qt::NoButton, Qt::MiddleButton);
        sendMouse(m_view->viewport(), QEvent::MouseButtonRelease, {320, 250}, Qt::MiddleButton, Qt::NoButton);
        QCOMPARE(m_doc->snapshotAll(), before);
        QCOMPARE(m_doc->revision(), revision);
        QCOMPARE(stack()->count(), 0);
    }

    // --- M2 gestures ----------------------------------------------------------

    void moveIsOneUndoStep()
    {
        const QPointF start = toView({50, 50});
        drag(m_view->viewport(), start, start + QPointF(80, 40));
        QCOMPARE(stack()->count(), 1);
        const QPointF moved = m_doc->worldBounds(m_ids[0]).topLeft();
        QVERIFY(fuzzy(moved, QPointF(80, 40) / m_view->zoom(), 2.0 / m_view->zoom()));
        QCOMPARE(m_scene->itemFor(m_ids[0])->sceneBoundingRect().topLeft(), moved);
        stack()->undo();
        QCOMPARE(m_doc->worldBounds(m_ids[0]).topLeft(), QPointF(0, 0));
        QCOMPARE(m_scene->itemFor(m_ids[0])->sceneBoundingRect().topLeft(), QPointF(0, 0));
    }

    void escapeCancelsGesture()
    {
        QWidget *vp = m_view->viewport();
        const QPointF start = toView({50, 50});
        sendMouse(vp, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
        sendMouse(vp, QEvent::MouseMove, start + QPointF(60, 60), Qt::NoButton, Qt::LeftButton);
        QVERIFY(m_view->isGestureActive());
        QVERIFY(m_scene->itemFor(m_ids[0])->sceneBoundingRect().topLeft() != QPointF(0, 0)); // previewing
        QTest::keyClick(m_view.get(), Qt::Key_Escape);
        QVERIFY(!m_view->isGestureActive());
        QCOMPARE(m_scene->itemFor(m_ids[0])->sceneBoundingRect().topLeft(), QPointF(0, 0));
        sendMouse(vp, QEvent::MouseButtonRelease, start + QPointF(60, 60), Qt::LeftButton, Qt::NoButton);
        QCOMPARE(stack()->count(), 0);
        QCOMPARE(m_doc->worldBounds(m_ids[0]).topLeft(), QPointF(0, 0));
    }

    void resizeKeepsAspectUnlessShift()
    {
        m_scene->selectIds({m_ids[0]});
        drag(m_view->viewport(), toView({100, 100}), toView({100, 100}) + QPointF(60, 20)); // bottom-right handle
        QCOMPARE(stack()->count(), 1);
        const QRectF b = m_doc->worldBounds(m_ids[0]);
        QVERIFY(b.width() > 100);
        QVERIFY(std::abs(b.width() - b.height()) < 1e-6); // aspect preserved
        QCOMPARE(b.topLeft(), QPointF(0, 0));             // anchored at the opposite corner

        drag(m_view->viewport(), toView({b.right(), b.center().y()}), toView({b.right(), b.center().y()}) + QPointF(50, 0),
             Qt::ShiftModifier); // right edge, non-uniform
        const QRectF c = m_doc->worldBounds(m_ids[0]);
        QVERIFY(c.width() > b.width());
        QVERIFY(std::abs(c.height() - b.height()) < 1e-6);
    }

    void rotateSnapsWithShift()
    {
        m_scene->selectIds({m_ids[0]});
        const auto handles = TransformTool::handles(TransformTool::frameFor(*m_scene, {m_ids[0]}), *m_view);
        QPointF rotate;
        for (const auto &[h, pos] : handles)
            if (h == TransformTool::Handle::Rotate)
                rotate = pos;
        const QPointF centre = toView({50, 50});
        const QPointF target = centre + QPointF(70, -12); // roughly 80 degrees clockwise
        drag(m_view->viewport(), rotate, target, Qt::ShiftModifier);
        QCOMPARE(stack()->count(), 1);
        const double angle = rotationDegrees(m_doc->worldTransform(m_ids[0]));
        QVERIFY2(std::abs(std::remainder(angle, 15.0)) < 1e-6, qPrintable(QString::number(angle)));
        QVERIFY(std::abs(angle) > 10);
        QVERIFY(fuzzy(m_doc->worldBounds(m_ids[0]).center(), QPointF(50, 50), 1e-6)); // about the centre
    }

    void lockedItemsDoNotMove()
    {
        QVERIFY(m_controller->run(ops::setLocked(*m_doc, {m_ids[0]}, true), u"Lock"_s));
        const QPointF start = toView({50, 50});
        drag(m_view->viewport(), start, start + QPointF(80, 40));
        QCOMPARE(m_doc->worldBounds(m_ids[0]).topLeft(), QPointF(0, 0));
        QCOMPARE(stack()->count(), 1); // only the lock
    }

    void groupEnterAndLeave()
    {
        const OpResult grouped = ops::group(*m_doc, {m_ids[0], m_ids[1]}, {});
        QVERIFY(m_controller->run(grouped, u"Group"_s));
        const Id g = grouped.created.first();
        QWidget *vp = m_view->viewport();
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView({50, 50}).toPoint());
        QCOMPARE(m_scene->selectedIds(), QList<Id>{g}); // clicking a member selects the group

        QTest::mouseDClick(vp, Qt::LeftButton, Qt::NoModifier, toView({50, 50}).toPoint());
        QCOMPARE(m_scene->activeGroup(), g);
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView({350, 50}).toPoint());
        QCOMPARE(m_scene->selectedIds(), QList<Id>{m_ids[1]}); // members are editable now

        // Moving a member inside the group changes only its local transform.
        drag(vp, toView({350, 50}), toView({350, 50}) + QPointF(0, 50));
        QCOMPARE(m_doc->groupOf(m_ids[1]), g);
        QVERIFY(m_doc->worldBounds(m_ids[1]).top() > 0);

        QTest::keyClick(m_view.get(), Qt::Key_Escape);
        QVERIFY(m_scene->activeGroup().isNull());
        QCOMPARE(m_scene->selectedIds(), QList<Id>{g});
    }

    // Group frames (spec §3): the frame belongs to the group: clicking or
    // dragging it, a rubber band touching it, double-click to enter, and a
    // double-click on the title asks for a rename.
    void groupFrameActsAsTheGroup()
    {
        const OpResult grouped = ops::group(*m_doc, {m_ids[0], m_ids[1]}, {});
        QVERIFY(m_controller->run(grouped, u"Group"_s));
        const Id g = grouped.created.first();
        QWidget *vp = m_view->viewport();
        GroupItem *item = m_scene->groupItem(g);
        QVERIFY(item && item->hasVisibleFrame());
        QVERIFY(item->sceneBoundingRect().contains(m_doc->worldBounds(g)));
        QVERIFY(!m_view->grab().isNull()); // paints

        // (200, 50) lies between the two pictures: only the frame is there.
        const QPointF between(200, 50);
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView(between).toPoint());
        QCOMPARE(m_scene->selectedIds(), QList<Id>{g});

        const QPointF before = m_doc->worldBounds(m_ids[0]).topLeft();
        drag(vp, toView(between), toView(between) + QPointF(40, 30));
        QVERIFY(m_doc->worldBounds(m_ids[0]).topLeft().x() > before.x());
        QVERIFY(m_controller->undoStack()->canUndo());
        m_controller->undoStack()->undo();
        QCOMPARE(m_doc->worldBounds(m_ids[0]).topLeft(), before);

        // A rubber band that touches only the frame selects the group.
        m_scene->clearSelection();
        const QRectF frame = m_doc->extentBounds(g);
        drag(vp, toView(frame.topLeft() - QPointF(40, 40)), toView(frame.topLeft() + QPointF(3, 3)));
        QCOMPARE(m_scene->selectedIds(), QList<Id>{g});

        // Double-click on the frame enters the group.
        QTest::mouseDClick(vp, Qt::LeftButton, Qt::NoModifier, toView(between).toPoint());
        QCOMPARE(m_scene->activeGroup(), g);
        QTest::keyClick(m_view.get(), Qt::Key_Escape);
        QVERIFY(m_scene->activeGroup().isNull());

        // Title: double-click asks for a rename instead.
        QVERIFY(m_controller->run(ops::setGroupStyle(*m_doc, {g}, GroupFrame{true, 0xFFE58A3Au, true}), u"Style"_s));
        QVERIFY(m_doc->extentBounds(g).top() < frame.top()); // the title bar adds height
        QSignalSpy title(m_view.get(), &BoardView::groupTitleActivated);
        const QPointF onTitle(200, m_doc->extentBounds(g).top() + 6);
        QTest::mouseDClick(vp, Qt::LeftButton, Qt::NoModifier, toView(onTitle).toPoint());
        QCOMPARE(title.size(), 1);
        QCOMPARE(title.first().first().value<Id>(), g);
        QVERIFY(m_scene->activeGroup().isNull());
        QVERIFY(!m_view->grab().isNull());

        // A hidden frame: the space between the pictures is empty again.
        QVERIFY(m_controller->run(ops::setGroupStyle(*m_doc, {g}, GroupFrame{false, DefaultGroupColor, false}), u"Style"_s));
        QVERIFY(!item->hasVisibleFrame());
        m_scene->clearSelection();
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView(between).toPoint());
        QVERIFY(m_scene->selectedIds().isEmpty());
    }

    // Connections between groups (spec §3): clipped at the frames (also when
    // rotated), following a group live during a drag, selectable by click,
    // double-click asks for the style, and the connect handle creates one.
    void connectionsOnTheCanvas()
    {
        const QList<Id> more = m_doc->addImages({fakeImage(4, {600, 0}), fakeImage(5, {900, 0})})->itemIds;
        const OpResult ga = ops::group(*m_doc, {m_ids[0], m_ids[1]}, {});
        QVERIFY(m_controller->run(ga, u"Group"_s));
        const OpResult gb = ops::group(*m_doc, more, {});
        QVERIFY(m_controller->run(gb, u"Group"_s));
        const Id a = ga.created.first(), b = gb.created.first();
        m_view->fitBoard();
        QWidget *vp = m_view->viewport();

        const OpResult connected = ops::connect(*m_doc, a, b);
        QVERIFY(m_controller->run(connected, u"Connect"_s));
        const Id c = connected.created.first();
        ConnectorItem *item = m_scene->connectorItem(c);
        QVERIFY(item);
        QLineF line = item->line();
        QVERIFY(qAbs(line.p1().x() - m_doc->extentBounds(a).right()) < 0.5);
        QVERIFY(qAbs(line.p2().x() - m_doc->extentBounds(b).left()) < 0.5);
        QVERIFY(!m_view->grab().isNull());

        // Live during a drag preview, and after the commit.
        const QPointF member = toView({50, 50});
        sendMouse(vp, QEvent::MouseButtonPress, member, Qt::LeftButton, Qt::LeftButton);
        sendMouse(vp, QEvent::MouseMove, member + QPointF(0, 20), Qt::NoButton, Qt::LeftButton);
        sendMouse(vp, QEvent::MouseMove, member + QPointF(0, 40), Qt::NoButton, Qt::LeftButton);
        QVERIFY(item->line().p1().y() > line.p1().y()); // follows the preview
        sendMouse(vp, QEvent::MouseButtonRelease, member + QPointF(0, 40), Qt::LeftButton, Qt::NoButton);
        QVERIFY(item->line().p1().y() > line.p1().y());
        m_controller->undoStack()->undo();
        QCOMPARE(item->line(), line);

        // Click on the line selects the connection (and only it).
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView(line.pointAt(0.3)).toPoint());
        QCOMPARE(m_scene->selectedConnector(), c);
        QVERIFY(m_scene->selectedIds().isEmpty());
        QVERIFY(item->isConnectorSelected());
        // Clicking a picture selects it and ends the connection's selection.
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, member.toPoint());
        QVERIFY(m_scene->selectedConnector().isNull());
        QVERIFY(!item->isConnectorSelected());

        QSignalSpy activated(m_view.get(), &BoardView::connectorActivated);
        QTest::mouseDClick(vp, Qt::LeftButton, Qt::NoModifier, toView(line.pointAt(0.6)).toPoint());
        QCOMPARE(activated.size(), 1);
        QCOMPARE(activated.first().first().value<Id>(), c);

        // A rotated group: the line ends exactly on its rotated frame.
        QVERIFY(m_controller->run(ops::rotate(*m_doc, {b}, 30), u"Rotate"_s));
        line = item->line();
        const QPolygonF outline = m_scene->groupOutline(b);
        const QPointF dir = (line.p2() - line.p1()) / line.length();
        QVERIFY(!outline.containsPoint(line.p2() - dir * 1.0, Qt::OddEvenFill));
        QVERIFY(outline.containsPoint(line.p2() + dir * 1.0, Qt::OddEvenFill));

        // The connect handle: drag from group A onto group B.
        QVERIFY(m_controller->run(ops::remove(*m_doc, {c}), u"Delete"_s));
        QVERIFY(!m_scene->connectorItem(c));
        m_scene->selectIds({a});
        const QRectF frameA = m_doc->extentBounds(a);
        const QPointF handle = toView(QPointF(frameA.right(), frameA.center().y())) + QPointF(16, 0);
        const QPointF target = toView(m_doc->extentBounds(b).center());
        // Escape cancels.
        sendMouse(vp, QEvent::MouseButtonPress, handle, Qt::LeftButton, Qt::LeftButton);
        sendMouse(vp, QEvent::MouseMove, target, Qt::NoButton, Qt::LeftButton);
        QTest::keyClick(m_view.get(), Qt::Key_Escape);
        sendMouse(vp, QEvent::MouseButtonRelease, target, Qt::LeftButton, Qt::NoButton);
        QVERIFY(m_doc->connectors().isEmpty());
        // A real drag connects.
        m_scene->selectIds({a});
        drag(vp, handle, target);
        QCOMPARE(m_doc->connectors().size(), 1);
        const ConnectorData made = *m_doc->connectors().begin();
        QCOMPARE(made.from, a);
        QCOMPARE(made.to, b);
        QCOMPARE(m_scene->selectedConnector(), made.id);

        // Labels are measured again when the application font changes (theme
        // switch): the box always fits the font it is drawn with.
        QVERIFY(m_controller->run(ops::setConnectorStyle(*m_doc, made.id, ConnectorArrows::Forward,
                                                         DefaultConnectorColor, u"inspired by the same light"_s),
                                  u"Style"_s));
        QGraphicsItem *label = nullptr;
        for (QGraphicsItem *child : m_scene->connectorItem(made.id)->childItems())
            if (child->type() == ConnectorItem::LabelType)
                label = child;
        QVERIFY(label && label->isVisible());
        const QRectF before = label->boundingRect();
        const QFont original = QApplication::font();
        // Word spacing changes the measured width whatever font the platform
        // resolves (offscreen test runs may fall back to one font for every
        // family name, so a family switch proves nothing).
        QFont spaced = original;
        spaced.setWordSpacing(10.0);
        QApplication::setFont(spaced);
        QVERIFY2(qAbs(label->boundingRect().width() - before.width()) > 0.5,
                 "the label was not measured again after the font change");
        QApplication::setFont(original);
        QVERIFY(qAbs(label->boundingRect().width() - before.width()) <= 0.5);

        // Group mode: connections are not selectable.
        QTest::mouseDClick(vp, Qt::LeftButton, Qt::NoModifier, member.toPoint());
        QCOMPARE(m_scene->activeGroup(), a);
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView(m_scene->connectorItem(made.id)->line().pointAt(0.5)).toPoint());
        QVERIFY(m_scene->selectedConnector().isNull());
    }

    // The frame follows a member moved inside the group.
    void groupFrameFollowsItsMembers()
    {
        const OpResult grouped = ops::group(*m_doc, {m_ids[0], m_ids[1]}, {});
        QVERIFY(m_controller->run(grouped, u"Group"_s));
        const Id g = grouped.created.first();
        QWidget *vp = m_view->viewport();
        QTest::mouseDClick(vp, Qt::LeftButton, Qt::NoModifier, toView({50, 50}).toPoint());
        QCOMPARE(m_scene->activeGroup(), g);
        QTest::mouseClick(vp, Qt::LeftButton, Qt::NoModifier, toView({350, 50}).toPoint());
        drag(vp, toView({350, 50}), toView({350, 50}) + QPointF(0, 120));
        const QRectF member = m_doc->worldBounds(m_ids[1]);
        QVERIFY(member.top() > 50);
        QVERIFY(m_scene->groupItem(g)->sceneBoundingRect().contains(member));
        QCOMPARE(m_scene->groupItem(g)->sceneBoundingRect(), m_doc->extentBounds(g));
    }

    void cropDragAndCommit()
    {
        m_scene->selectIds({m_ids[0]});
        m_view->beginCrop();
        QVERIFY(m_view->isCropping());
        drag(m_view->viewport(), toView({100, 50}), toView({60, 50})); // right edge to x=60
        QTest::keyClick(m_view.get(), Qt::Key_Return);
        QVERIFY(!m_view->isCropping());
        QCOMPARE(stack()->count(), 1);
        const QRectF crop = m_doc->image(m_ids[0])->crop;
        QVERIFY2(std::abs(crop.width() - 0.6) < 0.02, qPrintable(QString::number(crop.width())));
        QCOMPARE(m_doc->worldBounds(m_ids[0]).left(), 0.0); // the visible part stays in place

        m_view->beginCrop();
        drag(m_view->viewport(), toView({0, 50}), toView({30, 50}));
        QTest::keyClick(m_view.get(), Qt::Key_Escape); // cancel
        QCOMPARE(m_doc->image(m_ids[0])->crop, crop);
        QCOMPARE(stack()->count(), 1);
    }

    void textEditingHasShortcutPriority()
    {
        // A window-level shortcut that must not fire while editing.
        QAction fit(u"Fit"_s, m_view.get());
        fit.setShortcut(QKeySequence(Qt::Key_F));
        m_view->addAction(&fit);
        int fired = 0;
        connect(&fit, &QAction::triggered, this, [&fired] { ++fired; });
        m_view->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(m_view.get()));
        QTest::keyClick(m_view.get(), Qt::Key_F);
        QCOMPARE(fired, 1);

        const OpResult created = ops::createNote(*m_doc, {600, 600}, u"abc"_s);
        QVERIFY(m_controller->run(created, u"Note"_s));
        const Id note = created.created.first();
        const int commands = stack()->count();
        m_view->editNote(note);
        QVERIFY(m_view->isTextEditing());
        QTest::keyClicks(m_view.get(), u"f"_s);
        QCOMPARE(fired, 1); // went to the editor, not the shortcut
        QTest::keyClick(m_view.get(), Qt::Key_Z, Qt::ControlModifier); // undoes typing in the editor
        QCOMPARE(stack()->count(), commands);
        QTest::keyClicks(m_view.get(), u"de"_s);
        QTest::keyClick(m_view.get(), Qt::Key_Escape);
        QVERIFY(!m_view->isTextEditing());
        QCOMPARE(m_doc->note(note)->text, u"abcde"_s);
        QCOMPARE(stack()->count(), commands + 1); // the whole session is one step
    }

    void newNoteCommitsOnceAndEmptyIsDiscarded()
    {
        const int before = stack()->count();
        m_view->beginNewNote({500, 500});
        QTest::keyClick(m_view.get(), Qt::Key_Escape); // empty: discarded
        QCOMPARE(m_doc->notes().size(), 0);
        QCOMPARE(stack()->count(), before);

        m_view->beginNewNote({500, 500});
        QTest::keyClicks(m_view.get(), u"Rim light"_s);
        QTest::keyClick(m_view.get(), Qt::Key_Escape);
        QCOMPARE(m_doc->notes().size(), 1);
        QCOMPARE(m_doc->notes().begin()->text, u"Rim light"_s);
        QCOMPARE(stack()->count(), before + 1);
        QCOMPARE(m_scene->selectedIds().size(), 1);
    }

    void undoWhileEditingIsSafe()
    {
        const OpResult created = ops::createNote(*m_doc, {600, 600}, u"x"_s);
        QVERIFY(m_controller->run(created, u"Note"_s));
        m_view->editNote(created.created.first());
        stack()->undo(); // removes the note being edited
        QVERIFY(!m_view->isTextEditing());
        QTest::keyClick(m_view.get(), Qt::Key_Escape); // no crash, no dangling editor
        QCOMPARE(m_doc->notes().size(), 0);
    }

    void dropEmitsScenePosition()
    {
        QSignalSpy dropped(m_view.get(), &BoardView::dropReceived);
        QMimeData mime;
        mime.setUrls({QUrl::fromLocalFile(u"/tmp/x.png"_s)});
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
        const QPointF pos(100, 100);
#else
        const QPoint pos(100, 100); // QDragEnterEvent takes QPointF from Qt 6.12
#endif
        QDragEnterEvent enter(pos, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(m_view->viewport(), &enter);
        QDropEvent drop(pos, Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(m_view->viewport(), &drop);
        QCOMPARE(dropped.size(), 1);
    }
};

GLACIER_TEST_WIDGETS_MAIN(TestBoardView)
#include "tst_boardview.moc"
