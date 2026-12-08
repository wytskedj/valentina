/************************************************************************
 **
 **  @file   tst_vgradedsizesengine.cpp
 **  @author Valentina project
 **  @date   8 12, 2025
 **
 **  @brief
 **  @copyright
 **  This source code is part of the Valentina project, a pattern making
 **  program, whose allow create and modeling patterns of clothing.
 **  Copyright (C) 2025 Valentina project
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

#include "tst_vgradedsizesengine.h"

#include "../../app/valentina/graded/vgradedsizesengine.h"

#include "../../libs/vformat/vsizechart.h"

#include <QtTest>

namespace
{
//---------------------------------------------------------------------------------------------------------------------
// A chart as the maintainer's own looks after the columns were renamed: A to C, and no 32 anywhere.
void FillChart(VSizeChart &chart)
{
    chart.AddSize(QStringLiteral("A"));
    chart.AddSize(QStringLiteral("B"));
    chart.AddSize(QStringLiteral("C"));
    chart.AddRow(QStringLiteral("tw"), QStringLiteral("Width"));
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("A"), 59.5);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("B"), 63.5);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("C"), 67.5);
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
TST_VGradedSizesEngine::TST_VGradedSizesEngine(QObject *parent)
  : QObject(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
// Before this, the chosen sizes A B C were found in the chart and the run went ahead: the geometry came back
// without one line for 32, the overlay had nothing to line the sizes up on, and the window answered with a legend
// over an empty drawing.
void TST_VGradedSizesEngine::TheOwnColumnIsJudgedFirst()
{
    VSizeChart chart(Unit::Cm);
    FillChart(chart);

    const QString verdict = VGradedSizes::CheckSizes(chart, {QStringLiteral("A"), QStringLiteral("B")},
                                                     QStringLiteral("32"), QStringLiteral("maattabel rok.vszc"));
    qInfo("%s", qUtf8Printable(verdict));

    QVERIFY2(not verdict.isEmpty(), "The chart lost the pattern's own column, so grading cannot start.");
    QVERIFY2(verdict.contains(QStringLiteral("32")), "The message has to name the column the pattern sits on.");
    QVERIFY2(verdict.contains(QStringLiteral("maattabel rok.vszc")), "The message has to name the chart.");
    QVERIFY2(verdict.contains(QStringLiteral("A, B, C")), "The message has to say which columns the chart has.");
    QVERIFY2(verdict.section(u'\n', 0, 0).size() < verdict.size(), "The chart's columns are the second line.");

    // With the own column in place, and every row filled for the chosen sizes, nothing is refused.
    QVERIFY(VGradedSizes::CheckSizes(chart, {QStringLiteral("A"), QStringLiteral("B")}, QStringLiteral("A")).isEmpty());
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedSizesEngine::NoColumnMeansNoVerdict()
{
    VSizeChart chart(Unit::Cm);
    FillChart(chart);

    QVERIFY(VGradedSizes::CheckSizes(chart, {QStringLiteral("A")}, QString()).isEmpty());
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VGradedSizesEngine::AMissingRowIsStillRefused()
{
    VSizeChart chart(Unit::Cm);
    FillChart(chart);
    QVERIFY(chart.AddRow(QStringLiteral("th"), QStringLiteral("Height")));
    chart.SetValue(QStringLiteral("th"), QStringLiteral("A"), 100);
    chart.SetValue(QStringLiteral("th"), QStringLiteral("B"), 102);
    QVERIFY(not chart.HasValue(QStringLiteral("th"), QStringLiteral("C")));

    const QString missing = VGradedSizes::CheckSizes(chart, {QStringLiteral("A"), QStringLiteral("B")},
                                                     QStringLiteral("A"));
    qInfo("%s", qUtf8Printable(missing));
    // C has no th, but C is not a chosen size: only what will be drawn is judged.
    QVERIFY2(missing.isEmpty(), "A size nobody chose is not judged, however empty its rows are.");

    const QString refused = VGradedSizes::CheckSizes(chart, {QStringLiteral("C")}, QStringLiteral("A"));
    qInfo("%s", qUtf8Printable(refused));
    QVERIFY2(refused.contains(QStringLiteral("'C'")), "A chosen size with a row it cannot fill is refused.");
    QVERIFY2(refused.contains(QStringLiteral("th")), "The message names the row without a value.");
}
