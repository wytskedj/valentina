/************************************************************************
 **
 **  @file   vlayoutdetail.h
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   2 1, 2015
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2013-2015 Valentina project
 **  <https://gitlab.com/smart-pattern/valentina> All Rights Reserved.
 **
 **  Valentina is free software: you can redistribute it and/or modify
 **  it under the terms of the GNU General Public License as published by
 **  the Free Software Foundation, either version 3 of the License, or
 **  (at your option) any later version.
 **
 **  Valentina is distributed in the hope that it will be useful,
 **  but WITHOUT ANY WARRANTY; without even the implied warranty of
 **  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 **  GNU General Public License for more details.
 **
 **  You should have received a copy of the GNU General Public License
 **  along with Valentina.  If not, see <http://www.gnu.org/licenses/>.
 **
 *************************************************************************/

#ifndef VLAYOUTDETAIL_H
#define VLAYOUTDETAIL_H

#include <QCoreApplication>
#include <QColor>
#include <QDate>
#include <QLineF>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QSharedDataPointer>
#include <QString>
#include <QTypeInfo>
#include <QVector>
#include <QtGlobal>

#include "../vmisc/typedef.h"
#include "../vgeometry/vgeometrydef.h"
#include "../vwidgets/vpiecegrainline.h"
#include "qpainterpath.h"
#include "vabstractpiece.h"

#include <optional>
using EdgeIndex = std::optional<int>;

class VLayoutPieceData;
class VLayoutPiecePath;
class QGraphicsItem;
class QGraphicsPathItem;
class QPainter;
class VTextManager;
class VPiece;
class VPieceLabelData;
class VAbstractPattern;
class VPatternLabelData;
class VLayoutPoint;
class VLayoutGradedLegend;
class VFoldLine;

QT_WARNING_PUSH
QT_WARNING_DISABLE_GCC("-Wsuggest-final-types")
QT_WARNING_DISABLE_GCC("-Wsuggest-final-methods")

/**
 * @brief The VLayoutPieceParts struct carries the geometry of one layout detail that was already worked out
 * somewhere else: a piece at another graded size, whose seam line and seam allowance a helper process
 * computed with its own measurements. Nothing here is a formula, so nothing is evaluated while the layout
 * runs.
 */
/**
 * @brief The VLayoutGradedContour struct is one graded size of a piece as the sheet draws it: the lines of that
 * size, in the piece's own coordinates, together with the stroke style that tells it apart from the others. A size
 * is a stroke, not a detail, so a pattern piece stays one detail on the sheet however many sizes it carries.
 */
struct VLayoutGradedContour
{
    QString size{};
    /**
     * @brief ownAnchor the point this size is lined up on, as the pattern's own size has it.
     * @brief sizeAnchor the same point of this size, as this size's own measurements put it.
     *
     * The lines below are stored exactly as the helper wrote them, in that size's own frame. The move that puts
     * the size on top of the piece is the difference between the two anchors, and GradedContourPath() applies it
     * once. That is what keeps a size pinned to the anchor point: nothing else may add a move of its own, and a
     * consumer that did would show the size offset from the piece it belongs to.
     */
    QPointF ownAnchor{};
    QPointF sizeAnchor{};
    QVector<VLayoutPoint> contour{};
    QVector<VLayoutPoint> allowance{};
    QVector<VLayoutPassmark> passmarks{};
    QLineF grainline{};
    QLineF foldline{};
    Qt::PenStyle penStyle{Qt::DashLine};

    /** @brief AnchorShift the move that takes the size from its own frame to the piece's own size. */
    auto AnchorShift() const -> QPointF { return ownAnchor - sizeAnchor; }
};

auto operator<<(QDataStream &dataStream, const VLayoutGradedContour &contour) -> QDataStream &;
auto operator>>(QDataStream &dataStream, VLayoutGradedContour &contour) -> QDataStream &;

struct VLayoutPieceParts
{
    QString name{};
    QUuid uuid{};
    vidtype id{NULL_ID};
    QString gradationId{};
    qreal saWidth{0};
    quint16 quantity{1};
    uint priority{0};
    bool seamAllowance{true};
    bool seamAllowanceBuiltIn{false};
    bool hideMainPath{false};
    bool forbidFlipping{false};
    bool forceFlipping{false};
    bool symmetricalCopy{false};
    bool followGrainline{false};
    bool sewLineOnDrawing{false};
    QVector<VLayoutPoint> contour{};
    QVector<VLayoutPoint> allowance{};
    QVector<VLayoutPassmark> passmarks{};
    std::optional<VPieceGrainline> grainline{};
    FoldLineType foldLineType{FoldLineType::None};
    // The other sizes this piece carries, the pattern's own size excluded: it is the contour above.
    QString ownSize{};
    QVector<VLayoutGradedContour> gradedContours{};
};

class VLayoutPiece : public VAbstractPiece
{
    Q_DECLARE_TR_FUNCTIONS(VLayoutPiece) // NOLINT

public:
    VLayoutPiece();
    VLayoutPiece(const VLayoutPiece &detail);

    ~VLayoutPiece() override;

    auto operator=(const VLayoutPiece &detail) -> VLayoutPiece &;

    VLayoutPiece(VLayoutPiece &&detail) noexcept;
    auto operator=(VLayoutPiece &&detail) noexcept -> VLayoutPiece &;

    static auto Create(const VPiece &piece, vidtype id, const VContainer *pattern, bool buffer = false) -> VLayoutPiece;

    /**
     * @brief CreateFromParts builds a layout detail out of paths that are already computed. It evaluates no
     * formula and reads no container, so it is safe to call before the layout threads start.
     */
    static auto CreateFromParts(const VLayoutPieceParts &parts) -> VLayoutPiece;
    static auto ConvertPassmarks(const VPiece &piece, const VContainer *pattern) -> QVector<VLayoutPassmark>;

    auto GetUniqueID() const -> QString override;

    auto GetMappedContourPoints() const -> QVector<VLayoutPoint>;
    auto GetMappedFullContourPoints(bool togetherWithNotches = false,
                                    bool drawMode = false,
                                    bool layoutAllowance = false) const -> QVector<VLayoutPoint>;
    auto GetFullContourPoints(bool togetherWithNotches = false,
                              bool drawMode = false,
                              bool layoutAllowance = false) const -> QVector<VLayoutPoint>;
    auto GetContourPoints() const -> QVector<VLayoutPoint>;
    void SetContourPoints(const QVector<VLayoutPoint> &points, bool hideMainPath = false);

    auto GetMappedSeamAllowancePoints() const -> QVector<VLayoutPoint>;
    auto GetMappedFullSeamAllowancePoints(bool togetherWithNotches = false,
                                          bool drawMode = false,
                                          bool layoutAllowance = false) const -> QVector<VLayoutPoint>;
    auto GetFullSeamAllowancePoints(bool togetherWithNotches = false,
                                    bool drawMode = false,
                                    bool layoutAllowance = false) const -> QVector<VLayoutPoint>;
    auto GetSeamAllowancePoints() const -> QVector<VLayoutPoint>;
    void SetSeamAllowancePoints(const QVector<VLayoutPoint> &points, bool seamAllowance = true,
                                bool seamAllowanceBuiltIn = false);

    auto GetMappedLayoutAllowancePoints() const -> QVector<QPointF>;
    auto GetLayoutAllowancePoints() const -> QVector<QPointF>;
    void SetLayoutAllowancePoints(bool togetherWithNotches);

    auto GetMappedExternalContourPoints() const -> QVector<VLayoutPoint>;
    auto GetExternalContourPoints() const -> QVector<VLayoutPoint>;

    auto GetMappedPassmarks() const -> QVector<VLayoutPassmark>;
    auto GetPassmarks() const -> QVector<VLayoutPassmark>;
    void SetPassmarks(const QVector<VLayoutPassmark> &passmarks);

    auto GetGradedContours() const -> QVector<VLayoutGradedContour>;
    auto GetGradedOwnSize() const -> QString;
    void SetGradedContours(const QVector<VLayoutGradedContour> &contours, const QString &ownSize);
    void TranslateGradedContours(const QTransform &matrix);

    auto GradedContourPath(const VLayoutGradedContour &contour, bool mapped) const -> QPainterPath;
    auto GradedContoursPath(bool mapped) const -> QPainterPath;

    /**
     * @brief GradedContourPen the stroke one graded size is drawn with: its own style, a width in layout units and
     * never a cosmetic pen. That is what tells the sizes apart on the sheet and in Puzzle's manual layout both.
     */
    static auto GradedContourPen(const VLayoutGradedContour &contour, qreal penWidth,
                                 const QColor &color = QColor(Qt::black)) -> QPen;

    /**
     * @brief PaintGradedContours draws every other size of this piece as extra lines of the same piece, each with
     * its own dash. The paths are mapped, so the caller paints in the piece's own coordinate system. A null mirror
     * line draws nothing extra; a mirror line that is not null draws every size twice, as the full piece is drawn.
     */
    void PaintGradedContours(QPainter *painter, qreal penWidth, const QColor &color = QColor(Qt::black),
                             const QLineF &mirrorLine = QLineF()) const;

    auto GetPlaceLabels() const -> QVector<VLayoutPlaceLabel>;
    void SetPlaceLabels(const QVector<VLayoutPlaceLabel> &labels);

    auto MappedInternalPathsForCut(bool cut) const -> QVector<VLayoutPiecePath>;
    auto GetInternalPaths() const -> QVector<VLayoutPiecePath>;
    void SetInternalPaths(const QVector<VLayoutPiecePath> &internalPaths);

    auto GetPieceText() const -> QStringList;
    void SetPieceText(const VAbstractPattern *pDoc,
                      const QString &qsName,
                      const VPieceLabelData &data,
                      const QFont &font,
                      const QString &SVGFontFamily,
                      const VContainer *pattern,
                      int pieceMaterial);

    auto GetPatternText() const -> QStringList;
    void SetPatternInfo(const VAbstractPattern *pDoc, const VPatternLabelData &geom, const QFont &font,
                        const QString &SVGFontFamily, const VContainer *pattern);

    void SetGrainline(const VGrainlineData &geom, const VContainer *pattern);
    auto GetGrainline() const -> VPieceGrainline;
    auto GetGrainline() -> VPieceGrainline &;
    auto GetMappedGrainlineShape() const -> GrainlineShape;
    auto GetGrainlineShape() const -> GrainlineShape;
    auto GetMappedGrainlineMainLine() const -> QLineF;
    auto GetGrainlineMainLine() const -> QLineF;
    auto IsGrainlineEnabled() const -> bool;
    auto IsGrainlineVisible() const -> bool;

    auto GetMatrix() const -> QTransform;
    void SetMatrix(const QTransform &matrix);

    auto GetLayoutWidth() const -> qreal;
    void SetLayoutWidth(qreal value);

    auto GetQuantity() const -> quint16;
    void SetQuantity(quint16 value);

    auto GetId() const -> vidtype;
    void SetId(vidtype id);

    auto IsVerticallyFlipped() const -> bool;
    void SetVerticallyFlipped(bool value);

    auto IsHorizontallyFlipped() const -> bool;
    void SetHorizontallyFlipped(bool value);

    void SetGradationId(const QString &id);
    auto GetGradationId() const -> QString;

    auto GetXScale() const -> qreal;
    void SetXScale(qreal xs);

    auto GetYScale() const -> qreal;
    void SetYScale(qreal ys);

    auto GetPieceLabelRect() const -> QVector<QPointF>;
    void SetPieceLabelRect(const QVector<QPointF> &rect);

    auto GetPieceLabelData() const -> VTextManager;
    void SetPieceLabelData(const VTextManager &data);

    auto GetPatternLabelRect() const -> QVector<QPointF>;
    void SetPatternLabelRect(const QVector<QPointF> &rect);

    auto GetPatternLabelData() const -> VTextManager;
    void SetPatternLabelData(const VTextManager &data);

    auto GetMappedCorrectedMirrorLine(bool togetherWithNotches = false) const -> QLineF;
    auto GetCorrectedMirrorLine(bool togetherWithNotches = false) const -> QLineF;

    auto GetMappedSeamMirrorLine() const -> QLineF;
    auto GetSeamMirrorLine() const -> QLineF;
    void SetSeamMirrorLine(const QLineF &line);

    auto GetMappedSeamAllowanceMirrorLine() const -> QLineF;
    auto GetSeamAllowanceMirrorLine() const -> QLineF;
    void SetSeamAllowanceMirrorLine(const QLineF &line);

    auto GetFoldLineHeight() const -> qreal;
    void SetFoldLineHeight(qreal height);

    auto GetFoldLineWidth() const -> qreal;
    void SetFoldLineWidth(qreal width);

    auto GetFoldLineCenterPosition() const -> qreal;
    void SetFoldLineCenterPosition(qreal center);

    auto GetFoldLineOutlineFont() const -> QFont;
    void SetFoldLineOutlineFont(const QFont &font);

    auto GetFoldLineSVGFontFamily() const -> QString;
    void SetFoldLineSVGFontFamily(const QString &font);

    void Translate(const QPointF &p);
    void Translate(qreal dx, qreal dy);
    void Scale(qreal sx, qreal sy);
    void Rotate(const QPointF &originPoint, qreal degrees);
    void Mirror(const QLineF &edge);
    void Mirror();

    auto DetailEdgesCount() const -> vsizetype;
    auto LayoutEdgesCount() const -> vsizetype;

    auto LayoutEdge(int i) const -> QLineF;
    auto LayoutEdgeByPoint(const QPointF &p1) const -> EdgeIndex;

    auto MappedDetailBoundingRect() const -> QRectF;
    auto DetailBoundingRect() const -> QRectF;
    auto MappedLayoutBoundingRect() const -> QRectF;
    auto Diagonal() const -> qreal;

    auto FoldLine() const -> VFoldLine;

    static auto BoundingRect(QVector<QPointF> points) -> QRectF;

    static auto GrainlinePath(const GrainlineShape &shape) -> QPainterPath;

    auto isNull() const -> bool;
    auto Square() const -> qint64;

    auto MappedContourPath(bool togetherWithNotches, bool showLayoutAllowance) const -> QPainterPath;
    auto ContourPath(bool togetherWithNotches, bool showLayoutAllowance) const -> QPainterPath;
    auto MappedLayoutAllowancePath() const -> QPainterPath;

    void DrawMiniature(QPainter &painter, bool togetherWithNotches) const;

    Q_REQUIRED_RESULT auto GetItem(bool textAsPaths, bool togetherWithNotches, bool showLayoutAllowance) const
        -> QGraphicsItem *;

    auto IsLayoutAllowanceValid(bool togetherWithNotches) const -> bool;

    auto BiggestEdge() const -> qreal;

    friend auto operator<<(QDataStream &dataStream, const VLayoutPiece &piece) -> QDataStream &;
    friend auto operator>>(QDataStream &dataStream, VLayoutPiece &piece) -> QDataStream &;

    auto MapPlaceLabelShape(PlaceLabelImg shape) const -> PlaceLabelImg;

    static auto MapPassmark(VLayoutPassmark passmark, const QTransform &matrix, bool mirror) -> VLayoutPassmark;

    auto LineMatrix(const QPointF &topLeft, qreal angle, const QPointF &linePos, qreal maxLineWidth) const
        -> QTransform;

    void SetGrainline(const VPieceGrainline &grainline);

    /**
     * @brief CreateLabelLogoItem builds the picture a piece label carries above the first line of its text. It
     * returns nullptr when the picture does not fit: a label box narrower than the picture, no room above the first
     * line, or a picture that would leave the piece. A layout, a sheet and Puzzle all use it, so the label looks the
     * same in each.
     */
    Q_REQUIRED_RESULT auto CreateLabelLogoItem(QGraphicsItem *parent, const QVector<QPointF> &labelShape,
                                               const VTextManager &tm) const -> QGraphicsItem *;

private:
    QSharedDataPointer<VLayoutPieceData> d;

    auto DetailPath() const -> QVector<VLayoutPoint>;

    Q_REQUIRED_RESULT auto GetMainItem(bool togetherWithNotches, bool showLayoutAllowance) const -> QGraphicsPathItem *;
    Q_REQUIRED_RESULT auto GetExternalContourPathItem() const -> QGraphicsPathItem *;

    void LabelStringsSVGFont(QGraphicsItem *parent, const QVector<QPointF> &labelShape, const VTextManager &tm,
                             bool textAsPaths) const;
    void LabelStringsOutlineFont(QGraphicsItem *parent, const QVector<QPointF> &labelShape, const VTextManager &tm,
                                 bool textAsPaths) const;

    void CreateLabelStrings(QGraphicsItem *parent, const QVector<QPointF> &labelShape, const VTextManager &tm,
                            bool textAsPaths) const;
    void CreateGrainlineItem(QGraphicsItem *parent) const;
    void CreateFoldLineItem(QGraphicsItem *parent, bool textAsPaths) const;
    void CreateGradedContoursItems(QGraphicsItem *parent) const;

    template <class T> auto Map(QVector<T> points) const -> QVector<T>;
    auto Map(const GrainlineShape &shape) const -> GrainlineShape;

    auto Edge(const QVector<QPointF> &path, int i) const -> QLineF;
    auto EdgeByPoint(const QVector<QPointF> &path, const QPointF &p1) const -> EdgeIndex;

    auto CorrectSeamAllowanceMirrorLine() const -> QLineF;
};

QT_WARNING_POP

Q_DECLARE_TYPEINFO(VLayoutPiece, Q_MOVABLE_TYPE); // NOLINT

#endif // VLAYOUTDETAIL_H
