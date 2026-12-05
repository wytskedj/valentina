/************************************************************************
 **
 **  @file   tst_vsizechart.cpp
 **  @author Valentina project
 **  @date   24 5, 2025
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

#include "tst_vsizechart.h"

#include "../ifc/xml/vdomdocument.h"
#include "../ifc/xml/vsizechartconverter.h"
#include "../ifc/xml/vvitconverter.h"
#include "../ifc/xml/vvstconverter.h"
#include "../vformat/vmeasurements.h"
#include "../vformat/vsizechart.h"
#include "../vpatterndb/calculator.h"
#include "../vpatterndb/variables/vmeasurement.h"
#include "../vpatterndb/vcontainer.h"

#include <QElapsedTimer>
#include <QSharedPointer>
#include <QTemporaryFile>
#include <QtTest>

#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
#include "../vmisc/compatibility.h"
#endif

using namespace Qt::Literals::StringLiterals;

namespace
{
//---------------------------------------------------------------------------------------------------------------------
auto SaveChart(VSizeChart *chart) -> QString
{
    QTemporaryFile file;
    if (not file.open())
    {
        return {};
    }

    const QString fileName = file.fileName();
    file.close();
    file.remove();

    QString error;
    if (not chart->SaveDocument(fileName, error))
    {
        qWarning("%s", qUtf8Printable(error));
        return {};
    }

    return fileName;
}

//---------------------------------------------------------------------------------------------------------------------
auto LoadChart(const QString &fileName) -> QSharedPointer<VSizeChart>
{
    auto chart = QSharedPointer<VSizeChart>::create();
    chart->setXMLContent(fileName);
    return chart;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
TST_VSizeChart::TST_VSizeChart(QObject *parent)
  : QObject(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::RoundTrip()
{
    VSizeChart chart(Unit::Cm);

    QVERIFY(chart.AddSize(QStringLiteral("38")));
    QVERIFY(chart.AddSize(QStringLiteral("40")));
    QVERIFY(not chart.AddSize(QStringLiteral("38"))); // duplicate header

    QVERIFY(chart.AddRow(QStringLiteral("bust"), QStringLiteral("Bust")));
    QVERIFY(chart.AddRow(QStringLiteral("waist"), QStringLiteral("Waist"), QStringLiteral("bust - 12")));
    QVERIFY(chart.AddRow(QStringLiteral("hips")));
    QVERIFY(not chart.AddRow(QStringLiteral("bust"))); // duplicate name
    QVERIFY(not chart.AddRow(QStringLiteral("2bust"))); // a name cannot start with a digit

    chart.SetValue(QStringLiteral("bust"), QStringLiteral("38"), 88);
    chart.SetValue(QStringLiteral("bust"), QStringLiteral("40"), 92);
    chart.SetValue(QStringLiteral("waist"), QStringLiteral("38"), 72);

    const QString fileName = SaveChart(&chart);
    QVERIFY2(not fileName.isEmpty(), "The chart could not be saved.");

    const QSharedPointer<VSizeChart> loaded = LoadChart(fileName);
    QCOMPARE(loaded->Sizes(), QStringList({QStringLiteral("38"), QStringLiteral("40")}));
    QCOMPARE(loaded->Units(), Unit::Cm);

    QCOMPARE(loaded->FullName(QStringLiteral("bust")), QStringLiteral("Bust"));
    QCOMPARE(loaded->Formula(QStringLiteral("waist")), QStringLiteral("bust - 12"));

    QVERIFY(loaded->HasValue(QStringLiteral("bust"), QStringLiteral("40")));
    QCOMPARE(loaded->Value(QStringLiteral("bust"), QStringLiteral("40")), 92.0);
    QVERIFY(not loaded->HasValue(QStringLiteral("waist"), QStringLiteral("40")));
    QCOMPARE(loaded->Value(QStringLiteral("waist"), QStringLiteral("38")), 72.0);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::FormulaChain()
{
    VSizeChart chart(Unit::Cm);

    QVERIFY(chart.AddSize(QStringLiteral("M")));

    QVERIFY(chart.AddRow(QStringLiteral("a")));
    QVERIFY(chart.AddRow(QStringLiteral("b"), QString(), QStringLiteral("a + 5")));
    QVERIFY(chart.AddRow(QStringLiteral("c"), QString(), QStringLiteral("b * 2")));

    chart.SetValue(QStringLiteral("a"), QStringLiteral("M"), 10);

    QString error;
    const QMap<QString, qreal> values = chart.Evaluate(QStringLiteral("M"), &error);

    QVERIFY2(error.isEmpty(), qUtf8Printable(error));
    QCOMPARE(values.value(QStringLiteral("a")), 10.0);
    QCOMPARE(values.value(QStringLiteral("b")), 15.0);
    QCOMPARE(values.value(QStringLiteral("c")), 30.0);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::FormulaCycle()
{
    VSizeChart chart(Unit::Cm);

    QVERIFY(chart.AddSize(QStringLiteral("M")));

    QVERIFY(chart.AddRow(QStringLiteral("a"), QString(), QStringLiteral("c + 1")));
    QVERIFY(chart.AddRow(QStringLiteral("c"), QString(), QStringLiteral("a + 1")));

    QString error;
    QElapsedTimer timer;
    timer.start();

    const QMap<QString, qreal> values = chart.Evaluate(QStringLiteral("M"), &error);

    QVERIFY(timer.elapsed() < 5000); // a cycle must not spin
    QVERIFY(values.isEmpty());
    QVERIFY2(not error.isEmpty(), "A cycle has to be reported.");
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::UnknownName()
{
    VSizeChart chart(Unit::Cm);

    QVERIFY(chart.AddSize(QStringLiteral("M")));
    QVERIFY(chart.AddRow(QStringLiteral("bust"), QString(), QStringLiteral("bust_under + 12")));

    QString error;
    const QMap<QString, qreal> values = chart.Evaluate(QStringLiteral("M"), &error);

    QVERIFY(values.isEmpty());
    QVERIFY2(error.contains(QStringLiteral("bust_under")), qUtf8Printable(error));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::RejectsUndeclaredSize()
{
    const QByteArray xml = QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                                          "<size-chart>\n"
                                          "  <version>0.1.0</version>\n"
                                          "  <read-only>false</read-only>\n"
                                          "  <notes/>\n"
                                          "  <unit>cm</unit>\n"
                                          "  <sizes>\n"
                                          "    <size name=\"38\"/>\n"
                                          "  </sizes>\n"
                                          "  <measurements>\n"
                                          "    <m name=\"bust\">\n"
                                          "      <v size=\"42\">88</v>\n"
                                          "    </m>\n"
                                          "  </measurements>\n"
                                          "</size-chart>\n")
                               .toUtf8();

    QString error;
    const bool valid =
        VDomDocument::ValidateXMLData(VSizeChartConverter::CurrentSchema, xml, QStringLiteral("test.vszc"), error);

    QVERIFY2(not valid, "A value that names an undeclared size has to be rejected.");
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::RejectsDuplicateName()
{
    const QByteArray xml = QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                                          "<size-chart>\n"
                                          "  <version>0.1.0</version>\n"
                                          "  <read-only>false</read-only>\n"
                                          "  <notes/>\n"
                                          "  <unit>cm</unit>\n"
                                          "  <sizes>\n"
                                          "    <size name=\"38\"/>\n"
                                          "  </sizes>\n"
                                          "  <measurements>\n"
                                          "    <m name=\"bust\"><v size=\"38\">88</v></m>\n"
                                          "    <m name=\"bust\"><v size=\"38\">90</v></m>\n"
                                          "  </measurements>\n"
                                          "</size-chart>\n")
                               .toUtf8();

    QString error;
    const bool valid =
        VDomDocument::ValidateXMLData(VSizeChartConverter::CurrentSchema, xml, QStringLiteral("test.vszc"), error);

    QVERIFY2(not valid, "A duplicated measurement name has to be rejected.");
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::ApplyColumnConvertsUnits()
{
    VSizeChart chart(Unit::Inch);

    QVERIFY(chart.AddSize(QStringLiteral("M")));
    QVERIFY(chart.AddRow(QStringLiteral("bust")));
    chart.SetValue(QStringLiteral("bust"), QStringLiteral("M"), 10);

    Unit const patternUnit = Unit::Cm;
    VContainer container(nullptr, &patternUnit, VContainer::UniqueNamespace());

    QString error;
    QVERIFY2(chart.ApplyColumn(&container, QStringLiteral("M"), &error), qUtf8Printable(error));

    const QSharedPointer<VInternalVariable> variable =
        container.GetVariable<VInternalVariable>(QStringLiteral("bust"));
    QVERIFY(not variable.isNull());

    const VInternalVariable *value = variable.data();
    QVERIFY(qAbs(value->GetValue() - 25.4) < 0.01);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::FormulaResolvesInPatternContainer()
{
    VSizeChart chart(Unit::Cm);

    QVERIFY(chart.AddSize(QStringLiteral("38")));
    QVERIFY(chart.AddSize(QStringLiteral("40")));
    QVERIFY(chart.AddRow(QStringLiteral("bust")));
    QVERIFY(chart.AddRow(QStringLiteral("waist"), QString(), QStringLiteral("bust - 12")));

    chart.SetValue(QStringLiteral("bust"), QStringLiteral("38"), 88);
    chart.SetValue(QStringLiteral("bust"), QStringLiteral("40"), 92);

    Unit const patternUnit = Unit::Cm;
    VContainer container(nullptr, &patternUnit, VContainer::UniqueNamespace());

    QString error;
    QVERIFY2(chart.ApplyColumn(&container, QStringLiteral("40"), &error), qUtf8Printable(error));

    // A formula row keeps the editor's "formula wins" rule: the column value is ignored.
    Calculator calculator;
    QCOMPARE(calculator.EvalFormula(container.DataVariables(), QStringLiteral("bust")), 92.0);
    QCOMPARE(calculator.EvalFormula(container.DataVariables(), QStringLiteral("waist")), 80.0);

    QVERIFY2(chart.ApplyColumn(&container, QStringLiteral("38"), &error), qUtf8Printable(error));
    const QSharedPointer<VInternalVariable> replaced =
        container.GetVariable<VInternalVariable>(QStringLiteral("bust"));
    QVERIFY(not replaced.isNull());
    QCOMPARE(static_cast<const VInternalVariable *>(replaced.data())->GetValue(), 88.0);

    // A fresh calculator per evaluation: qmuParser caches the variable pointers of one instance.
    Calculator second;
    QCOMPARE(second.EvalFormula(container.DataVariables(), QStringLiteral("bust")), 88.0);
    QCOMPARE(second.EvalFormula(container.DataVariables(), QStringLiteral("waist")), 76.0);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::MeasurementFilesStillOpen()
{
    Unit const unit = Unit::Cm;
    auto const data = QSharedPointer<VContainer>(new VContainer(nullptr, &unit, VContainer::UniqueNamespace()));

    auto const m = QSharedPointer<VMeasurements>(new VMeasurements(unit, data.data()));

    QTemporaryFile file;
    QVERIFY(file.open());

    const QString fileName = file.fileName();
    file.close();
    file.remove();

    QString error;
    QVERIFY2(m->SaveDocument(fileName, error), qUtf8Printable(error));

    auto const reopened = QSharedPointer<VMeasurements>(new VMeasurements(data.data()));
    reopened->setXMLContent(fileName);

    QCOMPARE(reopened->Type(), MeasurementsType::Individual);
    QCOMPARE(reopened->Units(), Unit::Cm);
}


//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::MissingRowsIgnoresUndeclaredMeasurements()
{
    // The maintainer's chart: three rows, both size columns filled.
    VSizeChart chart(Unit::Cm);
    QVERIFY(chart.AddSize(QStringLiteral("1")));
    QVERIFY(chart.AddSize(QStringLiteral("2")));
    QVERIFY(chart.AddRow(QStringLiteral("ll")));
    QVERIFY(chart.AddRow(QStringLiteral("tw")));
    QVERIFY(chart.AddRow(QStringLiteral("rl")));

    chart.SetValue(QStringLiteral("ll"), QStringLiteral("1"), 100);
    chart.SetValue(QStringLiteral("ll"), QStringLiteral("2"), 106);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("1"), 70);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("2"), 74);
    chart.SetValue(QStringLiteral("rl"), QStringLiteral("1"), 20);
    chart.SetValue(QStringLiteral("rl"), QStringLiteral("2"), 22);

    // A pattern container carries far more measurement rows than this chart declares.
    Unit const patternUnit = Unit::Cm;
    VContainer container(nullptr, &patternUnit, VContainer::UniqueNamespace());
    for (int i = 0; i < 40; ++i)
    {
        container.AddVariable(new VMeasurement(static_cast<quint32>(i + 1),
                                               QStringLiteral("pattern_only_%1").arg(i), i, i, i, i));
    }

    // Nothing is missing for either column, even though the container is full of rows the chart never heard of.
    QCOMPARE(chart.MissingRows(QStringLiteral("1")), QStringList());
    QCOMPARE(chart.MissingRows(QStringLiteral("2")), QStringList());

    QString error;
    QVERIFY2(chart.ApplyColumn(&container, QStringLiteral("1"), &error), qUtf8Printable(error));
    const QSharedPointer<VInternalVariable> first = container.GetVariable<VInternalVariable>(QStringLiteral("ll"));
    QVERIFY(not first.isNull());
    const qreal firstLength = static_cast<const VInternalVariable *>(first.data())->GetValue();

    QVERIFY2(chart.ApplyColumn(&container, QStringLiteral("2"), &error), qUtf8Printable(error));
    const QSharedPointer<VInternalVariable> second = container.GetVariable<VInternalVariable>(QStringLiteral("ll"));
    QVERIFY(not second.isNull());
    const qreal secondLength = static_cast<const VInternalVariable *>(second.data())->GetValue();

    // The geometry follows these values, so two sizes of the same pattern differ where the chart does.
    QCOMPARE(firstLength, 100.0);
    QCOMPARE(secondLength, 106.0);

    // A measurement the chart does not declare keeps what the pattern stored for it.
    const QSharedPointer<VInternalVariable> untouched =
        container.GetVariable<VInternalVariable>(QStringLiteral("pattern_only_7"));
    QVERIFY(not untouched.isNull());
    QCOMPARE(static_cast<const VInternalVariable *>(untouched.data())->GetValue(), 7.0);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::MissingRowsNamesAnEmptyCell()
{
    VSizeChart chart(Unit::Cm);
    QVERIFY(chart.AddSize(QStringLiteral("1")));
    QVERIFY(chart.AddSize(QStringLiteral("2")));
    QVERIFY(chart.AddRow(QStringLiteral("ll")));
    QVERIFY(chart.AddRow(QStringLiteral("tw")));
    QVERIFY(chart.AddRow(QStringLiteral("rl")));
    QVERIFY(chart.AddRow(QStringLiteral("hip"), QString(), QStringLiteral("tw + 4")));

    chart.SetValue(QStringLiteral("ll"), QStringLiteral("1"), 100);
    chart.SetValue(QStringLiteral("ll"), QStringLiteral("2"), 106);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("1"), 70);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("2"), 74);
    chart.SetValue(QStringLiteral("rl"), QStringLiteral("1"), 20);
    // rl has no value for size 2.

    QCOMPARE(chart.MissingRows(QStringLiteral("1")), QStringList());

    // The hole is reported with the row's own name, and the formula row is not asked for a value.
    QCOMPARE(chart.MissingRows(QStringLiteral("2")), QStringList({QStringLiteral("rl")}));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::ConverterOpensCurrentVersion()
{
    const QString content = u"<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
                            "<size-chart><version>0.1.0</version><read-only>false</read-only>"
                            "<unit>cm</unit><sizes><size name=\"M\"/></sizes>"
                            "<measurements><m name=\"bust\"><v size=\"M\">90</v></m></measurements></size-chart>"_s;

    QTemporaryFile file;
    QVERIFY(file.open());
    const QString fileName = file.fileName();
    QCOMPARE(file.write(content.toUtf8()), static_cast<qint64>(content.toUtf8().size()));
    file.close();

    // The GUI opens a chart through the converter, so this path has to work on a current-version file.
    VSizeChartConverter converter(fileName);
    QCOMPARE(converter.GetFormatVersionStr(), QStringLiteral("0.1.0"));

    auto chart = QSharedPointer<VSizeChart>::create();
    chart->setXMLContent(converter.Convert());

    QCOMPARE(chart->Sizes(), QStringList({QStringLiteral("M")}));
    QCOMPARE(chart->RowNames(), QStringList({QStringLiteral("bust")}));
    QCOMPARE(chart->Value(QStringLiteral("bust"), QStringLiteral("M")), 90.0);
}
