/************************************************************************
 **
 **  @file   tst_vabstractpattern.cpp
 **  @author Paco Arjonilla <pacoarjonilla(at)yahoo.es>
 **  @date   15 7, 2026
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2026 Valentina project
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

#include "tst_vabstractpattern.h"
#include "../ifc/xml/vabstractpattern.h"
#include "../ifc/xml/vdomdocument.h"
#include "../ifc/xml/vpatternconverter.h"
#include "../ifc/xml/vpatterngraph.h"
#include "../ifc/xml/vvitconverter.h"
#include "../ifc/xml/vsizechartconverter.h"
#include "../vformat/vmeasurements.h"
#include "../vgeometry/varc.h"
#include "../vgeometry/vpointf.h"
#include "../vgeometry/vspline.h"
#include "../vgeometry/vsplinepath.h"
#include "../vgeometry/vsplinepoint.h"
#include "../vmisc/literals.h"
#include "../vmisc/vabstractvalapplication.h"
#include "../vformat/vsizechart.h"
#include "../vpatterndb/calculator.h"
#include "../vpatterndb/variables/vmeasurement.h"
#include "../vpatterndb/vcontainer.h"
#include "../vpatterndb/vpiece.h"
#include "../vpatterndb/vpiecenode.h"
#include "../vtools/tools/drawTools/toolcurve/vtoolspline.h"
#include "../vtools/tools/drawTools/toolpoint/toolsinglepoint/toollinepoint/vtoolendline.h"
#include "../vtools/tools/drawTools/toolcurve/vtoolsplinepath.h"
#include "../vtools/tools/vtoolseamallowance.h"
#include "../vtools/undocommands/renameobject.h"

#include <QElapsedTimer>
#include <QFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QThreadPool>
#include <QTemporaryFile>
#include <QtTest>

#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
#include "../vmisc/compatibility.h"
#endif

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int tokenCount = 20000;
constexpr int referencesPerToken = 20;
constexpr quint32 formulaOwnerId = 1;
constexpr quint32 firstReferenceId = 1000;

//---------------------------------------------------------------------------------------------------------------------
// Minimal concrete document. The dependency-check machinery lives in VAbstractPattern itself.
class TestDoc : public VAbstractPattern
{
public:
    explicit TestDoc(QObject *parent = nullptr)
      : VAbstractPattern(parent)
    {
    }

    void CreateEmptyFile() override {}
    auto GenerateLabel(const LabelType &type, const QString &reservedName = QString()) const -> QString override
    {
        Q_UNUSED(type)
        Q_UNUSED(reservedName)
        return {};
    }
    void UpdateToolData(const quint32 &id, VContainer *data) override
    {
        Q_UNUSED(id)
        Q_UNUSED(data)
    }
    void LiteParseTree(const Document &parse) override { Q_UNUSED(parse) }

    using VAbstractPattern::CancelFormulaDependencyChecks;
};

//---------------------------------------------------------------------------------------------------------------------
auto BuildVariables() -> QHash<QString, QList<quint32>>
{
    QHash<QString, QList<quint32>> variables;
    variables.reserve(tokenCount);
    quint32 referenceId = firstReferenceId;
    for (int i = 0; i < tokenCount; ++i)
    {
        QList<quint32> references;
        references.reserve(referencesPerToken);
        for (int j = 0; j < referencesPerToken; ++j)
        {
            references.append(referenceId++);
        }
        variables.insert(u"v%1"_s.arg(i), references);
    }
    return variables;
}

//---------------------------------------------------------------------------------------------------------------------
auto BuildFormula() -> QString
{
    QStringList terms;
    terms.reserve(tokenCount);
    for (int i = 0; i < tokenCount; ++i)
    {
        terms.append(u"v%1"_s.arg(i));
    }
    return terms.join('+'_L1);
}

//---------------------------------------------------------------------------------------------------------------------
void AddVertices(VPatternGraph *graph)
{
    graph->AddVertex(formulaOwnerId, VNodeType::MODELING_OBJECT, 0);
    const auto lastReferenceId =
        firstReferenceId + static_cast<quint32>(tokenCount) * static_cast<quint32>(referencesPerToken);
    for (quint32 id = firstReferenceId; id < lastReferenceId; ++id)
    {
        graph->AddVertex(id, VNodeType::MODELING_OBJECT, 0);
    }
}

//---------------------------------------------------------------------------------------------------------------------
// Busy-wait until the worker starts adding edges so cancellation happens mid-run.
auto WaitForFirstEdge(const VPatternGraph *graph) -> bool
{
    QElapsedTimer timer;
    timer.start();
    while (graph->EdgeCount() == 0 && timer.elapsed() < 10000)
    {
    }
    return graph->EdgeCount() > 0;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
TST_VAbstractPattern::TST_VAbstractPattern(QObject *parent)
  : QObject(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
// A worker in the middle of a large dependency check must stop early on cancellation instead of
// finishing its full workload.
void TST_VAbstractPattern::CancelStopsRunningWorkers()
{
    TestDoc doc;
    VPatternGraph *graph = doc.PatternGraph();
    QVERIFY(graph != nullptr);

    AddVertices(graph);
    doc.FindFormulaDependencies(BuildFormula(), formulaOwnerId, BuildVariables());

    QVERIFY(WaitForFirstEdge(graph));
    doc.CancelFormulaDependencyChecks();
    QThreadPool::globalInstance()->waitForDone();

    const auto totalEdges = static_cast<std::size_t>(tokenCount) * static_cast<std::size_t>(referencesPerToken);
    QVERIFY2(graph->EdgeCount() < totalEdges / 2,
             qUtf8Printable(u"Worker was not cancelled: %1 of %2 edges were added"_s.arg(graph->EdgeCount())
                                .arg(totalEdges)));
}

//---------------------------------------------------------------------------------------------------------------------
// Clearing a document while a dependency check is running must not leak edges into the graph once the
// next document re-adds vertices with the same ids.
void TST_VAbstractPattern::ClearCancelsPendingWorkers()
{
    TestDoc doc;
    VPatternGraph *graph = doc.PatternGraph();
    QVERIFY(graph != nullptr);

    AddVertices(graph);
    doc.FindFormulaDependencies(BuildFormula(), formulaOwnerId, BuildVariables());

    QVERIFY(WaitForFirstEdge(graph));
    doc.Clear();
    AddVertices(graph);
    QThreadPool::globalInstance()->waitForDone();

    QCOMPARE(graph->EdgeCount(), static_cast<std::size_t>(0));
}

//---------------------------------------------------------------------------------------------------------------------
/**
 * @brief MaxRecordedIdCountsOrphanedNodes a full parse must not reissue an id that only survives on an
 * orphaned node.
 *
 * When a node's source object is deleted, the node element itself is left behind in the document (its
 * idObject no longer resolves), and parsing it just skips recreating a live tool for it. MaxRecordedId() feeds
 * the id generator after a full-parse reset, so it must count that element's id too, or a freshly minted id
 * can collide with it -- exactly the crash this test is standing in for.
 */
void TST_VAbstractPattern::MaxRecordedIdCountsOrphanedNodes()
{
    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <pattern>
            <draw name="Block A">
                <calculation>
                    <point id="5" type="single"/>
                    <line id="10" firstPoint="5" secondPoint="5"/>
                </calculation>
                <modeling>
                    <spline id="161" idObject="78" inUse="false" type="modelingSpline"/>
                </modeling>
            </draw>
        </pattern>)")));

    doc.RefreshElementIdCache();

    QCOMPARE(doc.MaxRecordedId(), static_cast<quint32>(161));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::MaxRecordedIdOnEmptyDocumentIsZero()
{
    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(<pattern><draw name="Block A"/></pattern>)")));

    doc.RefreshElementIdCache();

    QCOMPARE(doc.MaxRecordedId(), static_cast<quint32>(NULL_ID));
}

//---------------------------------------------------------------------------------------------------------------------
// Increment rename and the "used" check go through ListExpressions(); buffer formulas must be part of it.
void TST_VAbstractPattern::ListExpressionsIncludesBufferFormulas()
{
    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <pattern>
            <draw name="Block A">
                <details>
                    <detail id="9" width="1" bufferVisible="#show" bufferWidth="#buffer"/>
                </details>
            </draw>
        </pattern>)")));

    QStringList formulas;
    for (const auto &field : doc.ListExpressions())
    {
        formulas.append(field.expression);
    }

    QVERIFY2(formulas.contains(u"#show"_s), qUtf8Printable(formulas.join(", "_L1)));
    QVERIFY2(formulas.contains(u"#buffer"_s), qUtf8Printable(formulas.join(", "_L1)));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::ListExpressionsIncludesAllFormulas()
{
    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <pattern>
            <draw name="Block A">
                <calculation>
                    <operation id="5" type="moveOperation" angle="0" length="0" rotationAngle="#rotationAngle"/>
                </calculation>
                <modeling>
                    <point id="6" type="placeLabel" visible="#placeLabelVisible"/>
                    <path id="7" visible="#pathVisible"/>
                </modeling>
                <details>
                    <detail id="9">
                        <data width="#dataWidth" height="#dataHeight" rotation="#dataRotation"/>
                        <patternInfo width="#infoWidth" height="#infoHeight" rotation="#infoRotation"/>
                        <mirrorLine height="#foldHeight" width="#foldWidth" center="#foldCenter"/>
                        <nodes>
                            <node idObject="1" type="NodePoint" passmarkWidth="#passmarkWidth"
                                  passmarkAngleFormula="#passmarkAngle"
                                  passmarkVisibilityFormula="#passmarkVisibility"/>
                        </nodes>
                    </detail>
                </details>
            </draw>
        </pattern>)")));

    QStringList formulas;
    for (const auto &field : doc.ListExpressions())
    {
        formulas.append(field.expression);
    }

    const QStringList expected{u"#rotationAngle"_s,
                               u"#placeLabelVisible"_s,
                               u"#pathVisible"_s,
                               u"#dataWidth"_s,
                               u"#dataHeight"_s,
                               u"#dataRotation"_s,
                               u"#infoWidth"_s,
                               u"#infoHeight"_s,
                               u"#infoRotation"_s,
                               u"#foldHeight"_s,
                               u"#foldWidth"_s,
                               u"#foldCenter"_s,
                               u"#passmarkWidth"_s,
                               u"#passmarkAngle"_s,
                               u"#passmarkVisibility"_s};
    QStringList missing;
    for (const auto &formula : expected)
    {
        if (not formulas.contains(formula))
        {
            missing.append(formula);
        }
    }

    QVERIFY2(missing.isEmpty(), qUtf8Printable(u"Missing: "_s + missing.join(", "_L1)));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::RenameObjectUpdatesAllPieceFormulas()
{
    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <pattern>
            <draw name="Block A">
                <details>
                    <detail id="9" width="Line_A_B" bufferVisible="Line_A_B" bufferWidth="Line_A_B">
                        <offsetLines>
                            <offsetLine width="Line_A_B" visible="Line_A_B"/>
                        </offsetLines>
                        <nodes>
                            <node idObject="1" type="NodePoint" passmarkVisibilityFormula="Line_A_B"/>
                        </nodes>
                    </detail>
                </details>
            </draw>
        </pattern>)")));
    doc.RefreshElementIdCache();

    VPatternGraph *graph = doc.PatternGraph();
    graph->AddVertex(1, VNodeType::OBJECT, 0);
    graph->AddVertex(9, VNodeType::MODELING_TOOL, 0);
    graph->AddEdge(1, 9);

    RenameLabel rename(u"A"_s, u"C"_s, &doc, 1);
    rename.redo();

    QStringList stale;
    const QDomElement detail = doc.elementsByTagName(VAbstractPattern::TagDetail).at(0).toElement();
    const auto Check = [&stale](const QDomElement &element, const QString &attr)
    {
        if (element.attribute(attr) != "Line_C_B"_L1)
        {
            stale.append(element.tagName() + '/'_L1 + attr + '='_L1 + element.attribute(attr));
        }
    };
    Check(detail, u"width"_s);
    Check(detail, u"bufferVisible"_s);
    Check(detail, u"bufferWidth"_s);
    const QDomElement line = detail.firstChildElement(u"offsetLines"_s).firstChildElement();
    Check(line, u"width"_s);
    Check(line, u"visible"_s);
    Check(detail.firstChildElement(u"nodes"_s).firstChildElement(), u"passmarkVisibilityFormula"_s);

    QVERIFY2(stale.isEmpty(), qUtf8Printable(u"Not renamed: "_s + stale.join(", "_L1)));
}

//---------------------------------------------------------------------------------------------------------------------
// Last known point names are optional hints; a record without them parses as before.
void TST_VAbstractPattern::ParsePieceOffsetLinesReadsNames()
{
    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <offsetLines>
            <offsetLine start="6" end="7" startName="A1" endName="A2" width="0.3" visible="#show" typeLine="dashLine"
                        notMirrored="true"/>
            <offsetLine width="1"/>
        </offsetLines>)")));

    const QVector<VPieceOffsetLine> lines = VAbstractPattern::ParsePieceOffsetLines(doc.documentElement());
    QCOMPARE(lines.size(), 2);

    QCOMPARE(lines.at(0).start, 6U);
    QCOMPARE(lines.at(0).end, 7U);
    QCOMPARE(lines.at(0).startName, u"A1"_s);
    QCOMPARE(lines.at(0).endName, u"A2"_s);
    QCOMPARE(lines.at(0).formulaVisible, u"#show"_s);
    QVERIFY(lines.at(0).notMirrored);

    QVERIFY(lines.at(1).IsFull());
    QVERIFY(lines.at(1).startName.isEmpty());
    QVERIFY(lines.at(1).endName.isEmpty());
}

namespace
{
//---------------------------------------------------------------------------------------------------------------------
auto ElementById(const QDomDocument &doc, int id) -> QDomElement
{
    for (QDomElement e = doc.documentElement().firstChildElement(); not e.isNull(); e = e.nextSiblingElement())
    {
        if (e.attribute(u"id"_s).toInt() == id)
        {
            return e;
        }
    }
    return {};
}

//---------------------------------------------------------------------------------------------------------------------
auto PointWithId(qreal x, qreal y, const QString &name, quint32 id) -> VPointF
{
    VPointF point(x, y, name, 0, 0);
    point.setId(id);
    return point;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
// A spline is in the old format until it has the length attributes. Older versions changed only the type when they
// converted a spline and saved such a file, so the type alone can't tell.
void TST_VAbstractPattern::IsOldFormatSplineDetection()
{
    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <root>
            <spline id="1" type="simple" angle1="1" angle2="2" kAsm1="1" kAsm2="1" kCurve="1" point1="1" point4="2"/>
            <spline id="2" type="simpleInteractive" angle1="1" angle2="2" kAsm1="1" kAsm2="1" kCurve="1" point1="1"
                    point4="2"/>
            <spline id="3" type="simpleInteractive" angle1="1" angle2="2" length1="3" length2="4" point1="1"
                    point4="2"/>
            <spline id="4" type="simpleInteractive" point1="1" point4="2"/>
        </root>)")));

    QVERIFY2(VAbstractPattern::IsOldFormatSpline(ElementById(doc, 1)), "old type");
    QVERIFY2(VAbstractPattern::IsOldFormatSpline(ElementById(doc, 2)), "new type, old attributes");
    QVERIFY2(not VAbstractPattern::IsOldFormatSpline(ElementById(doc, 3)), "new format");
    QVERIFY2(not VAbstractPattern::IsOldFormatSpline(ElementById(doc, 4)), "nothing of the old format");
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::IsOldFormatSplinePathDetection()
{
    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <root>
            <spline id="1" type="path" kCurve="1">
                <pathPoint kAsm1="1" kAsm2="1" angle="10" pSpline="1"/>
                <pathPoint kAsm1="1" kAsm2="1" angle="20" pSpline="2"/>
                <pathPoint kAsm1="1" kAsm2="1" angle="30" pSpline="3"/>
            </spline>
            <spline id="2" type="pathInteractive" kCurve="1">
                <pathPoint kAsm1="1" kAsm2="1" angle="10" pSpline="1"/>
                <pathPoint kAsm1="1" kAsm2="1" angle="20" pSpline="2"/>
                <pathPoint kAsm1="1" kAsm2="1" angle="30" pSpline="3"/>
            </spline>
            <spline id="3" type="pathInteractive">
                <pathPoint length1="0" length2="1" angle1="10" angle2="190" pSpline="1"/>
                <pathPoint length1="1" length2="1" angle1="20" angle2="200" pSpline="2"/>
                <pathPoint length1="1" length2="0" angle1="30" angle2="210" pSpline="3"/>
            </spline>
        </root>)")));

    QVERIFY2(VAbstractPattern::IsOldFormatSplinePath(ElementById(doc, 1)), "old type");
    QVERIFY2(VAbstractPattern::IsOldFormatSplinePath(ElementById(doc, 2)), "new type, old attributes");
    QVERIFY2(not VAbstractPattern::IsOldFormatSplinePath(ElementById(doc, 3)), "new format");
}

//---------------------------------------------------------------------------------------------------------------------
// The converted spline must describe the same curve. With the old attributes dropped and no length attributes written
// the control points collapse into the end points, and the curve becomes a straight line.
void TST_VAbstractPattern::ConvertedSplineKeepsShape()
{
    const Unit unit = Unit::Cm;
    VAbstractValApplication::VApp()->SetPatternUnits(unit);

    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <root>
            <spline id="4" type="simple" angle1="229.381" angle2="41.6325" kAsm1="0.962941" kAsm2="1.00054" kCurve="1"
                    point1="3" point4="2"/>
        </root>)")));
    QDomElement element = ElementById(doc, 4);

    const VPointF p1 = PointWithId(ToPixel(30.926, unit), ToPixel(1.058, unit), u"A2"_s, 3);
    const VPointF p4 = PointWithId(ToPixel(18.03, unit), ToPixel(48.04, unit), u"A1"_s, 2);
    const VSpline spline(p1, p4, 229.381, 41.6325, 0.962941, 1.00054, 1.0);
    QVERIFY(QLineF(p1.toQPointF(), spline.GetP2().toQPointF()).length() > 1); // the curve is not a straight line

    VToolSpline::SetSplineAttributes(&doc, element, spline);

    QCOMPARE(element.attribute(u"type"_s), VToolSpline::ToolType);
    QCOMPARE(element.attribute(u"point1"_s).toUInt(), 3U);
    QCOMPARE(element.attribute(u"point4"_s).toUInt(), 2U);
    QVERIFY(not element.hasAttribute(u"kAsm1"_s));
    QVERIFY(not element.hasAttribute(u"kAsm2"_s));
    QVERIFY(not element.hasAttribute(u"kCurve"_s));
    QVERIFY(not VAbstractPattern::IsOldFormatSpline(element));

    // Rebuild the spline from what was written, the way the new format is read
    const VSpline loaded(p1,
                         p4,
                         element.attribute(u"angle1"_s).toDouble(),
                         element.attribute(u"angle1"_s),
                         element.attribute(u"angle2"_s).toDouble(),
                         element.attribute(u"angle2"_s),
                         ToPixel(element.attribute(u"length1"_s).toDouble(), unit),
                         element.attribute(u"length1"_s),
                         ToPixel(element.attribute(u"length2"_s).toDouble(), unit),
                         element.attribute(u"length2"_s));

    constexpr qreal tolerance = 0.01; // px, the lengths are written with six significant digits
    QVERIFY2(QLineF(spline.GetP2().toQPointF(), loaded.GetP2().toQPointF()).length() < tolerance,
             "first control point moved");
    QVERIFY2(QLineF(spline.GetP3().toQPointF(), loaded.GetP3().toQPointF()).length() < tolerance,
             "second control point moved");
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::ConvertedSplinePathGetsNewAttributes()
{
    const Unit unit = Unit::Cm;
    VAbstractValApplication::VApp()->SetPatternUnits(unit);

    TestDoc doc;
    QVERIFY(doc.setContent(QByteArray(R"(
        <root>
            <spline id="7" type="path" kCurve="1">
                <pathPoint kAsm1="1" kAsm2="1" angle="10" pSpline="1"/>
                <pathPoint kAsm1="1" kAsm2="1" angle="40" pSpline="2"/>
                <pathPoint kAsm1="1" kAsm2="1" angle="70" pSpline="3"/>
            </spline>
        </root>)")));
    QDomElement element = ElementById(doc, 7);

    const QVector<VFSplinePoint>
        points{VFSplinePoint(PointWithId(0, 0, u"A"_s, 1), 1, 190, 1, 10),
               VFSplinePoint(PointWithId(ToPixel(10, unit), ToPixel(10, unit), u"B"_s, 2), 1, 220, 1, 40),
               VFSplinePoint(PointWithId(ToPixel(20, unit), 0, u"C"_s, 3), 1, 250, 1, 70)};
    const VSplinePath path(points, 1.0);

    VToolSplinePath::SetSplinePathAttributes(&doc, element, path);

    QCOMPARE(element.attribute(u"type"_s), VToolSplinePath::ToolType);
    QVERIFY(not element.hasAttribute(u"kCurve"_s));
    QVERIFY(not VAbstractPattern::IsOldFormatSplinePath(element));

    const QDomNodeList children = element.childNodes();
    QCOMPARE(children.size(), 3); // the old points were replaced, not kept next to the new ones

    for (int i = 0; i < children.size(); ++i)
    {
        const QDomElement point = children.at(i).toElement();
        QCOMPARE(point.attribute(u"pSpline"_s).toUInt(), static_cast<uint>(i + 1));
        QVERIFY(not point.hasAttribute(u"kAsm1"_s));
        QVERIFY(not point.hasAttribute(u"kAsm2"_s));
        QVERIFY(not point.hasAttribute(u"angle"_s));
        for (const auto &name : {u"length1"_s, u"length2"_s, u"angle1"_s, u"angle2"_s})
        {
            QVERIFY2(point.hasAttribute(name), qUtf8Printable(u"point %1 lacks %2"_s.arg(i).arg(name)));
        }
    }

    // The handles that exist are not zero: a zero length is a straight line
    QVERIFY(children.at(0).toElement().attribute(u"length2"_s).toDouble() > 0);
    QVERIFY(children.at(1).toElement().attribute(u"length1"_s).toDouble() > 0);
    QVERIFY(children.at(1).toElement().attribute(u"length2"_s).toDouble() > 0);
    QVERIFY(children.at(2).toElement().attribute(u"length1"_s).toDouble() > 0);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::SizeChartSourceRoundTrip()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    const QString fileName = file.fileName();
    file.close();

    // Start from a pattern the current schema accepts, then let the writer add the chart source.
    const QString content = QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                                           "<pattern><version>%1</version><unit>cm</unit>"
                                           "<measurements path=\"\"/><increments/><previewCalculations/>"
                                           "<draw><calculation/><modeling/><details/></draw></pattern>")
                                .arg(VPatternConverter::PatternMaxVerStr);
    {
        QFile out(fileName);
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(content.toUtf8());
    }

    TestDoc doc;
    doc.setXMLContent(fileName);

    doc.SetSizeChartPath(u"charts/sizes.vszc"_s);
    doc.SetSizeChartColumn(u"40"_s);

    // Save next to the loaded file: on Windows the loader still holds the original path.
    const QString savedName = fileName + QStringLiteral(".saved");
    QString error;
    QVERIFY2(doc.SaveDocument(savedName, error), qUtf8Printable(error));

    VPatternConverter converter(savedName);
    QCOMPARE(converter.GetFormatVersionStr(), VPatternConverter::PatternMaxVerStr);

    TestDoc reloaded;
    reloaded.setXMLContent(converter.Convert());
    QCOMPARE(reloaded.SizeChartPath(), u"charts/sizes.vszc"_s);
    QCOMPARE(reloaded.SizeChartColumn(), u"40"_s);

    // A pattern that never picked a chart reads as "no source", not as a stale one.
    reloaded.SetSizeChartPath(QString());
    reloaded.SetSizeChartColumn(QString());
    QCOMPARE(reloaded.SizeChartPath(), QString());
    QCOMPARE(reloaded.SizeChartColumn(), QString());
}

//---------------------------------------------------------------------------------------------------------------------
namespace
{
//---------------------------------------------------------------------------------------------------------------------
// A pattern as it was written before a chart could be recorded: the version says 0.9.6 and <measurements> names the
// measurement file it used to read.
auto WriteOldFormatPattern(const QString &fileName) -> bool
{
    QFile out(fileName);
    if (not out.open(QIODevice::WriteOnly))
    {
        return false;
    }

    const QString content = QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                                           "<pattern><version>0.9.6</version><unit>cm</unit>"
                                           "<measurements path=\"../Beginnerscursus/maat rok 36.vit\"/>"
                                           "<increments/><previewCalculations/>"
                                           "<draw><calculation/><modeling/><details/></draw></pattern>");
    return out.write(content.toUtf8()) > 0;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::ChartOnAnOldFormatPatternIsSavedWithIt()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    const QString fileName = file.fileName();
    file.close();
    QVERIFY(WriteOldFormatPattern(fileName));

    TestDoc doc;
    doc.setXMLContent(fileName);
    QCOMPARE(doc.GetFormatVersionStr(), u"0.9.6"_s);
    QCOMPARE(doc.MPath(), u"../Beginnerscursus/maat rok 36.vit"_s);

    // What MainWindow::LoadSizeChart does once the chart's column has been applied to the pattern container.
    const bool promoted = doc.RecordSizeChart(u"../Basismaten/maattabel rok.vszc"_s, u"32"_s);
    QVERIFY2(promoted, "a chart cannot be recorded in the old format, so the document's version has to move");
    QCOMPARE(doc.MPath(), QString());
    QCOMPARE(doc.SizeChartPath(), u"../Basismaten/maattabel rok.vszc"_s);
    QCOMPARE(doc.SizeChartColumn(), u"32"_s);

    const QString savedName = fileName + QStringLiteral(".saved");
    QString error;
    QVERIFY2(doc.SaveDocument(savedName, error), qUtf8Printable(error));

    QFile saved(savedName);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    const QString written = QString::fromUtf8(saved.readAll());
    saved.close();

    const QRegularExpressionMatch measurements = QRegularExpression(u"<measurements[^>]*>"_s).match(written);
    QVERIFY2(measurements.hasMatch(), "the saved pattern has no measurements element");

    const QString version = written.section(u"<version>"_s, 1, 1).section(u"</version>"_s, 0, 0);
    qInfo("saved measurements element: %s", qUtf8Printable(measurements.captured(0)));
    qInfo("saved version: %s", qUtf8Printable(version));

    QVERIFY2(measurements.captured(0).contains(u"sizeChartPath=\"../Basismaten/maattabel rok.vszc\""_s),
             qUtf8Printable(measurements.captured(0)));
    QVERIFY2(measurements.captured(0).contains(u"sizeChartColumn=\"32\""_s),
             qUtf8Printable(measurements.captured(0)));
    QVERIFY2(not measurements.captured(0).contains(u"path="_s),
             qUtf8Printable(u"the old measurement file is still on the pattern: %1"_s.arg(measurements.captured(0))));
    QCOMPARE(version, VPatternConverter::PatternMaxVerStr);

    // And a reader accepts what was written, chart included.
    VPatternConverter converter(savedName);
    QCOMPARE(converter.GetFormatVersionStr(), VPatternConverter::PatternMaxVerStr);

    TestDoc reloaded;
    reloaded.setXMLContent(converter.Convert());
    QCOMPARE(reloaded.SizeChartPath(), u"../Basismaten/maattabel rok.vszc"_s);
    QCOMPARE(reloaded.SizeChartColumn(), u"32"_s);
    QCOMPARE(reloaded.MPath(), QString());

    // The numbers the pattern's formulas read come from the chart column, not from the file that was dropped.
    VSizeChart chart(Unit::Cm);
    QVERIFY(chart.AddSize(u"32"_s));
    QVERIFY(chart.AddRow(u"rl"_s, u"ruglengte"_s));
    QVERIFY(chart.AddRow(u"tw"_s, u"taillewijdte"_s));
    QVERIFY(chart.AddRow(u"hw"_s, u"heupwijdte"_s));
    QVERIFY(chart.AddRow(u"hh"_s, u"heuphoogte"_s));
    QVERIFY(chart.AddRow(u"tu"_s, u"tailleuitname"_s));
    chart.SetFormula(u"tu"_s, u"(hw-tw)/2"_s);
    chart.SetValue(u"rl"_s, u"32"_s, 50.);
    chart.SetValue(u"tw"_s, u"32"_s, 59.5);
    chart.SetValue(u"hw"_s, u"32"_s, 84.);
    chart.SetValue(u"hh"_s, u"32"_s, 19.);

    Unit const unit = Unit::Cm;
    VContainer data(nullptr, &unit, VContainer::UniqueNamespace());
    QVERIFY2(chart.ApplyColumn(&data, u"32"_s, &error), qUtf8Printable(error));

    // qmuParser caches the variable pointers of one instance, so every formula gets its own calculator.
    const auto eval = [&data](const QString &formula)
    {
        Calculator calculator;
        return calculator.EvalFormula(data.DataVariables(), formula);
    };

    QCOMPARE(eval(u"tw"_s), 59.5);
    QCOMPARE(eval(u"hw"_s), 84.);
    QCOMPARE(eval(u"tu"_s), 12.25);
    QCOMPARE(eval(u"hw-tw"_s), 24.5);
}

//---------------------------------------------------------------------------------------------------------------------
// The pattern behind this change names its own measurements `@hw` in its formulas, and a chart row cannot carry the
// '@'. The row therefore has to land under the name the formulas use, or the chart changes nothing.
void TST_VAbstractPattern::TheChartFeedsTheCustomMeasurementsThePatternNames()
{
    const QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString source = documents + u"/Valentina/test nieuwe versie/rok testversie.val"_s;
    const QString chartFile = documents + u"/Valentina/Basismaten/maattabel rok.vszc"_s;

    if (not QFileInfo::exists(source) || not QFileInfo::exists(chartFile))
    {
        QSKIP("this machine does not hold the pattern the report came from");
    }

    // Work on a copy: converting a pattern leaves a reserve file next to it.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString patternFile = dir.filePath(u"rok testversie.val"_s);
    QVERIFY(QFile::copy(source, patternFile));

    VPatternConverter converter(patternFile);
    const QString converted = converter.Convert();

    TestDoc doc;
    doc.setXMLContent(converted);

    VSizeChartConverter chartConverter(chartFile);
    VSizeChart chart(Unit::Cm);
    chart.setXMLContent(chartConverter.Convert());
    if (not chart.Sizes().contains(u"32"_s))
    { // The chart is a working file: its columns were renamed to A to G on 08-12, and this test then has nothing
        // to apply. That the pattern still asks for 32 is the point of the check below, not a fault of the chart.
        QSKIP("the chart on this machine no longer holds the size 32 column");
    }

    // The pattern writes `@hw` and `@rl` in its formulas, while the chart rows are `hw` and `rl`: the value has to go
    // where the formulas look for it, not next to it under a name nothing reads.
    const QHash<QString, QString> names = doc.SizeChartVariableNames(chart.RowNames());
    QCOMPARE(names.value(u"hw"_s), u"@hw"_s);
    QCOMPARE(names.value(u"rl"_s), u"@rl"_s);

    // The pattern measures in millimetres, the chart in centimetres.
    VAbstractValApplication::VApp()->SetPatternUnits(Unit::Mm);
    Unit const unit = Unit::Mm;
    VContainer data(nullptr, &unit, VContainer::UniqueNamespace());

    QString error;
    QVERIFY2(chart.ApplyColumn(&data, u"32"_s, &error, names), qUtf8Printable(error));

    // qmuParser caches the variable pointers of one instance, so every formula gets its own calculator.
    const auto eval = [&data](const QString &formula)
    {
        Calculator calculator;
        return calculator.EvalFormula(data.DataVariables(), formula);
    };

    // 84 cm of the chart is 840 mm of the pattern, under the name the pattern uses.
    QCOMPARE(eval(u"@hw"_s), 840.);

    // A row the pattern does not name itself keeps its own name.
    QCOMPARE(eval(u"tw"_s), 595.);

    // The geometry the pattern describes: a base point, A1 below it by @hh, and A3 beside A1 by a length the pattern
    // writes for itself, (0.5* @hw)+10.
    QFile convertedFile(converted);
    QVERIFY(convertedFile.open(QIODevice::ReadOnly));
    const QString text = QString::fromUtf8(convertedFile.readAll());
    convertedFile.close();

    const auto pointElement = [&text](const QString &id)
    {
        return QRegularExpression(u"<point [^>]*id=\""_s + id + u"\"[^>]*>"_s).match(text);
    };
    const auto attribute = [](const QString &element, const QString &name)
    {
        return QRegularExpression(name + u"=\"([^\"]*)\""_s).match(element).captured(1);
    };

    const QRegularExpressionMatch a = pointElement(u"1"_s);
    QVERIFY2(a.hasMatch(), qUtf8Printable(text.section(u"<draw>"_s, 1, 1).left(400)));
    const qreal ax = QLocale::c().toDouble(attribute(a.captured(0), u"x"_s));
    const qreal ay = QLocale::c().toDouble(attribute(a.captured(0), u"y"_s));
    data.AddGObject(QSharedPointer<VGObject>(new VPointF(ax, ay, u"A"_s, 1)));
    doc.PatternGraph()->AddVertex(1, VNodeType::TOOL, NULL_ID);

    VToolEndLineInitData a1Init;
    a1Init.id = 2;
    a1Init.name = u"A1"_s;
    a1Init.formulaLength = attribute(pointElement(u"2"_s).captured(0), u"length"_s);
    a1Init.formulaAngle = attribute(pointElement(u"2"_s).captured(0), u"angle"_s);
    a1Init.basePointId = 1;
    a1Init.data = &data;
    a1Init.doc = &doc;
    a1Init.parse = Document::FullLiteParse;
    a1Init.typeCreation = Source::FromFile;
    QVERIFY2(VToolEndLine::Create(a1Init) == nullptr, "a parse-time creation only fills the container");

    const QRegularExpressionMatch a3 = pointElement(u"4"_s);
    QVERIFY2(a3.hasMatch(), qUtf8Printable(text.section(u"<draw>"_s, 1, 1).left(400)));
    QCOMPARE(attribute(a3.captured(0), u"length"_s), u"(0.5* @hw)+10"_s);

    VToolEndLineInitData a3Init;
    a3Init.id = 4;
    a3Init.name = u"A3"_s;
    a3Init.formulaLength = attribute(a3.captured(0), u"length"_s);
    a3Init.formulaAngle = attribute(a3.captured(0), u"angle"_s);
    a3Init.basePointId = 2;
    a3Init.data = &data;
    a3Init.doc = &doc;
    a3Init.parse = Document::FullLiteParse;
    a3Init.typeCreation = Source::FromFile;
    QVERIFY2(VToolEndLine::Create(a3Init) == nullptr, "a parse-time creation only fills the container");

    const QSharedPointer<VPointF> a1Point = VAbstractPattern::GeometricPoint(&data, 2);
    const QSharedPointer<VPointF> a3Point = VAbstractPattern::GeometricPoint(&data, 4);
    QVERIFY2(not a1Point.isNull(), "A1 is not in the container");
    QVERIFY2(not a3Point.isNull(), "A3 was not created");

    // The container holds pixels; the pattern measures in millimetres.
    const qreal distance = VAbstractValApplication::VApp()->fromPixel(
        QLineF(a1Point->toQPointF(), a3Point->toQPointF()).length());
    qInfo("A1 to A3 after the chart: %.3f mm", distance);
    QCOMPARE(distance, 430.);
}

//---------------------------------------------------------------------------------------------------------------------
// The report behind this change came from a person applying a chart to a pattern saved at 0.9.6. This walks that file
// when the machine has it, and says nothing when it does not.
void TST_VAbstractPattern::TheMaintainersOldPatternTakesTheChart()
{
    const QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString folder = documents + u"/Valentina/test nieuwe versie/"_s;
    const QString chartFile = documents + u"/Valentina/Basismaten/maattabel rok.vszc"_s;

    // The person saved the pattern in the current format once the chart reached it, so the file itself is no longer
    // the 0.9.6 one the report was about. The editor keeps the version it replaced beside it, and that copy still
    // holds the old format this test exists to prove.
    const QStringList candidates = {folder + u"rok testversie.val"_s,
                                    folder + u"rok testversie(v0.9.6).val.bak"_s};

    QString source;
    for (const QString &candidate : candidates)
    {
        if (not QFileInfo::exists(candidate))
        {
            continue;
        }

        QFile file(candidate);
        if (file.open(QIODevice::ReadOnly)
            && QString::fromUtf8(file.read(4096)).contains(u"<version>%1</version>"_s.arg(u"0.9.6"_s)))
        {
            source = candidate;
            break;
        }
    }

    if (source.isEmpty() || not QFileInfo::exists(chartFile))
    {
        QSKIP("this machine does not hold the old pattern the report came from");
    }

    // Work on a copy: converting a pattern leaves a reserve file next to it.
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString patternFile = dir.filePath(u"rok testversie.val"_s);
    QVERIFY(QFile::copy(source, patternFile));

    QString error;
    VPatternConverter converter(patternFile);
    QCOMPARE(converter.GetFormatVersionStr(), u"0.9.6"_s);

    const QString converted = converter.Convert();

    TestDoc doc;
    doc.setXMLContent(converted);

    {
        QFile convertedFile(converted);
        QVERIFY(convertedFile.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(convertedFile.readAll());
        qInfo("converted version: %s, measurements element: %s",
              qUtf8Printable(text.section(u"<version>"_s, 1, 1).section(u"</version>"_s, 0, 0)),
              qUtf8Printable(QRegularExpression(u"<measurements[^>]*>"_s).match(text).captured(0)));
    }

    QVERIFY2(doc.MPath().endsWith(u"maat rok 36.vit"_s), qUtf8Printable(doc.MPath()));
    QVERIFY(doc.SizeChartPath().isEmpty());

    // What MainWindow::LoadSizeChart does, in the same order.
    const bool promoted = doc.RecordSizeChart(u"../Basismaten/maattabel rok.vszc"_s, u"32"_s);
    QVERIFY2(not promoted, "the document was already converted when it was opened");

    QCOMPARE(doc.MPath(), QString());
    QCOMPARE(doc.SizeChartPath(), u"../Basismaten/maattabel rok.vszc"_s);
    QCOMPARE(doc.SizeChartColumn(), u"32"_s);

    const QString savedName = dir.filePath(u"rok testversie.val"_s) + u".saved"_s;
    QVERIFY2(doc.SaveDocument(savedName, error), qUtf8Printable(error));

    QFile saved(savedName);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    const QString written = QString::fromUtf8(saved.readAll());
    saved.close();

    const QRegularExpressionMatch measurements = QRegularExpression(u"<measurements[^>]*>"_s).match(written);
    QVERIFY(measurements.hasMatch());
    qInfo("saved measurements element: %s", qUtf8Printable(measurements.captured(0)));
    qInfo("saved version: %s",
          qUtf8Printable(written.section(u"<version>"_s, 1, 1).section(u"</version>"_s, 0, 0)));

    QVERIFY2(measurements.captured(0).contains(u"sizeChartPath=\"../Basismaten/maattabel rok.vszc\""_s),
             qUtf8Printable(measurements.captured(0)));
    QVERIFY2(not measurements.captured(0).contains(u"path="_s), qUtf8Printable(measurements.captured(0)));
    QVERIFY2(written.contains(u"<version>%1</version>"_s.arg(VPatternConverter::PatternMaxVerStr)),
             qUtf8Printable(written.section(u"<version>"_s, 0, 1)));

    TestDoc reloaded;
    reloaded.setXMLContent(savedName);
    QCOMPARE(reloaded.SizeChartPath(), u"../Basismaten/maattabel rok.vszc"_s);
    QCOMPARE(reloaded.SizeChartColumn(), u"32"_s);
    QCOMPARE(reloaded.MPath(), QString());

    // The numbers the pattern's own formulas ask for: its formulas use @tu, @hw and the rest of these rows.
    VSizeChartConverter chartConverter(chartFile);
    VSizeChart chart(Unit::Cm);
    chart.setXMLContent(chartConverter.Convert());
    if (not chart.Sizes().contains(u"32"_s))
    { // The stored document keeps 32 - that is what the assertions above prove - but the chart it names has been
        // renamed, so the numbers of that column cannot be read here anymore.
        QSKIP("the chart on this machine no longer holds the size 32 column");
    }

    Unit const unit = Unit::Cm;
    VContainer data(nullptr, &unit, VContainer::UniqueNamespace());
    QVERIFY2(chart.ApplyColumn(&data, u"32"_s, &error), qUtf8Printable(error));

    const auto eval = [&data](const QString &formula)
    {
        Calculator calculator;
        return calculator.EvalFormula(data.DataVariables(), formula);
    };

    qInfo("row values: tw %f, hw %f, tu %f", eval(u"tw"_s), eval(u"hw"_s), eval(u"tu"_s));
    QCOMPARE(eval(u"tw"_s), 59.5);
    QCOMPARE(eval(u"hw"_s), 84.);
    QCOMPARE(eval(u"tu"_s), 12.25);
    QCOMPARE(eval(u"hw - tu"_s), 71.75);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::APatternWithoutAChartKeepsItsMeasurementFile()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    const QString fileName = file.fileName();
    file.close();
    QVERIFY(WriteOldFormatPattern(fileName));

    TestDoc doc;
    doc.setXMLContent(fileName);
    QCOMPARE(doc.GetFormatVersionStr(), u"0.9.6"_s);

    // Nothing of the chart route runs: the pattern keeps the measurements it was saved with.
    const QString savedName = fileName + QStringLiteral(".saved");
    QString error;
    QVERIFY2(doc.SaveDocument(savedName, error), qUtf8Printable(error));

    QFile saved(savedName);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    const QString written = QString::fromUtf8(saved.readAll());
    saved.close();

    QVERIFY2(written.contains(u"<version>0.9.6</version>"_s), qUtf8Printable(written));
    QVERIFY2(written.contains(u"path=\"../Beginnerscursus/maat rok 36.vit\""_s), qUtf8Printable(written));
    QVERIFY2(not written.contains(u"sizeChartPath"_s), qUtf8Printable(written));
}

//---------------------------------------------------------------------------------------------------------------------
// The hand-filled label fields are written by the piece writer and read back unchanged, the file validates against the
// schema it stamps, and the picture and the interfacing flag it used to carry are neither written nor needed to open
// an older file.
void TST_VAbstractPattern::PieceLabelFormRoundTrip()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    const QString fileName = file.fileName();
    file.close();

    const QString content = QStringLiteral("<?xml version='1.0' encoding='UTF-8'?>\n"
                                           "<pattern><version>%1</version><unit>cm</unit>"
                                           "<measurements path=''/><increments/><previewCalculations/>"
                                           "<draw><calculation/><modeling/><details/>"
                                           "</draw></pattern>")
                                .arg(VPatternConverter::PatternMaxVerStr);
    {
        QFile out(fileName);
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(content.toUtf8());
    }

    TestDoc doc;
    doc.setXMLContent(fileName);

    VPiece piece;
    piece.SetName(QStringLiteral("Front"));
    piece.GetPieceLabelData().SetPatternName(QStringLiteral("Rok"));
    piece.GetPieceLabelData().SetPartName(QStringLiteral("Voorpand"));
    piece.GetPieceLabelData().SetCutQuantity(2);

    QDomElement detail = doc.createElement(VAbstractPattern::TagDetail);
    doc.SetAttribute(detail, VDomDocument::AttrId, static_cast<quint32>(9));
    doc.SetAttribute(detail, VAbstractPattern::AttrName, QStringLiteral("Front"));
    QDomElement nodes = doc.createElement(VAbstractPattern::TagNodes);
    QDomElement node = doc.createElement(VAbstractPattern::TagNode);
    doc.SetAttribute(node, QStringLiteral("idObject"), static_cast<quint32>(5));
    doc.SetAttribute(node, VAbstractPattern::AttrType, QStringLiteral("NodePoint"));
    nodes.appendChild(node);
    VToolSeamAllowance::AddPatternPieceData(&doc, detail, piece);
    detail.appendChild(nodes);

    QDomElement detailsElement = doc.documentElement().firstChildElement(QStringLiteral("draw"))
                                     .firstChildElement(QStringLiteral("details"));
    QVERIFY(not detailsElement.isNull());
    detailsElement.appendChild(detail);

    const QByteArray saved = doc.toByteArray();
    QString error;
    QVERIFY2(VDomDocument::ValidateXMLData(VPatternConverter::CurrentSchema, saved, fileName, error),
             qUtf8Printable(error));

    // The piece writer names the fields the reader looks for.
    const QDomElement data = detail.firstChildElement(VAbstractPattern::TagData);
    QVERIFY(not data.isNull());
    QCOMPARE(data.attribute(VAbstractPattern::AttrPatternName), QStringLiteral("Rok"));
    QCOMPARE(data.attribute(VAbstractPattern::AttrPartName), QStringLiteral("Voorpand"));
    QCOMPARE(data.attribute(VAbstractPattern::AttrCutQuantity), QStringLiteral("2"));

    // Nothing writes the interfacing flag or the picture any more, and a label with nothing filled in writes no form
    // attributes at all, so an untouched piece keeps its old file shape.
    QVERIFY(not data.hasAttribute(VAbstractPattern::AttrInterfacing));
    QVERIFY(not data.hasAttribute(QStringLiteral("showLogo")));
    QVERIFY(data.firstChildElement(QStringLiteral("logo")).isNull());

    VPiece plain;
    plain.SetName(QStringLiteral("Back"));
    QDomElement plainDetail = doc.createElement(VAbstractPattern::TagDetail);
    doc.SetAttribute(plainDetail, VDomDocument::AttrId, static_cast<quint32>(14));
    doc.SetAttribute(plainDetail, VAbstractPattern::AttrName, QStringLiteral("Back"));
    VToolSeamAllowance::AddPatternPieceData(&doc, plainDetail, plain);

    const QDomElement plainData = plainDetail.firstChildElement(VAbstractPattern::TagData);
    QVERIFY(not plainData.isNull());
    QVERIFY(not plainData.hasAttribute(VAbstractPattern::AttrPatternName));
    QVERIFY(not plainData.hasAttribute(VAbstractPattern::AttrPartName));
    QVERIFY(not plainData.hasAttribute(VAbstractPattern::AttrCutQuantity));
    QVERIFY(not plainData.hasAttribute(VAbstractPattern::AttrInterfacing));
    QVERIFY(plainData.firstChildElement(QStringLiteral("logo")).isNull());
}

//---------------------------------------------------------------------------------------------------------------------
// A pattern saved while the label could carry a picture declares showLogo and a <logo> child. The 1.2.7 schema still
// declares them, so that file validates and opens; the reader (VPattern::ParsePieceDataTag) reads the three label
// fields and drops the rest.
void TST_VAbstractPattern::AnOldLabelWithAPictureStillOpens()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    const QString fileName = file.fileName();
    file.close();

    const QString content = QStringLiteral("<?xml version='1.0' encoding='UTF-8'?>\n"
                                           "<pattern><version>%1</version><unit>cm</unit>"
                                           "<measurements path=''/><increments/><previewCalculations/>"
                                           "<draw><calculation/><modeling/><details>"
                                           "<detail id='9' name='Front'><data letter='' annotation=''"
                                           " patternName='Rok' partName='Voorpand' cutQuantity='2'"
                                           " interfacing='true' showLogo='false'>"
                                           "<line text='Rok' bold='false' italic='false' alignment='0' sfIncrement='0'/>"
                                           "<logo fileName='logo.svg'>&lt;svg xmlns='http://www.w3.org/2000/svg'/&gt;</logo>"
                                           "</data><nodes><node idObject='5' type='NodePoint'/></nodes></detail>"
                                           "</details></draw></pattern>")
                                .arg(VPatternConverter::PatternMaxVerStr);
    {
        QFile out(fileName);
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(content.toUtf8());
    }

    QString error;
    QVERIFY2(VDomDocument::ValidateXMLData(VPatternConverter::CurrentSchema, content.toUtf8(), fileName, error),
             qUtf8Printable(error));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::GradedSizesRoundTrip()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    const QString fileName = file.fileName();
    file.close();

    const QString content = QStringLiteral("<?xml version='1.0' encoding='UTF-8'?>\n"
                                           "<pattern><version>%1</version><unit>cm</unit>"
                                           "<measurements path=''/><increments/><previewCalculations/>"
                                           "<draw><calculation/><modeling/><details>"
                                           "<detail id='9' name='Front'><nodes>"
                                           "<node idObject='5' type='NodePoint'/>"
                                           "<node idObject='6' type='NodePoint'/>"
                                           "</nodes></detail>"
                                           "<detail id='14' name='Back'><nodes>"
                                           "<node idObject='11' type='NodePoint'/>"
                                           "</nodes></detail>"
                                           "</details></draw></pattern>")
                                .arg(VPatternConverter::PatternMaxVerStr);
    {
        QFile out(fileName);
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(content.toUtf8());
    }

    TestDoc doc;
    doc.setXMLContent(fileName);

    // A pattern that never opened the graded stack reads as empty, not as a stale choice.
    QCOMPARE(doc.PieceGradedSizes(9), QStringList());
    QCOMPARE(doc.PieceGradedAnchorId(9), 0U);
    QVERIFY(doc.GradedPieces().isEmpty());

    const QStringList sizes{QStringLiteral("40"), QStringLiteral("42"), QStringLiteral("44")};
    doc.SetPieceGradedSizes(9, sizes);
    doc.SetPieceGradedAnchorId(9, 5U);
    doc.SetPieceGradedSizes(14, QStringList{QStringLiteral("40"), QStringLiteral("42")});
    doc.SetPieceGradedAnchorId(14, 11U);

    // The choice sits on the piece, so the second piece keeps its own point.
    QCOMPARE(doc.PieceGradedAnchorId(9), 5U);
    QCOMPARE(doc.PieceGradedAnchorId(14), 11U);
    QCOMPARE(doc.GradedPieces().size(), 2);

    const QString savedName = fileName + QStringLiteral(".saved");
    QString error;
    QVERIFY2(doc.SaveDocument(savedName, error), qUtf8Printable(error));

    VPatternConverter converter(savedName);
    QCOMPARE(converter.GetFormatVersionStr(), VPatternConverter::PatternMaxVerStr);

    TestDoc reloaded;
    reloaded.setXMLContent(converter.Convert());
    QCOMPARE(reloaded.PieceGradedSizes(9), sizes);
    QCOMPARE(reloaded.PieceGradedAnchorId(9), 5U);
    QCOMPARE(reloaded.PieceGradedAnchorId(14), 11U);

    reloaded.SetPieceGradedSizes(9, QStringList());
    reloaded.SetPieceGradedAnchorId(9, 0U);
    QCOMPARE(reloaded.PieceGradedSizes(9), QStringList());
    QCOMPARE(reloaded.PieceGradedAnchorId(9), 0U);
    QCOMPARE(reloaded.PieceGradedAnchorId(14), 11U);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::GradedAnchorCandidatesSkipNonPoints()
{
    Unit const unit = Unit::Cm;
    VContainer data(nullptr, &unit, VContainer::UniqueNamespace());

    const quint32 pointId = data.AddGObject(QSharedPointer<VPointF>::create(VPointF(10., 20., u"P1"_s)));
    const quint32 arcId =
        data.AddGObject(QSharedPointer<VArc>::create(VArc(VPointF(0., 0., u"Center"_s), 10., 0., 90.)));
    // A history record can outlive its object: this id is in no container at all.
    const quint32 goneId = arcId + 100;

    VPiece piece;
    QVector<VPieceNode> nodes;
    nodes.append(VPieceNode(pointId, Tool::SinglePoint, true));
    nodes.append(VPieceNode(arcId, Tool::Arc, true));
    nodes.append(VPieceNode(goneId, Tool::EndLine, true));
    piece.GetPath().SetNodes(nodes);

    // A curve and a stale record must be skipped, not turned into anchors.
    const QVector<quint32> candidates = VAbstractPattern::PieceAnchorCandidates(&data, piece);
    QCOMPARE(candidates.size(), 1);
    QCOMPARE(candidates.at(0), pointId);

    // The lookup behind that filter answers null instead of throwing VExceptionBadId out of the window.
    QVERIFY(not VAbstractPattern::GeometricPoint(&data, pointId).isNull());
    QVERIFY(VAbstractPattern::GeometricPoint(&data, arcId).isNull());
    QVERIFY(VAbstractPattern::GeometricPoint(&data, goneId).isNull());
    QVERIFY(VAbstractPattern::GeometricPoint(nullptr, pointId).isNull());
    QVERIFY(VAbstractPattern::GeometricPoint(&data, NULL_ID).isNull());
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VAbstractPattern::GradedStackMovesToThePiece()
{
    QTemporaryFile file;
    QVERIFY(file.open());
    const QString fileName = file.fileName();
    file.close();

    // A 1.2.4 file keeps the stack and its anchor on <measurements>; the anchor is a node of the first piece.
    const QString content = QStringLiteral("<?xml version='1.0' encoding='UTF-8'?>\n"
                                           "<pattern><version>1.2.4</version><unit>cm</unit>"
                                           "<measurements path='' gradedSizes='1 2' gradedAnchor='5'/>"
                                           "<increments/><previewCalculations/>"
                                           "<draw><calculation/><modeling/><details>"
                                           "<detail id='9' name='Front'><nodes>"
                                           "<node idObject='5' type='NodePoint'/>"
                                           "<node idObject='6' type='NodePoint'/>"
                                           "</nodes></detail>"
                                           "<detail id='14' name='Back'><nodes>"
                                           "<node idObject='11' type='NodePoint'/>"
                                           "</nodes></detail>"
                                           "</details></draw></pattern>");
    {
        QFile out(fileName);
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(content.toUtf8());
    }

    VPatternConverter converter(fileName);
    const QString converted = converter.Convert();
    QVERIFY(not converted.isEmpty());

    TestDoc doc;
    doc.setXMLContent(converted);

    // The piece that holds the anchor keeps the stack; the other piece stays out of it.
    QCOMPARE(doc.PieceGradedSizes(9), QStringList({QStringLiteral("1"), QStringLiteral("2")}));
    QCOMPARE(doc.PieceGradedAnchorId(9), 5U);
    QCOMPARE(doc.PieceGradedSizes(14), QStringList());
    QCOMPARE(doc.PieceGradedAnchorId(14), 0U);
    QCOMPARE(doc.GradedPieces(), QVector<quint32>{9});

    // Before 1.2.6 the stack drew no allowance, so a converted file asks for none.
    QCOMPARE(doc.PieceGradedSeamAllowance(9), false);
    QCOMPARE(doc.PieceGradedSeamAllowance(14), false);

    // Nothing is left on the pattern itself.
    const QDomNodeList measurements = doc.elementsByTagName(QStringLiteral("measurements"));
    QVERIFY(measurements.size() == 1);
    QVERIFY(not measurements.at(0).toElement().hasAttribute(QStringLiteral("gradedSizes")));
    QVERIFY(not measurements.at(0).toElement().hasAttribute(QStringLiteral("gradedAnchor")));

    // The allowance switch is the piece's own, and it is written on the same element as the sizes.
    doc.SetPieceGradedSeamAllowance(9, true);
    QCOMPARE(doc.PieceGradedSeamAllowance(9), true);
    QCOMPARE(doc.PieceGradedSeamAllowance(14), false);

    const QDomNodeList details = doc.elementsByTagName(QStringLiteral("detail"));
    QVERIFY(details.size() == 2);
    QCOMPARE(details.at(0).toElement().attribute(QStringLiteral("gradedSeamAllowance")), QStringLiteral("true"));
    QVERIFY(not details.at(1).toElement().hasAttribute(QStringLiteral("gradedSeamAllowance")));
}
