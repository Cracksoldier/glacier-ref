#pragma once

#include "glacier/canvas/BoardItems.h"
#include "glacier/canvas/ConnectorItem.h"
#include "glacier/core/BoardDocument.h"
#include "glacier/core/Id.h"

#include <QGraphicsScene>
#include <QHash>
#include <QMultiHash>
#include <QPointer>

namespace glacier::canvas {

class ImageCache;

// Presents a BoardDocument (spec §6): mirrors every DocumentDelta into graphics
// items, updating existing items in place so selection survives edits and
// undo. Group children are child items of their GroupItem.
//
// Selection units are top-level entities; in group-edit mode (enterGroup) the
// children of the active group are selectable instead.
class BoardScene : public QGraphicsScene
{
    Q_OBJECT

public:
    BoardScene(BoardDocument *document, ImageCache *cache, QObject *parent = nullptr);

    BoardDocument *document() const { return m_document; }
    BoardItem *itemFor(const Id &id) const { return m_items.value(id); }
    ImageItem *imageItem(const Id &id) const;
    NoteItem *noteItem(const Id &id) const;
    GroupItem *groupItem(const Id &id) const;

    QList<Id> selectedIds() const;
    // Replaces the selection; selectionChanged is emitted once.
    void selectIds(const QList<Id> &ids);
    void selectAllSelectable();
    QRectF selectionBounds() const;
    QRectF contentBounds() const;

    // Group-edit mode.
    void enterGroup(const Id &groupId);
    void leaveGroup();
    Id activeGroup() const { return m_activeGroup; }

    bool grayscale() const { return m_grayscale; }

    // Shows images of an asset as labelled placeholders (missing or changed
    // linked files); an empty label shows the picture again. Kept per asset
    // ID, so undo/redo of link repairs shows the right state.
    void setAssetPlaceholder(const Id &assetId, const QString &label);
    QString assetPlaceholder(const Id &assetId) const { return m_placeholders.value(assetId); }

    // Connections between groups (spec §3). They have their own selection:
    // at most one connection, never together with items. Selecting one
    // clears the item selection and vice versa; selectionChanged is emitted.
    ConnectorItem *connectorItem(const Id &id) const { return m_connectors.value(id); }
    QList<ConnectorItem *> connectorItems() const { return m_connectors.values(); }
    Id selectedConnector() const { return m_selectedConnector; }
    void selectConnector(const Id &id);
    // Called by GroupItem when its transform or frame changed (also during
    // drag previews): its connections follow.
    void groupGeometryChanged(const Id &groupId);
    // A group's visible outline in scene coordinates (frame, or content).
    QPolygonF groupOutline(const Id &groupId) const;

    // Backward-compatible name used by M1 code and tests.
    QList<Id> selectedItemIds() const { return selectedIds(); }

signals:
    void viewSettingsChanged();
    void activeGroupChanged(const glacier::Id &groupId);

protected:
    bool event(QEvent *event) override;

private:
    void applyDelta(const DocumentDelta &delta);
    void refreshEntity(const Id &id);
    void refreshGroup(const Id &id);
    void refreshConnector(const Id &id);
    void updateConnectorEndpoints(ConnectorItem *item);
    void removeEntity(const Id &id);
    void applySelectability();
    void applyViewSettings();
    void onLevelReady(const QByteArray &sha256);

    QPointer<BoardDocument> m_document;
    QPointer<ImageCache> m_cache;
    QHash<Id, BoardItem *> m_items; // owned by the scene (or by a parent item)
    QMultiHash<QByteArray, ImageItem *> m_imagesByDigest;
    QHash<Id, ConnectorItem *> m_connectors; // owned by the scene
    Id m_selectedConnector;
    Id m_activeGroup;
    bool m_grayscale = false;
    QHash<Id, QString> m_placeholders; // asset ID -> label
};

} // namespace glacier::canvas
