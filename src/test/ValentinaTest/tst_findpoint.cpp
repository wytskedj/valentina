/************************************************************************
 **
 **  @file   tst_findpoint.cpp
 **  @author Roman Telezhynskyi <dismine(at)gmail.com>
 **  @date   25 1, 2016
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2016 Valentina project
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

#include "tst_findpoint.h"
#include "../vtools/tools/drawTools/toolpoint/toolsinglepoint/vtoolpointofintersectioncurves.h"
#include "../vtools/tools/drawTools/toolpoint/tooldoublepoint/vtooltruedarts.h"
#include "../vtools/tools/drawTools/toolpoint/toolsinglepoint/toollinepoint/vtoollineintersectaxis.h"
#include "../vtools/tools/drawTools/toolpoint/toolsinglepoint/vtooltriangle.h"
#include "../vtools/tools/drawTools/toolpoint/toolsinglepoint/toollinepoint/vtoolshoulderpoint.h"
#include "../vtools/tools/drawTools/toolpoint/toolsinglepoint/toollinepoint/vtoolcurveintersectaxis.h"
#include "../vtools/tools/drawTools/toolpoint/toolsinglepoint/vtoolcurvelineintersection.h"
#include "../ifc/xml/vabstractpattern.h"
#include "../ifc/xml/vpatterngraph.h"
#include "../vgeometry/varc.h"
#include "../vgeometry/vpointf.h"
#include "../vmisc/literals.h"
#include "../vmisc/vabstractvalapplication.h"
#include "../vpatterndb/variables/vcurvelength.h"
#include "../vpatterndb/vcontainer.h"
#include "../vtools/tools/drawTools/toolpoint/toolsinglepoint/toollinepoint/vtoolendline.h"

#include <QLineF>
#include <QRegularExpression>
#include <QSharedPointer>
#include <QtTest>

using namespace Qt::Literals::StringLiterals;


namespace
{
constexpr quint32 intersectionId = 500;
constexpr qreal arcRadius = 10.;

constexpr qreal arcStartAngle = 0.;
constexpr qreal arcEndAngle = 90.;
constexpr qreal arcMiddleAngle = 0.5 * (arcStartAngle + arcEndAngle);
constexpr qreal arcHalfSweep = 0.5 * (arcEndAngle - arcStartAngle);

// How far either side of the middle of the arc the line cuts it.
constexpr qreal lineSpread = 40.;
constexpr qreal movedLineSpread = 30.;

// The point the tool makes is named A5, so the length along the curve to it is A5_l.
const QString lengthName = QStringLiteral("A5_l");

//---------------------------------------------------------------------------------------------------------------------
// Minimal concrete document. The tool's Create asks it for the pattern graph, nothing else.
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
};

//---------------------------------------------------------------------------------------------------------------------
// The unit the application works in. Formulas are evaluated in it, and the container a person works in uses the
// same one.
auto PatternUnit() -> Unit
{
    return VAbstractValApplication::VApp()->patternUnits();
}

//---------------------------------------------------------------------------------------------------------------------
auto ToPixel(qreal value) -> qreal
{
    return VAbstractValApplication::VApp()->toPixel(value);
}

//---------------------------------------------------------------------------------------------------------------------
// The length of a circular arc is its radius times the angle it covers, so the expected number needs nothing from
// the tool and nothing from the curve class.
auto ExpectedLength(qreal radius, qreal degrees) -> qreal
{
    return radius * qDegreesToRadians(degrees);
}

//---------------------------------------------------------------------------------------------------------------------
auto OnCircle(const QPointF &center, qreal radius, qreal degrees) -> QPointF
{
    const qreal radiusPx = ToPixel(radius);
    return {center.x() + radiusPx * qCos(qDegreesToRadians(degrees)),
            center.y() - radiusPx * qSin(qDegreesToRadians(degrees))};
}

//---------------------------------------------------------------------------------------------------------------------
// A short arc and a chord of the same circle.
struct ArcAndLine
{
    quint32 firstPointId{NULL_ID};
    quint32 secondPointId{NULL_ID};
    quint32 curveId{NULL_ID};
    QPointF center{};
    qreal radius{0.};
    qreal middleAngle{0.};
};

//---------------------------------------------------------------------------------------------------------------------
auto AddPoint(VContainer *data, TestDoc *doc, const QPointF &pos, const QString &name) -> quint32
{
    const quint32 id = data->AddGObject(QSharedPointer<VPointF>::create(VPointF(pos, name)));
    doc->PatternGraph()->AddVertex(id, VNodeType::TOOL, NULL_ID);
    return id;
}

//---------------------------------------------------------------------------------------------------------------------
// The line runs through two points of the circle, so a straight line meets the circle at those two points and
// nowhere else. The crossings therefore sit spread degrees either side of the middle of the arc, which makes the
// expected lengths the same whether the arc is walked from one end or the other.
void SetLine(VContainer *data, const ArcAndLine &ids, qreal spread)
{
    const QPointF first = OnCircle(ids.center, ids.radius, ids.middleAngle - spread);
    const QPointF second = OnCircle(ids.center, ids.radius, ids.middleAngle + spread);

    data->UpdateGObject(ids.firstPointId,
                        QSharedPointer<VPointF>::create(VPointF(first, QStringLiteral("P1"))));
    data->UpdateGObject(ids.secondPointId,
                        QSharedPointer<VPointF>::create(VPointF(second, QStringLiteral("P2"))));
}

//---------------------------------------------------------------------------------------------------------------------
void AddArcAndLine(VContainer *data, TestDoc *doc, qreal radius, qreal startAngle, qreal endAngle, qreal spread,
                   ArcAndLine *ids)
{
    const QPointF center(ToPixel(100.), ToPixel(100.));

    auto arc = QSharedPointer<VArc>::create(
        VArc(VPointF(center, QStringLiteral("Arc")), ToPixel(radius), startAngle, endAngle));
    arc->SetApproximationScale(maxCurveApproximationScale);

    const qreal sweep = ToPixel(radius) * qDegreesToRadians(endAngle - startAngle);
    QVERIFY2(qAbs(arc->GetLength() - sweep) < 1.,
             qUtf8Printable(u"the arc under test covers %1 px, expected %2 px."_s
                                .arg(arc->GetLength(), 0, 'f', 3)
                                .arg(sweep, 0, 'f', 3)));

    ids->center = center;
    ids->radius = radius;
    ids->middleAngle = 0.5 * (startAngle + endAngle);
    ids->curveId = data->AddGObject(arc);
    doc->PatternGraph()->AddVertex(ids->curveId, VNodeType::TOOL, NULL_ID);

    ids->firstPointId = AddPoint(data, doc, OnCircle(center, radius, ids->middleAngle - spread),
                                 QStringLiteral("P1"));
    ids->secondPointId = AddPoint(data, doc, OnCircle(center, radius, ids->middleAngle + spread),
                                  QStringLiteral("P2"));
}

//---------------------------------------------------------------------------------------------------------------------
auto CreateIntersection(VContainer *data, TestDoc *doc, const ArcAndLine &ids, int solution) -> void
{
    // A parse starts from an empty graph, so a second creation in the same test must not meet the old vertex.
    if (doc->PatternGraph()->HasVertex(intersectionId))
    {
        doc->PatternGraph()->RemoveVertex(intersectionId);
    }

    VToolCurveLineIntersectionInitData initData;
    initData.id = intersectionId;
    initData.name = QStringLiteral("A5");
    initData.firstPointId = ids.firstPointId;
    initData.secondPointId = ids.secondPointId;
    initData.curveId = ids.curveId;
    initData.solution = solution;
    initData.doc = doc;
    initData.data = data;
    initData.parse = Document::FullLiteParse;
    initData.typeCreation = Source::FromFile;

    QVERIFY2(VToolCurveLineIntersection::Create(initData) == nullptr,
             "a parse-time creation only fills the container");
}

//---------------------------------------------------------------------------------------------------------------------
auto LengthVariable(VContainer *data) -> QSharedPointer<VCurveLength>
{
    return data->GetVariable<VCurveLength>(lengthName);
}

//---------------------------------------------------------------------------------------------------------------------
void VerifyLength(VContainer *data, qreal expected, const QString &what)
{
    const QSharedPointer<VCurveLength> length = LengthVariable(data);
    if (length.isNull())
    {
        QFAIL(qUtf8Printable(u"%1: the pattern has no variable '%2'."_s.arg(what, lengthName)));
        return;
    }

    const qreal actual = *length->GetValue();
    QVERIFY2(qAbs(actual - expected) < 0.001,
             qUtf8Printable(u"%1: the length along the curve is %2, expected %3 in the pattern unit."_s
                                .arg(what)
                                .arg(actual, 0, 'f', 4)
                                .arg(expected, 0, 'f', 4)));
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
TST_FindPoint::TST_FindPoint(QObject *parent)
    : AbstractTest(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestPointOfIntersectionCurves_data()
{
    QTest::addColumn<QVector<QPointF>>("curve1Points");
    QTest::addColumn<QVector<QPointF>>("curve2Points");
    QTest::addColumn<int>("vCross");
    QTest::addColumn<int>("hCross");
    QTest::addColumn<QPointF>("expect");

    QVector<QPointF> points1;
    QVector<QPointF> points2;

    VCrossCurvesPoint v = VCrossCurvesPoint::HighestPoint;
    HCrossCurvesPoint h = HCrossCurvesPoint::LeftmostPoint;
    QPointF p;

    QTest::newRow("Empty lists of points") << points1 << points2 << static_cast<int>(v) << static_cast<int>(h) << p;

    points1.clear();
    points1.append(QPointF(10, 10));
    points1.append(QPointF(15, 20));
    points1.append(QPointF(10, 30));

    points2.clear();
    points2.append(QPointF(30, 10));
    points2.append(QPointF(25, 20));
    points2.append(QPointF(30, 30));
    QTest::newRow("No intersections") << points1 << points2 << static_cast<int>(v) << static_cast<int>(h) << p;

    points1.clear();
    points1.append(QPointF(10, 10));
    points1.append(QPointF(20, 20));
    points1.append(QPointF(10, 30));

    points2.clear();
    points2.append(QPointF(30, 10));
    points2.append(QPointF(20, 20));
    points2.append(QPointF(30, 30));

    p = QPointF(20, 20);
    QTest::newRow("One intersection point") << points1 << points2 << static_cast<int>(v) << static_cast<int>(h) << p;

    points1.clear();
    points1.append(QPointF(10, 10));
    points1.append(QPointF(25, 20));
    points1.append(QPointF(10, 30));

    points2.clear();
    points2.append(QPointF(25, 10));
    points2.append(QPointF(15, 20));
    points2.append(QPointF(25, 30));

    p = QPointF(19, 16);

    h = HCrossCurvesPoint::LeftmostPoint;
    QTest::newRow("Two intersection points (highest point, leftmost point)") << points1 << points2
                                                                             << static_cast<int>(v)
                                                                             << static_cast<int>(h) << p;

    h = HCrossCurvesPoint::RightmostPoint;
    QTest::newRow("Two intersection points (highest point, rightmost point)") << points1 << points2
                                                                              << static_cast<int>(v)
                                                                              << static_cast<int>(h) << p;

    v = VCrossCurvesPoint::LowestPoint;
    p = QPointF(19, 24);

    h = HCrossCurvesPoint::LeftmostPoint;
    QTest::newRow("Two intersection points (lowest point, leftmost point)") << points1 << points2
                                                                            << static_cast<int>(v)
                                                                            << static_cast<int>(h) << p;

    h = HCrossCurvesPoint::RightmostPoint;
    QTest::newRow("Two intersection points (lowest point, rightmost point)") << points1 << points2
                                                                             << static_cast<int>(v)
                                                                             << static_cast<int>(h) << p;

    points1.clear();
    points1.append(QPointF(10, 10));
    points1.append(QPointF(20, 25));
    points1.append(QPointF(30, 10));

    points2.clear();
    points2.append(QPointF(10, 30));
    points2.append(QPointF(20, 15));
    points2.append(QPointF(30, 30));

    h = HCrossCurvesPoint::LeftmostPoint;
    p = QPointF(16.6667, 20);

    v = VCrossCurvesPoint::HighestPoint;
    QTest::newRow("Two intersection points (leftmost point, highest point)") << points1 << points2
                                                                             << static_cast<int>(v)
                                                                             << static_cast<int>(h) << p;

    v = VCrossCurvesPoint::LowestPoint;
    QTest::newRow("Two intersection points (leftmost point, lowest point)") << points1 << points2
                                                                            << static_cast<int>(v)
                                                                            << static_cast<int>(h) << p;

    h = HCrossCurvesPoint::RightmostPoint;
    p = QPointF(23.3333, 20);

    v = VCrossCurvesPoint::HighestPoint;
    QTest::newRow("Two intersection points (rightmost point, highest point)") << points1 << points2
                                                                              << static_cast<int>(v)
                                                                              << static_cast<int>(h) << p;

    v = VCrossCurvesPoint::LowestPoint;
    QTest::newRow("Two intersection points (rightmost point, lowest point)") << points1 << points2
                                                                             << static_cast<int>(v)
                                                                             << static_cast<int>(h) << p;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestPointOfIntersectionCurves()
{
    QFETCH(QVector<QPointF>, curve1Points);
    QFETCH(QVector<QPointF>, curve2Points);
    QFETCH(int, vCross);
    QFETCH(int, hCross);
    QFETCH(QPointF, expect);

    QPointF result;
    VToolPointOfIntersectionCurves::FindPoint(curve1Points, curve2Points,
                                              static_cast<VCrossCurvesPoint>(vCross),
                                              static_cast<HCrossCurvesPoint>(hCross), &result);

    ComparePointsDistance(result, expect, accuracyPointOnLine);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestTrueDarts_data()
{
    QTest::addColumn<QPointF>("baseLineP1");
    QTest::addColumn<QPointF>("baseLineP2");
    QTest::addColumn<QPointF>("dartP1");
    QTest::addColumn<QPointF>("dartP2");
    QTest::addColumn<QPointF>("dartP3");
    QTest::addColumn<QPointF>("expectP1");
    QTest::addColumn<QPointF>("expectP2");

    const QPointF baseLineP1(30.0, 3094.31433071);
    const QPointF baseLineP2(621.006962676, 3222.38611313);
    const QPointF dartP1(196.220708253, 3130.33451951);
    const QPointF dartP2(196.220708253, 3470.49199983);
    const QPointF dartP3(270.096578587, 3146.34349232);
    const QPointF p1(196.220708253, 3106.93562497);
    const QPointF p2(277.006407384, 3116.02492305);

    QTest::newRow("Real case") << baseLineP1 << baseLineP2 << dartP1 << dartP2 << dartP3 << p1 << p2;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestTrueDarts()
{
    QFETCH(QPointF, baseLineP1);
    QFETCH(QPointF, baseLineP2);
    QFETCH(QPointF, dartP1);
    QFETCH(QPointF, dartP2);
    QFETCH(QPointF, dartP3);
    QFETCH(QPointF, expectP1);
    QFETCH(QPointF, expectP2);

    QPointF p1;
    QPointF p2;

    VToolTrueDarts::FindPoint(baseLineP1, baseLineP2, dartP1, dartP2, dartP3, p1, p2);

    ComparePointsDistance(p1, expectP1, accuracyPointOnLine);
    ComparePointsDistance(p2, expectP2, accuracyPointOnLine);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestLineIntersectAxis_data()
{
    QTest::addColumn<QLineF>("axis");
    QTest::addColumn<QLineF>("line");
    QTest::addColumn<QPointF>("point");

    const QLineF axis(0, 0, 1, 0);
    const QLineF line(0, 1, 1, 1);
    const QPointF point(0, 0);

    QTest::newRow("Parallel lines") << axis << line << point;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestLineIntersectAxis()
{
    QFETCH(QLineF, axis);
    QFETCH(QLineF, line);
    QFETCH(QPointF, point);

    QPointF resultPoint;
    VToolLineIntersectAxis::FindPoint(axis, line, &resultPoint);

    ComparePointsDistance(resultPoint, point, accuracyPointOnLine);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestTriangle_data()
{
    QTest::addColumn<QPointF>("axisP1");
    QTest::addColumn<QPointF>("axisP2");
    QTest::addColumn<QPointF>("firstPoint");
    QTest::addColumn<QPointF>("secondPoint");
    QTest::addColumn<QPointF>("point");

    const QPointF axisP1(0, 0);
    const QPointF axisP2(0, 1);
    const QPointF firstPoint(1, 0);
    const QPointF secondPoint(1, 1);
    const QPointF point(0, 0);

    QTest::newRow("Parallel lines") << axisP1 << axisP2 << firstPoint << secondPoint << point;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestTriangle()
{
    QFETCH(QPointF, axisP1);
    QFETCH(QPointF, axisP2);
    QFETCH(QPointF, firstPoint);
    QFETCH(QPointF, secondPoint);
    QFETCH(QPointF, point);

    QPointF resultPoint;
    VToolTriangle::FindPoint(axisP1, axisP2, firstPoint, secondPoint, &resultPoint);

    ComparePointsDistance(point, resultPoint, accuracyPointOnLine);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestShoulderPoint_data()
{
    QTest::addColumn<QPointF>("p1");
    QTest::addColumn<QPointF>("p2");
    QTest::addColumn<QPointF>("pShoulder");
    QTest::addColumn<qreal>("length");
    QTest::addColumn<QPointF>("point");

    // See file <root>/src/app/share/collection/bugs/Issue_#647.val
    QTest::newRow("Value found") << QPointF(-234.5669291338583, 39.999874015748034)
                                 << QPointF(-574.724409448819, 115.5904251968504)
                                 << QPointF(-234.5669291338583, -35.590677165354336)
                                 << 566.92913385826773
                                 << QPointF(-767.2805101289953, 158.3806697924456);

    // The same file <root>/src/app/share/collection/bugs/Issue_#647.val
    // The length changed to get default value
    QPointF const p2(-574.724409448819, 115.5904251968504);
    QTest::newRow("Value not found") << QPointF(-234.5669291338583, 39.999874015748034)
                                     << p2
                                     << QPointF(-234.5669291338583, -35.590677165354336)
                                     << 75.59055118110237
                                     << p2;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestShoulderPoint()
{
    QFETCH(QPointF, p1);
    QFETCH(QPointF, p2);
    QFETCH(QPointF, pShoulder);
    QFETCH(qreal, length);
    QFETCH(QPointF, point);

    QPointF const resultPoint = VToolShoulderPoint::FindPoint(p1, p2, pShoulder, length);

    ComparePointsDistance(point, resultPoint, accuracyPointOnLine);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestCurveIntersectAxis_data()
{
    QTest::addColumn<QPointF>("basePoint");
    QTest::addColumn<qreal>("angle");
    QTest::addColumn<QVector<QPointF>>("curvePoints");
    QTest::addColumn<QPointF>("result");

    QVector<QPointF> curvePoints =
    {
        QPointF(30.0, 389.8454173228347),
        QPointF(33.41360430380303, 377.5329842829309),
        QPointF(38.88356333735831, 358.03346683620055),
        QPointF(42.732571055804584, 344.5850891640163),
        QPointF(46.76975879182068, 330.81193820645024),
        QPointF(51.0088665382775, 316.7698517299701),
        QPointF(54.3360342256197, 306.09003723760134),
        QPointF(56.61990934999518, 298.9196402662395),
        QPointF(58.96199322297076, 291.7134181587876),
        QPointF(61.3640033436553, 284.47835063605385),
        QPointF(63.82765721115766, 277.2214174188468),
        QPointF(66.35467232458672, 269.949598227975),
        QPointF(68.94676618305135, 262.669872784247),
        QPointF(71.6056562856604, 255.38922080847115),
        QPointF(74.33306013152277, 248.11462202145609),
        QPointF(77.13069521974728, 240.85305614401028),
        QPointF(80.00027904944284, 233.61150289694217),
        QPointF(82.94352911971828, 226.3969420010603),
        QPointF(85.9621629296825, 219.21635317717315),
        QPointF(89.05789797844437, 212.0767161460892),
        QPointF(92.23245176511276, 204.98501062861698),
        QPointF(95.48754178879652, 197.948216345565),
        QPointF(98.8248855486045, 190.9733130177417),
        QPointF(102.24620054364559, 184.06728036595564),
        QPointF(105.75320427302867, 177.23709811101529),
        QPointF(109.3476142358626, 170.4897459737291),
        QPointF(113.03114793125624, 163.83220367490566),
        QPointF(116.80552285831845, 157.2714509353534),
        QPointF(120.67245651615812, 150.8144674758809),
        QPointF(124.63366640388409, 144.46823301729654),
        QPointF(127.67051583651562, 139.7892775532494),
        QPointF(129.72343810820792, 136.70576556288137),
        QPointF(131.8008955306205, 133.65386691569014),
        QPointF(133.90310279114203, 130.6344540767768),
        QPointF(136.0302745771611, 127.64839951124239),
        QPointF(138.18262557606633, 124.69657568418802),
        QPointF(140.3603704752463, 121.77985506071471),
        QPointF(142.56372396208963, 118.89911010592354),
        QPointF(144.79290072398493, 116.05521328491558),
        QPointF(147.04811544832083, 113.24903706279188),
        QPointF(149.3295828224859, 110.48145390465352),
        QPointF(151.63751753386873, 107.75333627560153),
        QPointF(153.97213426985797, 105.06555664073699),
        QPointF(156.33364771784224, 102.41898746516097),
        QPointF(158.72227256521015, 99.81450121397455),
        QPointF(161.13822349935026, 97.25297035227874),
        QPointF(163.5817152076512, 94.73526734517463),
        QPointF(166.0529623775016, 92.2622646577633),
        QPointF(168.55217969629004, 89.83483475514578),
        QPointF(171.07958185140512, 87.45385010242313),
        QPointF(173.63538353023552, 85.12018316469644),
        QPointF(176.21979942016975, 82.83470640706676),
        QPointF(178.8330442085965, 80.59829229463514),
        QPointF(181.47533258290434, 78.4118132925027),
        QPointF(184.1468792304819, 76.2761418657704),
        QPointF(186.84789883871775, 74.1921504795394),
        QPointF(189.5786060950005, 72.1607115989107),
        QPointF(192.33921568671883, 70.1826976889854),
        QPointF(195.12994230126128, 68.25898121486452),
        QPointF(197.95100062601648, 66.39043464164916),
        QPointF(200.80260534837305, 64.57793043444039),
        QPointF(203.68497115571955, 62.82234105833922),
        QPointF(206.59831273544458, 61.12453897844675),
        QPointF(209.54284477493684, 59.48539665986404),
        QPointF(212.51878196158492, 57.90578656769215),
        QPointF(215.52633898277736, 56.38658116703215),
        QPointF(218.5657305259028, 54.92865292298508),
        QPointF(221.63717127834985, 53.532874300652026),
        QPointF(224.74087592750715, 52.20011776513403),
        QPointF(227.8770591607633, 50.93125578153217),
        QPointF(231.04593566550685, 49.727160814947496),
        QPointF(234.24772012912646, 48.588705330481076),
        QPointF(237.48262723901072, 47.51676179323398),
        QPointF(240.75087168254825, 46.51220266830725),
        QPointF(244.05266814712766, 45.57590042080197),
        QPointF(247.38823132013755, 44.708727515819184),
        QPointF(250.75777588896653, 43.911556418459966),
        QPointF(254.1615165410032, 43.18525959382538),
        QPointF(257.5996679636362, 42.53070950701647),
        QPointF(261.07244484425416, 41.94877862313432),
        QPointF(264.5800618702456, 41.44033940727998),
        QPointF(268.12273372899915, 41.006264324554515),
        QPointF(271.7006751079034, 40.64742584005899),
        QPointF(275.3141006943471, 40.36469641889447),
        QPointF(278.96322517571866, 40.15894852616201),
        QPointF(282.6482632394068, 40.03105462696267),
        QPointF(284.5058267716535, 39.999874015748034),
        QPointF(286.36444088974866, 39.98048479378051),
        QPointF(290.06193824498285, 39.99342662697727),
        QPointF(293.73568583217656, 40.06802832189854),
        QPointF(297.38560286144866, 40.20384046650693),
        QPointF(301.0116085429178, 40.40041364876503),
        QPointF(304.6136220867028, 40.65729845663546),
        QPointF(308.1915627029223, 40.974045478080825),
        QPointF(311.7453496016951, 41.35020530106372),
        QPointF(315.27490199314, 41.785328513546744),
        QPointF(318.7801390873757, 42.2789657034925),
        QPointF(322.2609800945208, 42.8306674588636),
        QPointF(325.7173442246942, 43.43998436762264),
        QPointF(329.14915068801463, 44.10646701773223),
        QPointF(332.5563186946008, 44.82966599715496),
        QPointF(335.93876745457146, 45.60913189385346),
        QPointF(339.2964161780453, 46.44441529579029),
        QPointF(342.62918407514115, 47.335066790928096),
        QPointF(345.93699035597774, 48.280636967229455),
        QPointF(349.2197542306738, 49.28067641265699),
        QPointF(352.47739490934805, 50.33473571517328),
        QPointF(355.7098316021192, 51.44236546274095),
        QPointF(358.9169835191061, 52.603116243322596),
        QPointF(362.0987698704274, 53.816538644880815),
        QPointF(365.2551098662019, 55.08218325537821),
        QPointF(368.3859227165484, 56.399600662777395),
        QPointF(371.4911276315854, 57.76834145504097),
        QPointF(374.5706438214319, 59.18795622013153),
        QPointF(377.6243904962065, 60.65799554601169),
        QPointF(380.65228686602796, 62.178010020644045),
        QPointF(383.65425214101515, 63.74755023199119),
        QPointF(386.6302055312866, 65.36616676801576),
        QPointF(389.5800662469612, 67.03341021668032),
        QPointF(392.5037534981577, 68.7488311659475),
        QPointF(395.4011864949948, 70.51198020377987),
        QPointF(398.27228444759123, 72.32240791814007),
        QPointF(401.11696656606574, 74.1796648969907),
        QPointF(403.93515206053706, 76.08330172829434),
        QPointF(406.72676014112403, 78.0328690000136),
        QPointF(409.4917100179452, 80.02791730011108),
        QPointF(412.2299209011194, 82.06799721654943),
        QPointF(414.9413120007655, 84.15265933729117),
        QPointF(417.62580252700207, 86.28145425029896),
        QPointF(420.28331168994794, 88.45393254353542),
        QPointF(422.9137586997218, 90.66964480496313),
        QPointF(425.5170627664425, 92.92814162254464),
        QPointF(428.09314310022864, 95.22897358424262),
        QPointF(430.6419189111992, 97.57169127801969),
        QPointF(433.1633094094726, 99.95584529183839),
        QPointF(435.6572338051678, 102.38098621366132),
        QPointF(438.1236113084035, 104.84666463145113),
        QPointF(440.5623611292983, 107.35243113317043),
        QPointF(442.97340247797115, 109.89783630678178),
        QPointF(445.3566545645407, 112.48243074024779),
        QPointF(447.7120365991257, 115.10576502153111),
        QPointF(450.03946779184486, 117.7673897385943),
        QPointF(452.33886735281703, 120.46685547939998),
        QPointF(454.61015449216075, 123.20371283191074),
        QPointF(456.853248419995, 125.97751238408917),
        QPointF(459.0680683464384, 128.7878047238979),
        QPointF(461.2545334816097, 131.63414043929953),
        QPointF(463.41256303562767, 134.51607011825666),
        QPointF(465.542076218611, 137.4331443487319),
        QPointF(467.64299224067844, 140.3849137186878),
        QPointF(469.7152303119488, 143.3709288160871),
        QPointF(471.7587096425408, 146.39074022889218),
        QPointF(473.7733494425731, 149.44389854506585),
        QPointF(475.7590689221645, 152.52995435257066),
        QPointF(477.7157872914338, 155.64845823936915),
        QPointF(479.6434237604996, 158.79896079342402),
        QPointF(481.54189753948083, 161.98101260269775),
        QPointF(483.4111278384961, 165.19416425515303),
        QPointF(485.2510338676642, 168.43796633875246),
        QPointF(487.06153483710386, 171.71196944145862),
        QPointF(488.8425499569338, 175.0157241512341),
        QPointF(490.5939984372728, 178.34878105604156),
        QPointF(492.3157994882395, 181.71069074384357),
        QPointF(494.0078723199529, 185.10100380260266),
        QPointF(495.6701361425315, 188.51927082028155),
        QPointF(497.302510166094, 191.9650423848428),
        QPointF(498.9049136007594, 195.43786908424903),
        QPointF(500.4772656566462, 198.93730150646275),
        QPointF(502.0194855438733, 202.46289023944666),
        QPointF(503.5314924725593, 206.01418587116336),
        QPointF(505.01320565282316, 209.59073898957544),
        QPointF(507.18260988245254, 214.99892662134033),
        QPointF(509.9633042738714, 222.29818483388794),
        QPointF(512.6213694537385, 229.69038357654387),
        QPointF(515.1561591030039, 237.17192755300903),
        QPointF(517.5670269026173, 244.73922146698413),
        QPointF(519.8533265335291, 252.38867002217006),
        QPointF(522.0144116766887, 260.1166779222676),
        QPointF(524.0496360130464, 267.91964987097765),
        QPointF(525.958353223552, 275.79399057200106),
        QPointF(527.7399169891553, 283.7361047290385),
        QPointF(529.3936809908065, 291.742397045791),
        QPointF(530.9189989094555, 299.80927222595915),
        QPointF(532.315224426052, 307.9331349732439),
        QPointF(533.5817112215462, 316.1103899913461),
        QPointF(534.717812976888, 324.3374419839666),
        QPointF(535.7228833730273, 332.61069565480614),
        QPointF(536.596276090914, 340.9265557075656),
        QPointF(537.3373448114982, 349.28142684594576),
        QPointF(537.9454432157295, 357.6717137736474),
        QPointF(538.4199249845582, 366.09382119437157),
        QPointF(538.7601437989341, 374.5441538118188),
        QPointF(538.9654533398071, 383.0191163296901),
        QPointF(539.011653543307, 387.2655118110236)
    };

    QPointF basePoint(283.4328705040981, 238.94051381477158);

    // See file <root>/src/app/share/collection/bugs/Issue_#773.val
    QTest::newRow("Angle 0 degree") << basePoint
                                    << 0.0
                                    << curvePoints
                                    << QPointF(515.7196136713028, 238.94051381477158);

    QTest::newRow("Angle 180 degree") << basePoint
                                      << 180.0
                                      << curvePoints
                                      << QPointF(77.88857126235962, 238.94051381477158);

    QTest::newRow("Ignore base point") << QPointF(77.88857126235962, 238.94051381477158)
                                       << 25.625900000000001
                                       << curvePoints
                                       << QPointF(409.3497137398903, 79.93480159739616);

    curvePoints =
    {
        QPointF(4320.9312, 40.00003200000003),
        QPointF(4320.680365481579, 20.177606660541247),
        QPointF(4319.93188316558, 0.4788538670297253),
        QPointF(4318.6917849109, -19.090194521637265),
        QPointF(4316.966102576437, -38.52350664656246),
        QPointF(4314.760868021088, -57.81505064884859),
        QPointF(4312.082113103751, -76.95879466959839),
        QPointF(4308.935869683322, -95.9487068499146),
        QPointF(4305.3281696187, -114.77875533089994),
        QPointF(4301.265044768779, -133.44290825365715),
        QPointF(4296.752526992461, -151.935133759289),
        QPointF(4291.796648148639, -170.24939998889818),
        QPointF(4286.403440096212, -188.37967508358741),
        QPointF(4274.329163801132, -224.06412443261712),
        QPointF(4260.5779529783995, -258.9402269351999),
        QPointF(4245.198062499192, -292.95972772015773),
        QPointF(4228.237747234687, -326.0743719163124),
        QPointF(4209.745262056063, -358.23590465248583),
        QPointF(4189.7688618345, -389.3960710574999),
        QPointF(4168.356801441173, -419.5066162601765),
        QPointF(4145.557335747262, -448.5192853893374),
        QPointF(4121.418719623945, -476.3858235738046),
        QPointF(4095.9892079424, -503.05797594239993),
        QPointF(4069.3170555738043, -528.4874876239452),
        QPointF(4041.450517389337, -552.6261037472624),
        QPointF(4012.4378482601765, -575.4255694411734),
        QPointF(3982.3273030574996, -596.8376298344999),
        QPointF(3951.1671366524856, -616.814030056064),
        QPointF(3919.0056039163123, -635.3065152346874),
        QPointF(3885.8909597201578, -652.2668304991922),
        QPointF(3851.8714589352, -667.6467209784),
        QPointF(3816.9953564326165, -681.3979318011327),
        QPointF(3781.310907083587, -693.4722080962125),
        QPointF(3763.1806319888983, -698.8654161486393),
        QPointF(3744.866365759289, -703.821294992461),
        QPointF(3726.374140253657, -708.3338127687805),
        QPointF(3707.7099873309, -712.3969376187001),
        QPointF(3688.879938849914, -716.0046376833229),
        QPointF(3669.8900266695982, -719.1508811037517),
        QPointF(3650.7462826488486, -721.8296360210888),
        QPointF(3631.4547386465624, -724.0348705764375),
        QPointF(3612.021426521637, -725.7605529109002),
        QPointF(3592.45237813297, -727.0006511655797),
        QPointF(3572.7536253394587, -727.7491334815787),
        QPointF(3552.9312, -727.999968),
        QPointF(3533.1087746605413, -727.7491334815787),
        QPointF(3513.41002186703, -727.0006511655797),
        QPointF(3493.840973478363, -725.7605529109002),
        QPointF(3474.4076613534376, -724.0348705764375),
        QPointF(3455.1161173511514, -721.8296360210888),
        QPointF(3435.9723733304018, -719.1508811037517),
        QPointF(3416.982461150086, -716.0046376833229),
        QPointF(3398.1524126691, -712.3969376187001),
        QPointF(3379.488259746343, -708.3338127687805),
        QPointF(3360.996034240711, -703.821294992461),
        QPointF(3342.6817680111017, -698.8654161486393),
        QPointF(3324.551492916413, -693.4722080962125),
        QPointF(3288.8670435673835, -681.3979318011327),
        QPointF(3253.9909410648, -667.6467209784),
        QPointF(3219.971440279842, -652.2668304991922),
        QPointF(3186.8567960836876, -635.3065152346874),
        QPointF(3154.6952633475144, -616.814030056064),
        QPointF(3123.5350969425003, -596.8376298344999),
        QPointF(3093.4245517398235, -575.4255694411734),
        QPointF(3064.411882610663, -552.6261037472624),
        QPointF(3036.5453444261957, -528.4874876239452),
        QPointF(3009.8731920576, -503.05797594239993),
        QPointF(2984.443680376055, -476.3858235738046),
        QPointF(2960.305064252738, -448.5192853893374),
        QPointF(2937.505598558827, -419.5066162601765),
        QPointF(2916.0935381655004, -389.3960710574999),
        QPointF(2896.1171379439365, -358.23590465248583),
        QPointF(2877.624652765313, -326.0743719163124),
        QPointF(2860.664337500808, -292.95972772015773),
        QPointF(2845.2844470216, -258.9402269351999),
        QPointF(2831.5332361988667, -224.06412443261712),
        QPointF(2819.458959903787, -188.37967508358741),
        QPointF(2814.0657518513603, -170.24939998889818),
        QPointF(2809.109873007539, -151.935133759289),
        QPointF(2804.59735523122, -133.44290825365715),
        QPointF(2800.5342303813, -114.77875533089994),
        QPointF(2796.9265303166767, -95.9487068499146),
        QPointF(2793.780286896248, -76.95879466959839),
        QPointF(2791.101531978911, -57.81505064884859),
        QPointF(2788.8962974235624, -38.52350664656246),
        QPointF(2787.1706150890996, -19.090194521637265),
        QPointF(2785.93051683442, 0.4788538670297253),
        QPointF(2785.1820345184215, 20.177606660541247),
        QPointF(2784.9312, 40.00003200000003),
        QPointF(2785.1820345184215, 59.82245733945882),
        QPointF(2785.93051683442, 79.52121013297034),
        QPointF(2787.1706150890996, 99.09025852163734),
        QPointF(2788.8962974235624, 118.52357064656252),
        QPointF(2791.101531978911, 137.81511464884863),
        QPointF(2793.780286896248, 156.95885866959844),
        QPointF(2796.9265303166767, 175.9487708499147),
        QPointF(2800.5342303813, 194.77881933090003),
        QPointF(2804.59735523122, 213.44297225365725),
        QPointF(2809.109873007539, 231.93519775928905),
        QPointF(2814.0657518513603, 250.24946398889824),
        QPointF(2819.458959903787, 268.3797390835875),
        QPointF(2831.5332361988667, 304.06418843261713),
        QPointF(2845.2844470216, 338.9402909352),
        QPointF(2860.664337500808, 372.9597917201578),
        QPointF(2877.624652765313, 406.07443591631244),
        QPointF(2896.1171379439365, 438.2359686524859),
        QPointF(2916.0935381655004, 469.3961350575),
        QPointF(2937.505598558827, 499.50668026017655),
        QPointF(2960.305064252738, 528.5193493893374),
        QPointF(2984.443680376055, 556.3858875738047),
        QPointF(3009.8731920576, 583.0580399424),
        QPointF(3036.5453444261957, 608.4875516239453),
        QPointF(3064.411882610663, 632.6261677472625),
        QPointF(3093.4245517398235, 655.4256334411734),
        QPointF(3123.5350969425003, 676.8376938345),
        QPointF(3154.6952633475144, 696.814094056064),
        QPointF(3186.8567960836876, 715.3065792346874),
        QPointF(3219.971440279842, 732.2668944991923),
        QPointF(3253.9909410648, 747.6467849784001),
        QPointF(3288.8670435673835, 761.3979958011328),
        QPointF(3324.551492916413, 773.4722720962126),
        QPointF(3342.6817680111017, 778.8654801486393),
        QPointF(3360.996034240711, 783.8213589924611),
        QPointF(3379.488259746343, 788.3338767687806),
        QPointF(3398.1524126691, 792.3970016187002),
        QPointF(3416.982461150086, 796.004701683323),
        QPointF(3435.9723733304018, 799.1509451037517),
        QPointF(3455.1161173511514, 801.8297000210889),
        QPointF(3474.4076613534376, 804.0349345764375),
        QPointF(3493.840973478363, 805.7606169109002),
        QPointF(3513.41002186703, 807.0007151655798),
        QPointF(3533.1087746605413, 807.7491974815788),
        QPointF(3552.9312, 808.000032),
        QPointF(3572.7536253394587, 807.7491974815788),
        QPointF(3592.45237813297, 807.0007151655798),
        QPointF(3612.021426521637, 805.7606169109002),
        QPointF(3631.4547386465624, 804.0349345764375),
        QPointF(3650.7462826488486, 801.8297000210889),
        QPointF(3669.8900266695982, 799.1509451037517),
        QPointF(3688.879938849914, 796.004701683323),
        QPointF(3707.7099873309, 792.3970016187002),
        QPointF(3726.374140253657, 788.3338767687806),
        QPointF(3744.866365759289, 783.8213589924611),
        QPointF(3763.1806319888983, 778.8654801486393),
        QPointF(3781.310907083587, 773.4722720962126),
        QPointF(3816.9953564326165, 761.3979958011328),
        QPointF(3851.8714589352, 747.6467849784001),
        QPointF(3885.8909597201578, 732.2668944991923),
        QPointF(3919.0056039163123, 715.3065792346874),
        QPointF(3951.1671366524856, 696.814094056064),
        QPointF(3982.3273030574996, 676.8376938345),
        QPointF(4012.4378482601765, 655.4256334411734),
        QPointF(4041.450517389337, 632.6261677472625),
        QPointF(4069.3170555738043, 608.4875516239453),
        QPointF(4095.9892079424, 583.0580399424),
        QPointF(4121.418719623945, 556.3858875738047),
        QPointF(4145.557335747262, 528.5193493893374),
        QPointF(4168.356801441173, 499.50668026017655),
        QPointF(4189.7688618345, 469.3961350575),
        QPointF(4209.745262056063, 438.2359686524859),
        QPointF(4228.237747234687, 406.07443591631244),
        QPointF(4245.198062499192, 372.9597917201578),
        QPointF(4260.5779529783995, 338.9402909352),
        QPointF(4274.329163801132, 304.06418843261713),
        QPointF(4286.403440096212, 268.3797390835875),
        QPointF(4291.796648148639, 250.24946398889824),
        QPointF(4296.752526992461, 231.93519775928905),
        QPointF(4301.265044768779, 213.44297225365725),
        QPointF(4305.3281696187, 194.77881933090003),
        QPointF(4308.935869683322, 175.9487708499147),
        QPointF(4312.082113103751, 156.95885866959844),
        QPointF(4314.760868021088, 137.81511464884863),
        QPointF(4316.966102576437, 118.52357064656252),
        QPointF(4318.6917849109, 99.09025852163734),
        QPointF(4319.93188316558, 79.52121013297034),
        QPointF(4320.680365481579, 59.82245733945882),
        QPointF(4320.9312, 40.00003200000003)
    };

    basePoint = QPointF(3552.9312, 40.000032000000004);

    // See file <root>/src/app/share/collection/bugs/Issue_#963.val
    QTest::newRow("Angle 135") << basePoint
                               << 135.0
                               << curvePoints
                               << QPointF(3009.8731920575547, -503.0579759423524);

    QTest::newRow("Angle 315") << basePoint
                               << 315.0
                               << curvePoints
                               << QPointF(4095.9892079424453, 583.0580399423525);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestCurveIntersectAxis()
{
    QFETCH(QPointF, basePoint);
    QFETCH(qreal, angle);
    QFETCH(QVector<QPointF>, curvePoints);
    QFETCH(QPointF, result);

    QPointF resultPoint;
    VToolCurveIntersectAxis::FindPoint(basePoint, angle, curvePoints, &resultPoint);

    ComparePointsDistance(resultPoint, result, accuracyPointOnLine);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestCurveLineIntersection_data()
{
    QTest::addColumn<QVector<QPointF>>("curvePoints");
    QTest::addColumn<QPointF>("lineP1");
    QTest::addColumn<QPointF>("lineP2");
    QTest::addColumn<int>("solution");
    QTest::addColumn<QPointF>("expect");
    QTest::addColumn<bool>("expectedResult");

    QVector<QPointF> zigzag;
    zigzag.append(QPointF(0, 10));
    zigzag.append(QPointF(10, -10));
    zigzag.append(QPointF(20, 10));

    // The infinite line through lineP1 and lineP2 is the X axis, the polyline crosses it twice, in the order the
    // polyline is walked.
    QTest::newRow("First solution") << zigzag << QPointF(0, 0) << QPointF(1, 0) << 1 << QPointF(5, 0) << true;
    QTest::newRow("Second solution") << zigzag << QPointF(0, 0) << QPointF(1, 0) << 2 << QPointF(15, 0) << true;
    QTest::newRow("Line direction does not reorder solutions")
        << zigzag << QPointF(1, 0) << QPointF(0, 0) << 2 << QPointF(15, 0) << true;
    QTest::newRow("Solution out of range") << zigzag << QPointF(0, 0) << QPointF(1, 0) << 3 << QPointF() << false;

    QVector<QPointF> above;
    above.append(QPointF(0, 10));
    above.append(QPointF(20, 10));
    QTest::newRow("No intersection") << above << QPointF(0, 0) << QPointF(1, 0) << 1 << QPointF() << false;

    QVector<QPointF> empty;
    QTest::newRow("Empty curve") << empty << QPointF(0, 0) << QPointF(1, 0) << 1 << QPointF() << false;
}

//---------------------------------------------------------------------------------------------------------------------
void TST_FindPoint::TestCurveLineIntersection()
{
    QFETCH(QVector<QPointF>, curvePoints);
    QFETCH(QPointF, lineP1);
    QFETCH(QPointF, lineP2);
    QFETCH(int, solution);
    QFETCH(QPointF, expect);
    QFETCH(bool, expectedResult);

    const QLineF line(lineP1, lineP2);

    const QVector<QPointF> solutions = VToolCurveLineIntersection::FindSolutions(curvePoints, line);
    QPointF resultPoint;
    const bool result = VToolCurveLineIntersection::FindPoint(curvePoints, line, solution, &resultPoint);

    QCOMPARE(result, expectedResult);
    if (expectedResult)
    {
        ComparePointsDistance(resultPoint, expect, accuracyPointOnLine);
        QCOMPARE(solutions.size(), 2);
    }
    else
    {
        QVERIFY(resultPoint.isNull());
    }
}

//---------------------------------------------------------------------------------------------------------------------
// A formula needs the length from the start of the curve to the point the tool makes. The line cuts the arc so
// that the crossings sit ten degrees either side of its middle, and both numbers follow from the radius alone.
void TST_FindPoint::CurveLineIntersectionLengthIsTheArcLength()
{
    Unit const unit = PatternUnit();
    VContainer data(nullptr, &unit, VContainer::UniqueNamespace());
    TestDoc doc;

    ArcAndLine ids;
    AddArcAndLine(&data, &doc, arcRadius, arcStartAngle, arcEndAngle, lineSpread, &ids);

    CreateIntersection(&data, &doc, ids, 1);

    QVERIFY2(data.DataVariables()->find(lengthName) != nullptr, "the point A5 has no length variable");

    const QSharedPointer<VCurveLength> length = LengthVariable(&data);
    QVERIFY(not length.isNull());
    QCOMPARE(length->GetName(), lengthName);
    QCOMPARE(static_cast<int>(length->GetType()), static_cast<int>(VarType::CurveLength));

    const QString curveName = data.GeometricObject<VAbstractCurve>(ids.curveId)->name();
    QVERIFY2(length->GetDescription().contains(curveName),
             qUtf8Printable(u"the variables list has to name the curve: "_s + length->GetDescription()));
    QVERIFY2(length->GetDescription().contains(QStringLiteral("A5")),
             qUtf8Printable(u"the variables list has to name the point: "_s + length->GetDescription()));

    VerifyLength(&data, ExpectedLength(arcRadius, arcHalfSweep - lineSpread), u"the crossing nearest the start"_s);

    CreateIntersection(&data, &doc, ids, 2);
    VerifyLength(&data, ExpectedLength(arcRadius, arcHalfSweep + lineSpread), u"the crossing further along"_s);
}

//---------------------------------------------------------------------------------------------------------------------
// The variable is derived, not stored: a parse after the line moved gives the new length.
void TST_FindPoint::CurveLineIntersectionLengthFollowsTheLine()
{
    Unit const unit = PatternUnit();
    VContainer data(nullptr, &unit, VContainer::UniqueNamespace());
    TestDoc doc;

    ArcAndLine ids;
    AddArcAndLine(&data, &doc, arcRadius, arcStartAngle, arcEndAngle, lineSpread, &ids);

    CreateIntersection(&data, &doc, ids, 1);
    VerifyLength(&data, ExpectedLength(arcRadius, arcHalfSweep - lineSpread), u"before the line moved"_s);
    const qreal before = *LengthVariable(&data)->GetValue();

    SetLine(&data, ids, movedLineSpread);
    CreateIntersection(&data, &doc, ids, 1);

    VerifyLength(&data, ExpectedLength(arcRadius, arcHalfSweep - movedLineSpread), u"the line moved"_s);
    QVERIFY2(qAbs(before - *LengthVariable(&data)->GetValue()) > 0.001, "the moved line changed nothing");

    CreateIntersection(&data, &doc, ids, 2);
    VerifyLength(&data, ExpectedLength(arcRadius, arcHalfSweep + movedLineSpread), u"the moved line, further along"_s);
}

//---------------------------------------------------------------------------------------------------------------------
// Another tool reads the variable by name, the way any formula does.
void TST_FindPoint::CurveLineIntersectionLengthInAFormula()
{
    Unit const unit = PatternUnit();
    VContainer data(nullptr, &unit, VContainer::UniqueNamespace());
    TestDoc doc;

    ArcAndLine ids;
    AddArcAndLine(&data, &doc, arcRadius, arcStartAngle, arcEndAngle, lineSpread, &ids);
    CreateIntersection(&data, &doc, ids, 1);

    const QSharedPointer<VCurveLength> length = LengthVariable(&data);
    QVERIFY(not length.isNull());
    const qreal expected = *length->GetValue();

    // A line of exactly that length, laid out from P1 along the X axis.
    VToolEndLineInitData initData;
    initData.id = intersectionId + 1;
    initData.name = QStringLiteral("A6");
    initData.formulaLength = lengthName;
    initData.formulaAngle = QStringLiteral("0");
    initData.basePointId = ids.firstPointId;
    initData.data = &data;
    initData.doc = &doc;
    initData.parse = Document::FullLiteParse;
    initData.typeCreation = Source::FromFile;
    QVERIFY2(VToolEndLine::Create(initData) == nullptr, "a parse-time creation only fills the container");

    const QSharedPointer<VPointF> base = data.GeometricObject<VPointF>(ids.firstPointId);
    const QSharedPointer<VPointF> end = data.GeometricObject<VPointF>(initData.id);
    const qreal drawn = FromPixel(QLineF(static_cast<QPointF>(*base), static_cast<QPointF>(*end)).length(), unit);
    QVERIFY2(qAbs(drawn - expected) < 0.001,
             qUtf8Printable(u"the formula gave a line of %1, expected %2 in the pattern unit."_s
                                .arg(drawn, 0, 'f', 4)
                                .arg(expected, 0, 'f', 4)));
}

//---------------------------------------------------------------------------------------------------------------------
// A saved pattern keeps the ids and the solution, never the length, and a reload makes the number again from the
// curve. The writer lives in the application, which this test does not link, so the element is written in the
// shape VToolCurveLineIntersection::SaveOptions produces and read the way ReadToolAttributes reads it.
void TST_FindPoint::CurveLineIntersectionLengthComesBackFromTheFile()
{
    Unit const unit = PatternUnit();
    VContainer data(nullptr, &unit, VContainer::UniqueNamespace());
    TestDoc doc;

    ArcAndLine ids;
    AddArcAndLine(&data, &doc, arcRadius, arcStartAngle, arcEndAngle, lineSpread, &ids);
    CreateIntersection(&data, &doc, ids, 1);

    const qreal before = *LengthVariable(&data)->GetValue();

    const QString element = QStringLiteral("<point id=\"%1\" type=\"%2\" name=\"A5\" p1Line=\"%3\" "
                                           "p2Line=\"%4\" curve=\"%5\" solution=\"1\" mx=\"0\" my=\"0\" "
                                           "showLabel=\"true\"/>")
                                .arg(intersectionId)
                                .arg(VToolCurveLineIntersection::ToolType)
                                .arg(ids.firstPointId)
                                .arg(ids.secondPointId)
                                .arg(ids.curveId);

    QVERIFY2(not element.contains(lengthName), "the length has no business being in the file");

    const auto attribute = [&element](const QString &name)
    { return QRegularExpression(name + u"=\"([^\"]*)\""_s).match(element).captured(1); };

    // The reload: a new container with the same objects, and a tool made from the attributes alone.
    VContainer reloaded(nullptr, &unit, VContainer::UniqueNamespace());
    TestDoc reloadedDoc;
    ArcAndLine reloadedIds;
    AddArcAndLine(&reloaded, &reloadedDoc, arcRadius, arcStartAngle, arcEndAngle, lineSpread, &reloadedIds);
    QCOMPARE(reloadedIds.firstPointId, ids.firstPointId);
    QCOMPARE(reloadedIds.secondPointId, ids.secondPointId);
    QCOMPARE(reloadedIds.curveId, ids.curveId);

    ArcAndLine fromFile;
    fromFile.firstPointId = attribute(QStringLiteral("p1Line")).toUInt();
    fromFile.secondPointId = attribute(QStringLiteral("p2Line")).toUInt();
    fromFile.curveId = attribute(QStringLiteral("curve")).toUInt();
    CreateIntersection(&reloaded, &reloadedDoc, fromFile, attribute(QStringLiteral("solution")).toInt());

    QVERIFY(not LengthVariable(&reloaded).isNull());
    QCOMPARE(*LengthVariable(&reloaded)->GetValue(), before);
}
