#pragma once

#include "glacier/core/Affine2D.h"
#include "glacier/core/GroupFrame.h"
#include "glacier/core/Id.h"
#include "glacier/core/Limits.h"

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QRectF>
#include <QSize>
#include <QSizeF>
#include <QString>

#include <optional>

namespace glacier {

// An image asset referenced by board items, identified by the SHA-256 of its
// bytes (lowercase hex) and deduplicated by it. Assets are immutable: link
// repair and embedding replace the record (spec §4).
//
// Embedded assets are saved inside the board. Linked assets (spec §4, "Import
// as Link") are saved as a path; `sha256` is the digest at the last accepted
// load. In memory `linkPath` is always absolute and normalized (see
// link_paths); the serializer writes it relative to the board where possible.
struct Asset
{
    Id id;
    QByteArray sha256;   // 64 lowercase hex characters
    QString mediaType;   // e.g. "image/png"
    QSize orientedSize;  // pixel size after EXIF orientation (SVG: intrinsic size)
    qint64 byteLength = 0;
    bool linked = false;
    QString linkPath;    // absolute; empty for embedded assets

    friend bool operator==(const Asset &, const Asset &) = default;
};

// An image placed on the board. `displaySize` is the natural (oriented) size;
// all resizing, rotation and flipping is in `transform`, which maps the
// item-local frame (0,0)-(displaySize) to the parent: the board for top-level
// items, the group's local frame for group children.
struct ImageItemData
{
    Id id;
    Id assetId;
    Affine2D transform;
    QSizeF displaySize;
    QRectF crop{0.0, 0.0, 1.0, 1.0}; // normalized, image-local
    double z = 0.0;
    bool locked = false;
    Id groupId; // null: top level

    // Visible (cropped) rectangle in item-local coordinates.
    QRectF localBounds() const
    {
        return QRectF(crop.x() * displaySize.width(), crop.y() * displaySize.height(),
                      crop.width() * displaySize.width(), crop.height() * displaySize.height());
    }

    friend bool operator==(const ImageItemData &, const ImageItemData &) = default;
};

// A plain-text note. `width` is the wrap width; `height` is computed from the
// text layout by the editing layer and stored.
struct NoteData
{
    Id id;
    QString text;
    double width = 240.0;
    double height = 64.0;
    double fontSize = 16.0;
    quint32 textColor = 0xFF1E1E1Eu;       // ARGB
    quint32 backgroundColor = 0xFFFFF1B0u; // ARGB
    Affine2D transform;
    double z = 0.0;
    bool locked = false;
    Id groupId;

    QRectF localBounds() const { return QRectF(0.0, 0.0, width, height); }

    friend bool operator==(const NoteData &, const NoteData &) = default;
};

// A flat group (spec §3): ordered children (images and notes) whose
// transforms are relative to the group's transform. Groups cannot nest.
struct GroupData
{
    Id id;
    QString name;
    Affine2D transform;
    QList<Id> children;
    double z = 0.0;
    bool locked = false;
    GroupFrame frame; // colored border, background, optional title

    friend bool operator==(const GroupData &, const GroupData &) = default;
};

// Light gray: the default connection color (ARGB), readable on the dark board.
inline constexpr quint32 DefaultConnectorColor = 0xFFD0D4DAu;

// Arrowheads of a connection: none, at `to` only, or at both ends.
enum class ConnectorArrows { None, Forward, Both };

// A straight connection between two groups (spec §3), drawn from frame border
// to frame border, with an optional label at its middle. Endpoints are group
// IDs; a group cannot be removed while a connection references it.
struct ConnectorData
{
    Id id;
    Id from;
    Id to;
    ConnectorArrows arrows = ConnectorArrows::Forward;
    quint32 color = DefaultConnectorColor; // ARGB; drawn opaque
    QString label;                         // optional, may contain line breaks

    friend bool operator==(const ConnectorData &, const ConnectorData &) = default;
};

// Board-wide view preferences persisted with the board (spec §3).
struct ViewSettings
{
    quint32 backgroundColor = 0xFF3A3D41u; // ARGB, neutral default
    bool grayscale = false;

    friend bool operator==(const ViewSettings &, const ViewSettings &) = default;
};

// Board metadata (spec §5). Not part of the undo history, except `title`,
// which DocumentChange carries so renaming the board is undoable.
struct BoardMetadata
{
    Id documentId;       // stable across saves; new for every new board
    QString title;       // defaults to the file base name at first save
    QDateTime created;   // UTC
    QDateTime modified;  // UTC, set by each save

    friend bool operator==(const BoardMetadata &, const BoardMetadata &) = default;
};

// A set of entity records, used for inserts, updates, snapshots and the
// clipboard. Lists are in no particular order unless stated.
struct Snapshot
{
    QList<Asset> assets;
    QList<ImageItemData> images;
    QList<NoteData> notes;
    QList<GroupData> groups;
    QList<ConnectorData> connectors;

    bool isEmpty() const
    {
        return assets.isEmpty() && images.isEmpty() && notes.isEmpty() && groups.isEmpty() && connectors.isEmpty();
    }
    friend bool operator==(const Snapshot &, const Snapshot &) = default;
};

// One atomic document mutation: removals, then insertions, then updates
// (replacements of existing records by ID), then the view settings.
struct DocumentChange
{
    QList<Id> remove;
    Snapshot insert;
    Snapshot update; // assets are immutable and cannot be updated
    std::optional<ViewSettings> view;
    std::optional<QString> title;

    bool isEmpty() const { return remove.isEmpty() && insert.isEmpty() && update.isEmpty() && !view && !title; }
};

// What a successful apply() changed, for presentation layers.
struct DocumentDelta
{
    QList<Id> removed;
    QList<Id> inserted;
    QList<Id> updated;
    bool viewChanged = false;
    bool titleChanged = false;
};

// Input for BoardDocument::addImages.
struct NewImage
{
    QByteArray sha256;
    QString mediaType;
    QSize orientedSize;
    qint64 byteLength = 0;
    QPointF position;     // top-left on the board
    QSizeF displaySize;   // empty: use orientedSize
    // Import as Link: the new asset is linked to this absolute, clean path.
    // Bytes already on the board (same digest) reuse the existing asset.
    bool linked = false;
    QString linkPath;
};

struct AddImagesResult
{
    QList<Id> itemIds;     // in input order
    QList<Id> newAssetIds; // assets created by this call (not previously present)
};

enum class EntityKind { None, Asset, Image, Note, Group, Connector };

// Authoritative board model (spec §6). Independent of graphics items; the only
// source for serialization. All mutations go through apply(), which validates
// the complete resulting state before committing and returns the exact
// inverse change (the basis of undo/redo).
class BoardDocument : public QObject
{
    Q_OBJECT

public:
    static constexpr qsizetype MaxTitleLength = 256;
    static constexpr qsizetype MaxConnectorLabelLength = 500;

    explicit BoardDocument(Limits limits = {}, QObject *parent = nullptr);

    // Metadata of a new board: fresh document ID, empty title, created now.
    const BoardMetadata &metadata() const { return m_metadata; }
    // Replaces the metadata (loading, recovery, saving). Not undoable and does
    // not change the revision; the title is validated like apply() does.
    bool setMetadata(const BoardMetadata &metadata, QString *error = nullptr);
    QString title() const { return m_metadata.title; }

    // Changes when the document is replaced; tags asynchronous results.
    Id documentToken() const { return m_token; }
    // Incremented by every committed change.
    quint64 revision() const { return m_revision; }
    bool isDirty() const { return m_revision != m_cleanRevision; }
    void markClean() { m_cleanRevision = m_revision; }
    const Limits &limits() const { return m_limits; }

    // Applies a change atomically. On success returns the inverse change
    // (applying it restores the previous state exactly); on failure nothing
    // changes and std::nullopt is returned.
    std::optional<DocumentChange> apply(const DocumentChange &change, QString *error = nullptr);

    // Convenience: builds and applies the change for an import batch.
    std::optional<AddImagesResult> addImages(const QList<NewImage> &images, QString *error = nullptr);
    // Builds (without applying) the change for an import batch.
    std::optional<DocumentChange> addImagesChange(const QList<NewImage> &images, AddImagesResult *result = nullptr,
                                                  QString *error = nullptr) const;
    bool removeItems(const QList<Id> &ids, QString *error = nullptr);
    bool removeAssets(const QList<Id> &assetIds, QString *error = nullptr);

    EntityKind kind(const Id &id) const;
    const Asset *asset(const Id &id) const;
    const Asset *assetByDigest(const QByteArray &sha256) const;
    const ImageItemData *item(const Id &id) const { return image(id); }
    const ImageItemData *image(const Id &id) const;
    const NoteData *note(const Id &id) const;
    const GroupData *group(const Id &id) const;
    const ConnectorData *connector(const Id &id) const;
    const ViewSettings &view() const { return m_view; }

    const QHash<Id, Asset> &assets() const { return m_assets; }
    const QHash<Id, ImageItemData> &images() const { return m_images; }
    const QHash<Id, NoteData> &notes() const { return m_notes; }
    const QHash<Id, GroupData> &groups() const { return m_groups; }
    const QHash<Id, ConnectorData> &connectors() const { return m_connectors; }
    // Connections that start or end at the group, sorted by ID.
    QList<Id> connectorsOf(const Id &groupId) const;

    // Group of an image or note (null if top level or not a child).
    Id groupOf(const Id &id) const;
    // Top-level entities (ungrouped images and notes, groups), back to front.
    QList<Id> topLevelIdsByZ() const;
    // Image IDs in paint order (back to front), including group children.
    QList<Id> itemIdsByZ() const;
    qsizetype itemCount() const { return m_images.size() + m_notes.size(); }
    qsizetype assetCount() const { return m_assets.size(); }
    double maxTopLevelZ() const;

    // Board transform of an image, note or group (group children include the
    // group transform), and the axis-aligned board bounds of what is visible.
    Affine2D worldTransform(const Id &id) const;
    QRectF worldBounds(const Id &id) const;
    // Bounds of a group's children in group-local coordinates; null if empty.
    QRectF groupContentLocalBounds(const Id &groupId) const;
    // What the entity occupies on the board: worldBounds, plus the frame for
    // groups with a visible frame. Layout (arrange, align, fit) uses this;
    // selection handles and transforms use worldBounds.
    QRectF extentBounds(const Id &id) const;
    // Union of all extents; null if empty.
    QRectF boundingRect() const;

    // Records for the given entity IDs (groups include their children) and the
    // assets they reference.
    Snapshot snapshot(const QList<Id> &ids) const;
    // The complete document, sorted by ID (for comparisons in tests).
    Snapshot snapshotAll() const;

    // Full invariant check; returns an empty string when valid.
    QString validate() const;
    // Validates a complete board given as lists, e.g. decoded from a file:
    // IDs must be unique across all lists, then every document invariant holds.
    // Returns an empty string when valid.
    static QString validateSnapshot(const Snapshot &snapshot, const ViewSettings &view, const Limits &limits);

    static bool isValidDigest(const QByteArray &sha256);
    // Empty when `title` is a valid board title (length, no control characters).
    static QString validateTitle(const QString &title);
    static bool isSupportedMediaType(const QString &mediaType);

signals:
    void changed(const glacier::DocumentDelta &delta);
    void metadataChanged();
    void revisionChanged(quint64 revision);

private:
    struct State
    {
        QHash<Id, Asset> assets;
        QHash<Id, ImageItemData> images;
        QHash<Id, NoteData> notes;
        QHash<Id, GroupData> groups;
        QHash<Id, ConnectorData> connectors;
        ViewSettings view;
    };
    static QString validateState(const State &state, const Limits &limits);

    Limits m_limits;
    BoardMetadata m_metadata;
    Id m_token;
    quint64 m_revision = 0;
    quint64 m_cleanRevision = 0;
    QHash<Id, Asset> m_assets;
    QHash<QByteArray, Id> m_assetsByDigest;
    QHash<Id, ImageItemData> m_images;
    QHash<Id, NoteData> m_notes;
    QHash<Id, GroupData> m_groups;
    QHash<Id, ConnectorData> m_connectors;
    ViewSettings m_view;
};

} // namespace glacier
