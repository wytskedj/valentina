/************************************************************************
 **
 **  @file   dialogsizechart.cpp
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

#include "dialogsizechart.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QScopedPointer>
#include <QShortcut>
#include <QShowEvent>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "../../../libs/ifc/xml/vsizechartconverter.h"
#include "../../../libs/vmisc/exception/vexception.h"
#include "../../../libs/vmisc/def.h"
#include "../../../libs/vmisc/vabstractapplication.h"

#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
#include "../../../libs/vmisc/compatibility.h"
#endif

using namespace Qt::Literals::StringLiterals;

Q_LOGGING_CATEGORY(tSizeChart, "t.sizechart") // NOLINT

namespace
{
//---------------------------------------------------------------------------------------------------------------------
auto SizeChartFilter() -> QString
{
    return DialogSizeChart::tr("Size charts") + " (*.vszc);;"_L1 + DialogSizeChart::tr("All files") + " (*.*)"_L1;
}
} // namespace

//---------------------------------------------------------------------------------------------------------------------
DialogSizeChart::DialogSizeChart(QWidget *parent)
  : QDialog(parent)
{
    setWindowTitle(tr("Size chart"));
    InitChart();
    InitControls();
}

//---------------------------------------------------------------------------------------------------------------------
DialogSizeChart::DialogSizeChart(const QString &fileName, QWidget *parent)
  : QDialog(parent)
  , m_fileName(fileName)
{
    setWindowTitle(tr("Size chart — %1").arg(QFileInfo(fileName).fileName()));
    InitChart();
    InitControls();
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogSizeChart::DefaultFilter() -> QString
{
    return SizeChartFilter();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::InitChart()
{
    if (m_fileName.isEmpty())
    {
        m_chart.reset(new VSizeChart(Unit::Cm));
        return;
    }

    try
    {
        VSizeChartConverter converter(m_fileName);
        m_chart.reset(new VSizeChart());
        m_chart->setXMLContent(converter.Convert());
    }
    catch (const VException &e)
    {
        qCCritical(tSizeChart, "%s", qUtf8Printable(e.ErrorMessage()));
        m_chart.reset(new VSizeChart(Unit::Cm));
        m_fileName.clear();
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::InitControls()
{
    m_table = new QTableWidget(this);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setStretchLastSection(false);

    auto *addRow = new QPushButton(tr("Add row"), this);
    auto *removeRow = new QPushButton(tr("Remove row"), this);
    auto *addSize = new QPushButton(tr("Add size"), this);
    auto *removeSize = new QPushButton(tr("Remove size"), this);

    m_units = new QComboBox(this);
    m_units->addItem(tr("Centimeters"), UnitsToStr(Unit::Cm));
    m_units->addItem(tr("Millimeters"), UnitsToStr(Unit::Mm));
    m_units->addItem(tr("Inches"), UnitsToStr(Unit::Inch));

    m_readOnly = new QCheckBox(tr("Read only"), this);

    m_sizePreview = new QComboBox(this);
    m_status = new QLabel(this);
    m_status->setWordWrap(true);

    auto *save = new QPushButton(tr("Save"), this);
    auto *saveAs = new QPushButton(tr("Save as..."), this);
    auto *open = new QPushButton(tr("Open..."), this);
    auto *close = new QPushButton(tr("Close"), this);

    auto *rowButtons = new QHBoxLayout();
    rowButtons->addWidget(addRow);
    rowButtons->addWidget(removeRow);
    rowButtons->addWidget(addSize);
    rowButtons->addWidget(removeSize);
    rowButtons->addStretch();

    auto *top = new QHBoxLayout();
    top->addWidget(new QLabel(tr("Unit:"), this));
    top->addWidget(m_units);
    top->addWidget(m_readOnly);
    top->addStretch();
    top->addWidget(new QLabel(tr("Check column:"), this));
    top->addWidget(m_sizePreview);

    auto *bottom = new QHBoxLayout();
    bottom->addWidget(m_status, 1);
    bottom->addWidget(open);
    bottom->addWidget(save);
    bottom->addWidget(saveAs);
    bottom->addWidget(close);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(m_table, 1);
    layout->addLayout(rowButtons);
    layout->addLayout(bottom);

    connect(addRow, &QPushButton::clicked, this, &DialogSizeChart::AddRow);
    connect(removeRow, &QPushButton::clicked, this, &DialogSizeChart::RemoveRow);
    connect(addSize, &QPushButton::clicked, this, &DialogSizeChart::AddSize);
    connect(removeSize, &QPushButton::clicked, this, &DialogSizeChart::RemoveSize);
    connect(save, &QPushButton::clicked, this, &DialogSizeChart::Save);
    connect(saveAs, &QPushButton::clicked, this, &DialogSizeChart::SaveAs);
    connect(open, &QPushButton::clicked, this,
            [this]()
            {
                const QString fileName = QFileDialog::getOpenFileName(
                    this, tr("Open size chart"), QFileInfo(m_fileName).absolutePath(), SizeChartFilter(), nullptr,
                    VAbstractApplication::VApp()->NativeFileDialog());
                if (not fileName.isEmpty())
                {
                    OpenChart(fileName);
                }
            });
    connect(close, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_table, &QTableWidget::itemChanged, this, &DialogSizeChart::ItemChanged);
    connect(m_table->horizontalHeader(), &QHeaderView::sectionDoubleClicked, this,
            &DialogSizeChart::RenameSizeColumn);

    // A double-click on a header is not obvious to everyone, so a selected size column answers to F2 as well.
    auto *renameSize = new QShortcut(QKeySequence(Qt::Key_F2), m_table);
    renameSize->setContext(Qt::WidgetWithChildrenShortcut);
    connect(renameSize, &QShortcut::activated, this, &DialogSizeChart::RenameSelectedSize);
    connect(m_sizePreview, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &DialogSizeChart::CurrentSizeChanged);
    connect(m_units, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int index)
            {
                m_chart->SetUnits(StrToUnits(m_units->itemData(index).toString()));
                ShowEvaluationStatus(m_sizePreview->currentData().toString());
            });
    connect(m_readOnly, &QCheckBox::clicked, this,
            [this](bool checked)
            {
                m_chart->SetReadOnly(checked);
                RefreshComputedCells(); // a read-only chart takes no typed value either
                UpdateButtonsState();
            });

    resize(900, 500);
    FillTable();
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogSizeChart::CurrentSizeHeader(int column) const -> QString
{
    if (column < ColFirstSize)
    {
        return {};
    }

    const QTableWidgetItem *header = m_table->horizontalHeaderItem(column);
    return header == nullptr ? QString() : header->text();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::FillTable()
{
    // Rebuilding the table is what a row or a size added, removed or renamed needs. The person keeps the cell they
    // were on and the keyboard, because a size chart is filled in by walking down one column.
    const int focusRow = m_table->currentRow();
    const int focusColumn = m_table->currentColumn();
    const bool hadFocus = m_table->hasFocus();

    m_filling = true;

    const QStringList sizes = m_chart->Sizes();
    const QStringList rows = m_chart->RowNames();

    m_table->clear();
    m_table->setColumnCount(ColFirstSize + sizes.size());
    m_table->setRowCount(rows.size());

    QStringList headers{tr("Name"), tr("Full name"), tr("Formula")};
    headers.append(sizes);
    m_table->setHorizontalHeaderLabels(headers);

    m_rowNames.clear();
    for (int row = 0; row < rows.size(); ++row)
    {
        m_rowNames.insert(row, rows.at(row));

        m_table->setItem(row, ColName, new QTableWidgetItem(rows.at(row)));
        m_table->setItem(row, ColFullName, new QTableWidgetItem(m_chart->FullName(rows.at(row))));
        m_table->setItem(row, ColFormula, new QTableWidgetItem(m_chart->Formula(rows.at(row))));

        for (int size = 0; size < sizes.size(); ++size)
        {
            // Empty here: what a size cell shows - a stored number or the number its row's formula computes - is
            // decided in one place, RefreshComputedCells().
            m_table->setItem(row, ColFirstSize + size, new QTableWidgetItem(QString()));
        }
    }

    m_table->resizeColumnsToContents();

    m_units->blockSignals(true);
    m_units->setCurrentIndex(m_units->findData(UnitsToStr(m_chart->Units())));
    m_units->blockSignals(false);

    m_readOnly->blockSignals(true);
    m_readOnly->setChecked(m_chart->IsReadOnly());
    m_readOnly->blockSignals(false);

    m_sizePreview->blockSignals(true);
    const QString preview = m_sizePreview->currentText();
    m_sizePreview->clear();
    m_sizePreview->addItems(sizes);
    if (const int index = m_sizePreview->findText(preview); index >= 0)
    {
        m_sizePreview->setCurrentIndex(index);
    }
    m_sizePreview->blockSignals(false);

    m_table->setEditTriggers(m_chart->IsReadOnly() ? QAbstractItemView::NoEditTriggers
                                                   : QAbstractItemView::DoubleClicked
                                                         | QAbstractItemView::EditKeyPressed);

    m_filling = false;

    RefreshComputedCells();
    UpdateButtonsState();
    RestoreTablePosition(focusRow, focusColumn, hadFocus);

    if (not sizes.isEmpty())
    {
        ShowEvaluationStatus(m_sizePreview->currentText());
    }
}

//---------------------------------------------------------------------------------------------------------------------
// A row with a formula has no stored values of its own: the formula computes its number for each size, so the cell
// shows that number and the person cannot type over it - Evaluate lets the formula win anyway, and a typed value in
// such a row could never be seen again. Only the size cells are touched, so the cell being edited and its focus stay
// where they are.
void DialogSizeChart::RefreshComputedCells()
{
    if (m_refreshing)
    {
        return;
    }

    m_refreshing = true;
    const bool wasFilling = m_filling;
    m_filling = true;

    const QStringList sizes = m_chart->Sizes();
    const bool readOnly = m_chart->IsReadOnly();

    // One evaluation per size column, not per cell: a formula row costs one pass over the whole chart.
    QVector<QMap<QString, qreal>> columns;
    QVector<QString> errors;
    columns.reserve(sizes.size());
    errors.reserve(sizes.size());
    for (const QString &size : sizes)
    {
        QString error;
        columns.append(m_chart->Evaluate(size, &error));
        errors.append(error);
    }

    static const QString unresolved = QStringLiteral("?");

    for (int row = 0; row < m_table->rowCount(); ++row)
    {
        const QString rowName = m_rowNames.value(row);
        if (rowName.isEmpty())
        {
            continue;
        }

        const QString formula = m_chart->Formula(rowName);
        const bool computed = not formula.isEmpty();

        for (int column = 0; column < sizes.size(); ++column)
        {
            QTableWidgetItem *item = m_table->item(row, ColFirstSize + column);
            if (item == nullptr)
            {
                continue;
            }

            QFont font = item->font();
            font.setItalic(computed);

            if (computed)
            {
                const QMap<QString, qreal> &values = columns.at(column);
                if (values.isEmpty())
                {
                    // A size that cannot be evaluated - a cycle, a name the chart does not hold - shows a marker
                    // instead of a number, and the reason rides on the cell and in the status line.
                    item->setText(unresolved);
                    item->setToolTip(errors.at(column).isEmpty() ? tr("This size cannot be computed.")
                                                                 : errors.at(column));
                }
                else
                {
                    item->setText(QLocale::c().toString(values.value(rowName)));
                    item->setToolTip(tr("Computed from the formula %1").arg(formula));
                }

                // Never stored, never typed: the formula decides.
                item->setFlags(item->flags() & ~Qt::ItemIsEditable);
            }
            else
            {
                const QString size = sizes.at(column);
                item->setText(m_chart->HasValue(rowName, size)
                                  ? QLocale::c().toString(m_chart->Value(rowName, size))
                                  : QString());
                item->setToolTip(QString());

                Qt::ItemFlags flags = Qt::ItemIsSelectable | Qt::ItemIsEnabled;
                if (not readOnly)
                {
                    flags |= Qt::ItemIsEditable;
                }
                item->setFlags(flags);
            }

            item->setFont(font);
        }
    }

    m_filling = wasFilling;
    m_refreshing = false;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::RestoreTablePosition(int row, int column, bool hadFocus)
{
    if (row >= 0 && row < m_table->rowCount() && column >= 0 && column < m_table->columnCount())
    {
        m_table->setCurrentCell(row, column);
    }

    if (hadFocus)
    {
        m_table->setFocus();
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::UpdateButtonsState()
{
    const bool editable = not m_chart->IsReadOnly();
    m_table->setEnabled(true);
    m_units->setEnabled(editable);
    m_sizePreview->setEnabled(not m_chart->Sizes().isEmpty());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::ShowEvaluationStatus(const QString &size)
{
    if (size.isEmpty())
    {
        m_status->setText(tr("Add a size column to start."));
        return;
    }

    QString error;
    const QMap<QString, qreal> values = m_chart->Evaluate(size, &error);

    if (not error.isEmpty())
    {
        m_status->setText(error);
        return;
    }

    QStringList preview;
    const QStringList rows = m_chart->RowNames();
    for (const auto &row : rows)
    {
        preview.append(QStringLiteral("%1=%2").arg(row, QLocale::c().toString(values.value(row))));
    }
    m_status->setText(tr("Size %1: %2").arg(size, preview.join(QStringLiteral(", "))));
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::CurrentSizeChanged(int index)
{
    Q_UNUSED(index)
    ShowEvaluationStatus(m_sizePreview->currentText());
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::AddRow()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Add row"), tr("Measurement name (formula identifier):"),
                                               QLineEdit::Normal, QString(), &ok);
    if (not ok || name.trimmed().isEmpty())
    {
        return;
    }

    if (not VSizeChart::IsValidRowName(name.trimmed()))
    {
        QMessageBox::warning(this, tr("Add row"),
                             tr("A name starts with a letter or an underscore and holds only letters, digits "
                                "and underscores."));
        return;
    }

    if (not m_chart->AddRow(name.trimmed()))
    {
        QMessageBox::warning(this, tr("Add row"), tr("The chart already holds a row named '%1'.").arg(name));
        return;
    }

    FillTable();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::RemoveRow()
{
    const int row = m_table->currentRow();
    if (row < 0 || not m_rowNames.contains(row))
    {
        return;
    }

    m_chart->RemoveRow(m_rowNames.value(row));
    FillTable();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::AddSize()
{
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Add size"), tr("Size header:"), QLineEdit::Normal,
                                               QString(), &ok);
    if (not ok || name.trimmed().isEmpty())
    {
        return;
    }

    if (not m_chart->AddSize(name.trimmed()))
    {
        QMessageBox::warning(this, tr("Add size"), tr("The chart already holds a size '%1'.").arg(name));
        return;
    }

    FillTable();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::RemoveSize()
{
    const int column = m_table->currentColumn();
    const QString header = CurrentSizeHeader(column);
    if (header.isEmpty())
    {
        return;
    }

    m_chart->RemoveSize(header);
    FillTable();
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::RenameSizeColumn(int column)
{
    // Name, Full name and Formula keep their meaning: only a size header is a name a person can pick freely.
    if (m_chart->IsReadOnly() || column < ColFirstSize)
    {
        return;
    }

    const QString from = CurrentSizeHeader(column);
    if (from.isEmpty())
    {
        return;
    }

    // The column the rename belongs to is the one that stays selected once the table is rebuilt.
    m_table->setCurrentCell(m_table->currentRow() < 0 ? 0 : m_table->currentRow(), column);

    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Rename size"), tr("Size header:"), QLineEdit::Normal, from,
                                               &ok);
    const QString to = name.trimmed();
    if (not ok || to.isEmpty() || to == from)
    {
        return;
    }

    if (not m_chart->RenameSize(from, to))
    {
        QMessageBox::warning(this, tr("Rename size"), tr("The chart already holds a size '%1'.").arg(to));
        return;
    }

    FillTable();

    // The check combo names the size that was just renamed, so the numbers on show are the ones of that column.
    if (const int index = m_sizePreview->findText(to); index >= 0)
    {
        m_sizePreview->setCurrentIndex(index);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::RenameSelectedSize()
{
    const int column = m_table->currentColumn();
    if (column < ColFirstSize)
    { // On the three fixed columns F2 is the cell editor it always was.
        m_table->edit(m_table->currentIndex());
        return;
    }

    RenameSizeColumn(column);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::ItemChanged(QTableWidgetItem *item)
{
    if (m_filling || item == nullptr || m_chart->IsReadOnly())
    {
        return;
    }

    const int row = item->row();
    const int column = item->column();
    const QString rowName = m_rowNames.value(row);

    if (rowName.isEmpty())
    {
        return;
    }

    const QString text = item->text().trimmed();

    // A size cell of a formula row is computed, never typed: Evaluate lets the formula win, so a value written here
    // would be invisible in the cell and wrong in the chart. The flag already refuses the editor; this is the belt.
    if (column >= ColFirstSize && not m_chart->Formula(rowName).isEmpty())
    {
        RefreshComputedCells();
        return;
    }

    if (column == ColName)
    {
        if (text == rowName)
        {
            return;
        }

        if (not VSizeChart::IsValidRowName(text) || m_chart->HasRow(text))
        {
            m_filling = true;
            item->setText(rowName);
            m_filling = false;
            QMessageBox::warning(this, tr("Rename row"),
                                 tr("The name has to be unique, start with a letter or an underscore and hold "
                                    "only letters, digits and underscores."));
            return;
        }

        // Rebuilding the row under a new name keeps its values.
        m_chart->AddRow(text, m_chart->FullName(rowName), m_chart->Formula(rowName));
        for (const auto &size : m_chart->Sizes())
        {
            if (m_chart->HasValue(rowName, size))
            {
                m_chart->SetValue(text, size, m_chart->Value(rowName, size));
            }
        }
        m_chart->RemoveRow(rowName);
        FillTable();
        return;
    }

    if (column == ColFullName)
    {
        m_chart->SetFullName(rowName, text);
    }
    else if (column == ColFormula)
    {
        m_chart->SetFormula(rowName, text);
    }
    else
    {
        if (text.isEmpty())
        {
            m_chart->RemoveValue(rowName, CurrentSizeHeader(column));
        }
        else
        {
            bool ok = false;
            const qreal value = QLocale::c().toDouble(text, &ok);
            if (not ok)
            {
                m_filling = true;
                item->setText(QString());
                m_filling = false;
                QMessageBox::warning(this, tr("Value"), tr("'%1' is not a number.").arg(text));
                return;
            }
            m_chart->SetValue(rowName, CurrentSizeHeader(column), value);
        }
    }

    // Anything that changed the chart changes what the formulas compute for every size, not only the edited cell.
    RefreshComputedCells();
    ShowEvaluationStatus(m_sizePreview->currentText());
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogSizeChart::SaveChart(const QString &fileName) -> bool
{
    QString error;
    if (not m_chart->SaveDocument(fileName, error))
    {
        QMessageBox::critical(this, tr("Save size chart"), error);
        return false;
    }

    m_fileName = fileName;
    setWindowTitle(tr("Size chart — %1").arg(QFileInfo(fileName).fileName()));
    m_status->setText(tr("Saved to %1").arg(fileName));
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::Save()
{
    if (m_fileName.isEmpty())
    {
        SaveAs();
        return;
    }

    SaveChart(m_fileName);
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::SaveAs()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save size chart"), m_fileName, SizeChartFilter(), nullptr,
                                                    VAbstractApplication::VApp()->NativeFileDialog());
    if (fileName.isEmpty())
    {
        return;
    }

    if (QFileInfo(fileName).suffix().isEmpty())
    {
        fileName += QStringLiteral(".vszc");
    }

    if (SaveChart(fileName))
    {
        m_fileName = fileName;
    }
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogSizeChart::ChartFileName() const -> QString
{
    return m_fileName;
}

//---------------------------------------------------------------------------------------------------------------------
auto DialogSizeChart::OpenChart(const QString &fileName) -> bool
{
    try
    {
        VSizeChartConverter converter(fileName);
        auto chart = new VSizeChart();
        chart->setXMLContent(converter.Convert());
        m_chart.reset(chart);
        m_fileName = fileName;
        setWindowTitle(tr("Size chart — %1").arg(QFileInfo(fileName).fileName()));
        FillTable();
        return true;
    }
    catch (const VException &e)
    {
        QMessageBox::critical(this, tr("Open size chart"), e.ErrorMessage());
        return false;
    }
}

//---------------------------------------------------------------------------------------------------------------------
void DialogSizeChart::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);

    m_units->setCurrentIndex(m_units->findData(UnitsToStr(m_chart->Units())));
    UpdateButtonsState();
}
