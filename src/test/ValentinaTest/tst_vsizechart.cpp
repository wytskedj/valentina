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

#include "../../app/tape/dialogs/dialogsizechart.h"

#include <QApplication>
#include <QComboBox>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QHeaderView>
#include <QInputDialog>
#include <QSharedPointer>
#include <QTableWidget>
#include <QTemporaryFile>
#include <QTimer>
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

//---------------------------------------------------------------------------------------------------------------------
// The three fixed columns of the editor come before the size columns.
constexpr int ColFirstSize = 3;

//---------------------------------------------------------------------------------------------------------------------
auto TableOf(const DialogSizeChart &dialog) -> QTableWidget *
{
    return dialog.findChild<QTableWidget *>();
}

//---------------------------------------------------------------------------------------------------------------------
// The unit picker is a combo box too, so the size combo is the one that holds size headers.
auto SizePreviewOf(const DialogSizeChart &dialog) -> QComboBox *
{
    const QList<QComboBox *> combos = dialog.findChildren<QComboBox *>();
    for (QComboBox *combo : combos)
    {
        if (combo->findText(QStringLiteral("34")) >= 0)
        {
            return combo;
        }
    }
    return nullptr;
}

//---------------------------------------------------------------------------------------------------------------------
auto RowOf(const QTableWidget *table, const QString &rowName) -> int
{
    for (int row = 0; row < table->rowCount(); ++row)
    {
        const QTableWidgetItem *item = table->item(row, 0);
        if (item != nullptr && item->text() == rowName)
        {
            return row;
        }
    }
    return -1;
}

//---------------------------------------------------------------------------------------------------------------------
auto ColumnOfSize(const QTableWidget *table, const QString &size) -> int
{
    for (int column = ColFirstSize; column < table->columnCount(); ++column)
    {
        const QTableWidgetItem *item = table->horizontalHeaderItem(column);
        if (item != nullptr && item->text() == size)
        {
            return column;
        }
    }
    return -1;
}

//---------------------------------------------------------------------------------------------------------------------
auto CellText(const QTableWidget *table, int row, int column) -> QString
{
    const QTableWidgetItem *item = table->item(row, column);
    return item == nullptr ? QStringLiteral("<no cell>") : item->text();
}

//---------------------------------------------------------------------------------------------------------------------
auto CellFont(const QTableWidget *table, int row, int column) -> QFont
{
    const QTableWidgetItem *item = table->item(row, column);
    return item == nullptr ? QFont() : item->font();
}

//---------------------------------------------------------------------------------------------------------------------
auto CellTooltip(const QTableWidget *table, int row, int column) -> QString
{
    const QTableWidgetItem *item = table->item(row, column);
    return item == nullptr ? QString() : item->toolTip();
}

//---------------------------------------------------------------------------------------------------------------------
// QInputDialog::getText runs a modal loop of its own, so the answer is typed into the box while the double-click
// that opened it is still on the stack.
void AnswerSizeHeader(const QString &answer)
{
    auto *timer = new QTimer(qApp);
    timer->setInterval(10);

    auto *watchdog = new QElapsedTimer();
    watchdog->start();

    QObject::connect(timer, &QTimer::timeout, qApp,
                     [timer, watchdog, answer]()
                     {
                         QInputDialog *box = nullptr;
                         const QWidgetList widgets = QApplication::topLevelWidgets();
                         for (QWidget *widget : widgets)
                         {
                             if (auto *candidate = qobject_cast<QInputDialog *>(widget);
                                 candidate != nullptr && candidate->isVisible())
                             {
                                 box = candidate;
                                 break;
                             }
                         }

                         if (box == nullptr)
                         {
                             if (watchdog->elapsed() > 5000)
                             { // Nothing will answer it, and a modal loop that is never left hangs the suite.
                                 timer->stop();
                                 timer->deleteLater();
                                 delete watchdog;
                             }
                             return;
                         }

                         timer->stop();
                         timer->deleteLater();
                         delete watchdog;
                         box->setTextValue(answer);
                         box->accept();
                     });
    timer->start();
}

//---------------------------------------------------------------------------------------------------------------------
// Two sizes whose tu row is half the tw row, typed as a formula and never stored.
void FillHalfWidthChart(VSizeChart &chart)
{
    chart.AddSize(QStringLiteral("32"));
    chart.AddSize(QStringLiteral("34"));
    chart.AddRow(QStringLiteral("tw"), QStringLiteral("Width"));
    chart.AddRow(QStringLiteral("tu"), QStringLiteral("Width, half"), QStringLiteral("tw / 2"));
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("32"), 59.5);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("34"), 63.5);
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
void TST_VSizeChart::ApplyColumnUsesTheNameThePatternAsks()
{
    VSizeChart chart(Unit::Cm);

    QVERIFY(chart.AddSize(QStringLiteral("M")));
    QVERIFY(chart.AddRow(QStringLiteral("hw")));
    QVERIFY(chart.AddRow(QStringLiteral("tw")));
    chart.SetValue(QStringLiteral("hw"), QStringLiteral("M"), 84);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("M"), 59.5);

    Unit const patternUnit = Unit::Mm;
    VContainer container(nullptr, &patternUnit, VContainer::UniqueNamespace());

    // The pattern writes `@hw` in its formulas: a custom measurement, and a chart row cannot carry the '@'.
    QHash<QString, QString> names;
    names.insert(QStringLiteral("hw"), QStringLiteral("@hw"));

    QString error;
    QVERIFY2(chart.ApplyColumn(&container, QStringLiteral("M"), &error, names), qUtf8Printable(error));

    Calculator calculator;
    QCOMPARE(calculator.EvalFormula(container.DataVariables(), QStringLiteral("@hw")), 840.0);
    // A row the map does not rename keeps its own name, and the renamed one leaves nothing behind.
    QCOMPARE(calculator.EvalFormula(container.DataVariables(), QStringLiteral("tw")), 595.0);
    QVERIFY(container.DataVariables()->find(QStringLiteral("hw")) == nullptr);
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

//---------------------------------------------------------------------------------------------------------------------
// The bug: a row with a formula drew an empty cell for every size, because FillTable only ever read stored values.
void TST_VSizeChart::FormulaRowShowsComputedCells()
{
    VSizeChart chart(Unit::Cm);
    FillHalfWidthChart(chart);
    const QString fileName = SaveChart(&chart);
    QVERIFY2(not fileName.isEmpty(), "The chart could not be saved.");

    DialogSizeChart dialog(fileName);
    QTableWidget *table = TableOf(dialog);
    QVERIFY(table != nullptr);

    const int tu = RowOf(table, QStringLiteral("tu"));
    QVERIFY2(tu >= 0, "The tu row is missing from the table.");

    const int col32 = ColumnOfSize(table, QStringLiteral("32"));
    const int col34 = ColumnOfSize(table, QStringLiteral("34"));
    QVERIFY(col32 >= 0);
    QVERIFY(col34 >= 0);

    QCOMPARE(CellText(table, tu, col32), QStringLiteral("29.75"));
    QCOMPARE(CellText(table, tu, col34), QStringLiteral("31.75"));

    // Italic, and the formula rides along so the number can be explained without leaving the editor.
    QVERIFY(CellFont(table, tu, col32).italic());
    QVERIFY(CellTooltip(table, tu, col32).contains(QStringLiteral("tw / 2")));

    // A stored value row stays a plain, typed cell.
    const int tw = RowOf(table, QStringLiteral("tw"));
    QVERIFY(tw >= 0);
    QVERIFY(not CellFont(table, tw, col32).italic());
    QCOMPARE(CellText(table, tw, col32), QStringLiteral("59.5"));

    // Nothing was written into the chart: the number is the formula's, every time it is shown.
    QVERIFY(not chart.HasValue(QStringLiteral("tu"), QStringLiteral("32")));
    QVERIFY(not chart.HasValue(QStringLiteral("tu"), QStringLiteral("34")));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::EditingOneSizeRefreshesOnlyThatColumn()
{
    VSizeChart chart(Unit::Cm);
    FillHalfWidthChart(chart);
    const QString fileName = SaveChart(&chart);
    QVERIFY2(not fileName.isEmpty(), "The chart could not be saved.");

    DialogSizeChart dialog(fileName);
    QTableWidget *table = TableOf(dialog);
    QVERIFY(table != nullptr);

    const int tw = RowOf(table, QStringLiteral("tw"));
    const int tu = RowOf(table, QStringLiteral("tu"));
    QVERIFY(tw >= 0);
    QVERIFY(tu >= 0);

    const int col32 = ColumnOfSize(table, QStringLiteral("32"));
    const int col34 = ColumnOfSize(table, QStringLiteral("34"));
    QVERIFY(col32 >= 0);
    QVERIFY(col34 >= 0);

    // A person walks down the column and types a new value; the cell they are on has to keep both its text and its
    // place, and only that size's formula cells may change.
    table->setCurrentCell(tw, col32);
    QTableWidgetItem *typed = table->item(tw, col32);
    QVERIFY(typed != nullptr);
    typed->setText(QStringLiteral("60.25"));

    QCOMPARE(table->currentRow(), tw);
    QCOMPARE(table->currentColumn(), col32);
    QCOMPARE(CellText(table, tw, col32), QStringLiteral("60.25"));

    QCOMPARE(CellText(table, tu, col32), QStringLiteral("30.125"));
    // The other column did not move: its size did not change.
    QCOMPARE(CellText(table, tu, col34), QStringLiteral("31.75"));
    QCOMPARE(CellText(table, tw, col34), QStringLiteral("63.5"));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::CycleMarksTheCellsAndRefusesTyping()
{
    VSizeChart chart(Unit::Cm);
    QVERIFY(chart.AddSize(QStringLiteral("32")));
    QVERIFY(chart.AddRow(QStringLiteral("a"), QString(), QStringLiteral("b + 1")));
    QVERIFY(chart.AddRow(QStringLiteral("b"), QString(), QStringLiteral("a + 1")));

    const QString fileName = SaveChart(&chart);
    QVERIFY2(not fileName.isEmpty(), "The chart could not be saved.");

    QElapsedTimer timer;
    timer.start();

    DialogSizeChart dialog(fileName); // must not spin on the cycle
    QVERIFY(timer.elapsed() < 5000);

    QTableWidget *table = TableOf(dialog);
    QVERIFY(table != nullptr);

    const int a = RowOf(table, QStringLiteral("a"));
    const int b = RowOf(table, QStringLiteral("b"));
    const int col32 = ColumnOfSize(table, QStringLiteral("32"));
    QVERIFY(a >= 0);
    QVERIFY(b >= 0);
    QVERIFY(col32 >= 0);

    // A short marker in the cell, the reason in the tooltip.
    QCOMPARE(CellText(table, a, col32), QStringLiteral("?"));
    QCOMPARE(CellText(table, b, col32), QStringLiteral("?"));
    QVERIFY2(not CellTooltip(table, a, col32).isEmpty(), "The reason a size cannot be computed has to be shown.");

    // A computed cell takes no typed value, and the flag refuses the editor rather than the handler refusing the text.
    QTableWidgetItem *cell = table->item(a, col32);
    QVERIFY(cell != nullptr);
    QVERIFY2(not (cell->flags() & Qt::ItemIsEditable), "A computed cell has to refuse editing.");

    cell->setText(QStringLiteral("5"));
    QCOMPARE(CellText(table, a, col32), QStringLiteral("?"));
    QVERIFY(not chart.HasValue(QStringLiteral("a"), QStringLiteral("32")));
}

//---------------------------------------------------------------------------------------------------------------------
// The report that started this: the tu row of "maattabel rok.vszc" holds a formula, and for size 32 it has to show a
// number instead of an empty cell.
void TST_VSizeChart::MaintainersChartShowsTheFormulaResult()
{
    // The same chart, built here so the check does not depend on one machine's Documents folder.
    VSizeChart chart(Unit::Cm);
    QVERIFY(chart.AddSize(QStringLiteral("32")));
    QVERIFY(chart.AddRow(QStringLiteral("rl"), QStringLiteral("Ruglengte")));
    QVERIFY(chart.AddRow(QStringLiteral("tw"), QStringLiteral("Taillewijdte")));
    QVERIFY(chart.AddRow(QStringLiteral("hw"), QStringLiteral("Heupwijdte")));
    QVERIFY(chart.AddRow(QStringLiteral("hh"), QStringLiteral("Heuphoogte")));
    QVERIFY(chart.AddRow(QStringLiteral("tu"), QStringLiteral("tailleuitname"), QStringLiteral("(hh-tw)/2")));
    chart.SetValue(QStringLiteral("rl"), QStringLiteral("32"), 50);
    chart.SetValue(QStringLiteral("tw"), QStringLiteral("32"), 59.5);
    chart.SetValue(QStringLiteral("hw"), QStringLiteral("32"), 84);
    chart.SetValue(QStringLiteral("hh"), QStringLiteral("32"), 19);

    const QString fileName = SaveChart(&chart);
    QVERIFY2(not fileName.isEmpty(), "The chart could not be saved.");

    DialogSizeChart dialog(fileName);
    QTableWidget *table = TableOf(dialog);
    QVERIFY(table != nullptr);

    const int tu = RowOf(table, QStringLiteral("tu"));
    const int col32 = ColumnOfSize(table, QStringLiteral("32"));
    QVERIFY(tu >= 0);
    QVERIFY(col32 >= 0);
    QCOMPARE(CellText(table, tu, col32), QStringLiteral("-20.25"));

    // The person's own file, when this machine has it, has to read the same number.
    const QString theirs = QStringLiteral("C:/Users/Wytske/Documents/Valentina/Basismaten/maattabel rok.vszc");
    if (not QFileInfo::exists(theirs))
    {
        return;
    }

    DialogSizeChart real(theirs);
    QTableWidget *realTable = TableOf(real);
    QVERIFY(realTable != nullptr);

    const int realTu = RowOf(realTable, QStringLiteral("tu"));
    const int realCol = ColumnOfSize(realTable, QStringLiteral("32"));
    QVERIFY2(realTu >= 0, "The person's chart has no tu row.");
    if (realCol < 0)
    { // A working file is not a fixture: the columns of this chart have been renamed before, and will be again.
        QSKIP("the chart on this machine no longer holds the size 32 column");
    }
    // The file on disk still holds tu = (hw - tw) / 2, so size 32 is (84 - 59.5) / 2. The (hh - tw) / 2 the report
    // describes is the synthetic chart just above, and it gives -20.25; the editor shows whichever formula is stored.
    qInfo("maattabel rok.vszc, row tu, size 32: %s", qUtf8Printable(CellText(realTable, realTu, realCol)));
    QCOMPARE(CellText(realTable, realTu, realCol), QStringLiteral("12.25"));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::RenameSizeKeepsTheColumnWhereItIs()
{
    VSizeChart chart(Unit::Cm);
    FillHalfWidthChart(chart);

    QVERIFY(chart.RenameSize(QStringLiteral("32"), QStringLiteral("36")));

    // The column did not move and it kept its numbers; the old name is gone from the sizes and from every value.
    QCOMPARE(chart.Sizes(), QStringList({QStringLiteral("36"), QStringLiteral("34")}));
    QVERIFY(chart.HasValue(QStringLiteral("tw"), QStringLiteral("36")));
    QCOMPARE(chart.Value(QStringLiteral("tw"), QStringLiteral("36")), 59.5);
    QVERIFY(not chart.HasValue(QStringLiteral("tw"), QStringLiteral("32")));
    QCOMPARE(chart.Value(QStringLiteral("tw"), QStringLiteral("34")), 63.5);

    // A formula row follows the renamed column without being told.
    QString error;
    const QMap<QString, qreal> values = chart.Evaluate(QStringLiteral("36"), &error);
    QVERIFY2(error.isEmpty(), qUtf8Printable(error));
    QCOMPARE(values.value(QStringLiteral("tu")), 29.75);
    QVERIFY(not chart.HasValue(QStringLiteral("tu"), QStringLiteral("36")));

    const QString fileName = SaveChart(&chart);
    QVERIFY2(not fileName.isEmpty(), "The chart could not be saved.");

    const QSharedPointer<VSizeChart> loaded = LoadChart(fileName);
    QCOMPARE(loaded->Sizes(), QStringList({QStringLiteral("36"), QStringLiteral("34")}));
    QCOMPARE(loaded->Value(QStringLiteral("tw"), QStringLiteral("36")), 59.5);
    QCOMPARE(loaded->Value(QStringLiteral("tw"), QStringLiteral("34")), 63.5);

    // A pattern that pinned sizeChartColumn="32" keeps that text and no longer finds the column: the rename is a
    // change to the chart alone, and the pattern says so in the words it already uses for a missing size.
    Unit const patternUnit = Unit::Cm;
    VContainer container(nullptr, &patternUnit, VContainer::UniqueNamespace());
    QString applyError;
    QVERIFY(not loaded->ApplyColumn(&container, QStringLiteral("32"), &applyError));
    QVERIFY2(applyError.contains(QStringLiteral("32")), qUtf8Printable(applyError));
    QVERIFY2(loaded->ApplyColumn(&container, QStringLiteral("36"), &applyError), qUtf8Printable(applyError));

    const QSharedPointer<VInternalVariable> width = container.GetVariable<VInternalVariable>(QStringLiteral("tw"));
    QVERIFY(not width.isNull());

    const VInternalVariable *value = width.data(); // the const pointer, so GetValue() answers a number
    QVERIFY(qAbs(value->GetValue() - 59.5) < 0.001);
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::RenameSizeRefusesBadTargets()
{
    VSizeChart chart(Unit::Cm);
    FillHalfWidthChart(chart);

    const QStringList before = chart.Sizes();

    QVERIFY(not chart.RenameSize(QStringLiteral("32"), QString()));      // empty
    QVERIFY(not chart.RenameSize(QStringLiteral("32"), QStringLiteral("   "))); // blank
    QVERIFY(not chart.RenameSize(QStringLiteral("32"), QStringLiteral("34")));  // another size's name
    QVERIFY(not chart.RenameSize(QStringLiteral("40"), QStringLiteral("40")));  // a size the chart does not hold
    QVERIFY(not chart.RenameSize(QStringLiteral("40"), QStringLiteral("42")));  // same, with a free target

    QCOMPARE(chart.Sizes(), before);
    QCOMPARE(chart.Value(QStringLiteral("tw"), QStringLiteral("32")), 59.5);

    // Renaming a size to itself is the one thing that succeeds and changes nothing.
    QVERIFY(chart.RenameSize(QStringLiteral("32"), QStringLiteral("32")));
    QCOMPARE(chart.Sizes(), before);
    QCOMPARE(chart.Value(QStringLiteral("tw"), QStringLiteral("32")), 59.5);

    // A header is free text: no format rule is added, so S and 32/34 are as good as a number.
    QVERIFY(chart.RenameSize(QStringLiteral("32"), QStringLiteral("32/34")));
    QCOMPARE(chart.Sizes(), QStringList({QStringLiteral("32/34"), QStringLiteral("34")}));
    QCOMPARE(chart.Value(QStringLiteral("tw"), QStringLiteral("32/34")), 59.5);

    // A read-only chart takes no rename, exactly as it takes no typed value.
    chart.SetReadOnly(true);
    QVERIFY(not chart.RenameSize(QStringLiteral("32/34"), QStringLiteral("38")));
    QCOMPARE(chart.Sizes(), QStringList({QStringLiteral("32/34"), QStringLiteral("34")}));
}

//---------------------------------------------------------------------------------------------------------------------
void TST_VSizeChart::HeaderDoubleClickRenamesTheColumn()
{
    VSizeChart chart(Unit::Cm);
    FillHalfWidthChart(chart);
    const QString fileName = SaveChart(&chart);
    QVERIFY2(not fileName.isEmpty(), "The chart could not be saved.");

    DialogSizeChart dialog(fileName);
    QTableWidget *table = TableOf(dialog);
    QVERIFY(table != nullptr);

    const int tu = RowOf(table, QStringLiteral("tu"));
    QVERIFY(tu >= 0);

    const int col32 = ColumnOfSize(table, QStringLiteral("32"));
    QVERIFY2(col32 >= 0, "The size column is missing from the table.");
    QCOMPARE(CellText(table, tu, col32), QStringLiteral("29.75"));

    table->setCurrentCell(tu, col32);

    QHeaderView *header = table->horizontalHeader();
    QVERIFY(header != nullptr);

    AnswerSizeHeader(QStringLiteral("36"));
    const QPoint middleOf32(header->sectionViewportPosition(col32) + (header->sectionSize(col32) / 2),
                            header->height() / 2);
    QTest::mouseDClick(header->viewport(), Qt::LeftButton, Qt::NoModifier, middleOf32);

    // The header carries the new name in the same column, and the old name is gone from the table.
    const QTableWidgetItem *renamedHeader = table->horizontalHeaderItem(col32);
    QVERIFY(renamedHeader != nullptr);
    QCOMPARE(renamedHeader->text(), QStringLiteral("36"));
    QCOMPARE(ColumnOfSize(table, QStringLiteral("32")), -1);
    QCOMPARE(ColumnOfSize(table, QStringLiteral("36")), col32);

    // The same column stays selected and its computed cells show the same numbers.
    QCOMPARE(table->currentColumn(), col32);
    QCOMPARE(table->currentRow(), tu);
    QCOMPARE(CellText(table, tu, col32), QStringLiteral("29.75"));
    QCOMPARE(CellText(table, tu, ColumnOfSize(table, QStringLiteral("34"))), QStringLiteral("31.75"));

    // The check combo offers the new name, and shows that size's numbers.
    QComboBox *preview = SizePreviewOf(dialog);
    QVERIFY(preview != nullptr);
    QVERIFY(preview->findText(QStringLiteral("36")) >= 0);
    QVERIFY(preview->findText(QStringLiteral("32")) < 0);
    QCOMPARE(preview->currentText(), QStringLiteral("36"));

    QVERIFY(dialog.ChartFileName() == fileName);
}
