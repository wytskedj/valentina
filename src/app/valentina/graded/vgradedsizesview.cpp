/************************************************************************
 **
 **  @file   vgradedsizesview.cpp
 **  @author Valentina project
 **  @date   15 6, 2025
 **
 **  @brief  Window stacking the same pattern pieces at several size chart columns, lined up on one
 **          anchor point, with a legend naming the stroke style of every size.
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

#include "vgradedsizesview.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMap>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPolygonF>
#include <QProgressDialog>
#include <QPushButton>
#include <QSharedPointer>
#include <QVBoxLayout>
#include <QVariant>
#include <QVector>
#include <QtGlobal>

#include "../ifc/xml/vtoolrecord.h"
#include "../vformat/vsizechart.h"
#include "../vgeometry/vpointf.h"
#include "../vmisc/exception/vexception.h"
#include "../vpatterndb/variables/vmeasurement.h"
#include "../vpatterndb/vcontainer.h"
#include "../xml/vpattern.h"
#include "vgradedsizesengine.h"

#include <exception>
#include <utility>

namespace
{
/** The stroke styles a graded size cycles through. The pattern's own size is always solid and thicker. */
auto GradedPenStyle(qsizetype index) -> Qt::PenStyle
{
    switch (index % 5)
    {
        case 1:
            return Qt::DashLine;
        case 2:
            return Qt::DotLine;
        case 3:
            return Qt::DashDotLine;
        case 4:
            return Qt::DashDotDotLine;
        case 0:
        default:
            return Qt::SolidLine;
    }
}

const int currentSizePenWidth = 3;
const int otherSizePenWidth = 2;

auto GradedPen(qsizetype index, bool current) -> QPen
{
    QPen pen;
    pen.setStyle(current ? Qt::SolidLine : GradedPenStyle(index));
    pen.setWidth(current ? currentSizePenWidth : otherSizePenWidth);
    pen.setCosmetic(true);
    return pen;
}

const int legendRowHeight = 22;
const int legendMargin = 6;
const int legendSwatchLeft = 4;
const int legendSwatchWidth = 44;

/**
 * @brief The VGradedLegend class paints one row per size: the stroke style as a swatch and the size
 * name exactly as the chart spells it.
 */
class VGradedLegend final : public QWidget
{
public:
    struct Entry
    {
        Qt::PenStyle style{Qt::SolidLine};
        QString label{};
        bool current{false};
    };

    explicit VGradedLegend(QWidget *parent = nullptr)
      : QWidget(parent)
    {
        setMinimumWidth(180);
        setFixedHeight(2 * legendMargin);
    }

    void SetEntries(const QVector<Entry> &entries)
    {
        m_entries = entries;
        setFixedHeight(static_cast<int>(m_entries.size()) * legendRowHeight + 2 * legendMargin);
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event)

        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        int y = legendMargin;
        for (const Entry &entry : m_entries)
        {
            QPen pen;
            pen.setStyle(entry.style);
            pen.setWidth(entry.current ? currentSizePenWidth : otherSizePenWidth);
            painter.setPen(pen);
            painter.drawLine(legendSwatchLeft, y + legendRowHeight / 2, legendSwatchLeft + legendSwatchWidth,
                             y + legendRowHeight / 2);

            QFont font = painter.font();
            font.setBold(entry.current);
            painter.setFont(font);
            painter.setPen(palette().color(QPalette::WindowText));
            painter.drawText(legendSwatchLeft + legendSwatchWidth + 8, y,
                             width() - legendSwatchLeft - legendSwatchWidth - 8, legendRowHeight,
                             Qt::AlignVCenter | Qt::AlignLeft, entry.label);
            y += legendRowHeight;
        }
    }

private:
    QVector<Entry> m_entries{};
};
} // namespace

//---------------------------------------------------------------------------------------------------------------------
VGradedSizesView::VGradedSizesView(VPattern *doc, VContainer *data, const QSharedPointer<VSizeChart> &chart,
                                   const QString &patternPath, QWidget *parent)
  : QDialog(parent),
    m_doc(doc),
    m_data(data),
    m_chart(chart),
    m_patternPath(patternPath)
{
    setWindowTitle(tr("Graded sizes"));
    resize(1000, 700);

    m_sizes = new QListWidget(this);
    m_sizes->setMinimumWidth(160);

    const QString current = CurrentSize();
    const QStringList saved = m_doc->GradedSizes();
    const QStringList sizes = m_chart.isNull() ? QStringList() : m_chart->Sizes();
    for (const QString &size : sizes)
    {
        auto *item = new QListWidgetItem(size, m_sizes);
        if (size == current)
        { // The pattern's own size sets the coordinate space, so it is always part of the stack.
            item->setFlags(item->flags() & ~Qt::ItemIsUserCheckable);
            item->setCheckState(Qt::Checked);
        }
        else
        {
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(saved.contains(size) ? Qt::Checked : Qt::Unchecked);
        }
    }

    m_anchor = new QComboBox(this);
    m_anchor->setMinimumWidth(160);
    try
    {
        FillAnchorList();
    }
    catch (const VException &e)
    { // A window that cannot list the anchors still opens and says why.
        m_startupError = e.ErrorMessage();
    }
    catch (const std::exception &e)
    {
        m_startupError = QString::fromUtf8(e.what());
    }

    auto *drawButton = new QPushButton(tr("Draw"), this);
    auto *closeButton = new QPushButton(tr("Close"), this);

    auto *leftLayout = new QVBoxLayout();
    leftLayout->addWidget(new QLabel(tr("Sizes to stack"), this));
    leftLayout->addWidget(m_sizes, 1);
    leftLayout->addWidget(new QLabel(tr("Anchor point"), this));
    leftLayout->addWidget(m_anchor);
    leftLayout->addWidget(drawButton);

    m_scene = new QGraphicsScene(this);
    m_view = new QGraphicsView(m_scene, this);
    m_view->setRenderHint(QPainter::Antialiasing, true);
    m_view->setDragMode(QGraphicsView::ScrollHandDrag);

    auto *legend = new VGradedLegend(this);
    m_legend = legend;
    m_status = new QLabel(m_startupError.isEmpty() ? tr("Pick the sizes, then draw.") : m_startupError, this);
    m_status->setWordWrap(true);

    auto *rightLayout = new QVBoxLayout();
    rightLayout->addWidget(legend);
    rightLayout->addWidget(m_status);
    rightLayout->addStretch(1);

    auto *stackLayout = new QHBoxLayout();
    stackLayout->addWidget(m_view, 1);
    stackLayout->addLayout(rightLayout);

    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch(1);
    buttonLayout->addWidget(closeButton);

    auto *root = new QVBoxLayout(this);
    auto *top = new QHBoxLayout();
    top->addLayout(leftLayout);
    top->addLayout(stackLayout, 1);
    root->addLayout(top, 1);
    root->addLayout(buttonLayout);

    connect(drawButton, &QPushButton::clicked, this, &VGradedSizesView::Draw);
    connect(closeButton, &QPushButton::clicked, this, &VGradedSizesView::accept);
    connect(m_sizes, &QListWidget::itemChanged, this, &VGradedSizesView::SizeToggled);
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesView::CurrentSize() const -> QString
{
    return m_doc->SizeChartColumn();
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesView::PointName(quint32 id) const -> QString
{
    const QSharedPointer<VPointF> point = VAbstractPattern::GeometricPoint(m_data, id);
    if (point.isNull())
    {
        return QString::number(id);
    }

    if (QString name = point->ObjectName(); not name.isEmpty())
    {
        return name;
    }

    return QString::number(id);
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesView::FillAnchorList()
{
    m_anchor->clear();

    // The history holds curves, arcs and records whose object is gone; only real points can be an anchor.
    const QVector<quint32> candidates = m_doc->GradedAnchorCandidates(m_data);
    for (const quint32 id : candidates)
    {
        m_anchor->addItem(PointName(id), QVariant::fromValue(id));
    }

    if (const quint32 savedAnchor = m_doc->GradedAnchorId(); savedAnchor != 0)
    {
        const int index = m_anchor->findData(QVariant::fromValue(savedAnchor));
        if (index != -1)
        {
            m_anchor->setCurrentIndex(index);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesView::AnchorId() const -> quint32
{
    const QVariant data = m_anchor->currentData();
    return data.isValid() ? data.toUInt() : 0;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesView::SelectedSizes() const -> QStringList
{
    QStringList selected;
    for (int i = 0; i < m_sizes->count(); ++i)
    {
        const QListWidgetItem *item = m_sizes->item(i);
        if (item->checkState() == Qt::Checked)
        {
            selected.append(item->text());
        }
    }
    return selected;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesView::MeasurementRows() const -> QStringList
{
    QStringList rows;
    const QMap<QString, QSharedPointer<VMeasurement>> measurements = m_data->DataMeasurements();
    for (auto it = measurements.constBegin(); it != measurements.constEnd(); ++it)
    {
        rows.append(it.key());
    }
    return rows;
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesView::SizeToggled()
{
    m_status->setText(tr("Pick the sizes, then draw."));
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesView::Draw()
{
    // Nothing the stack needs may end the program: a bad id or a refused file has to leave the window open.
    try
    {
        DrawStacked();
    }
    catch (const VException &e)
    {
        ReportFailure(e.ErrorMessage());
    }
    catch (const std::exception &e)
    {
        ReportFailure(QString::fromUtf8(e.what()));
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesView::ReportFailure(const QString &message)
{
    // The status bar holds one line; the whole text, warnings included, goes to the message box and the log.
    const QString firstLine = message.section(u'\n', 0, 0).trimmed();
    m_status->setText(firstLine);
    qWarning("Graded sizes: %s", qUtf8Printable(message));
    QMessageBox::critical(this, tr("Graded sizes"), firstLine);
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesView::DrawStacked()
{
    const QStringList sizes = SelectedSizes();
    if (sizes.size() < 2)
    {
        QMessageBox::information(this, tr("Graded sizes"), tr("Pick at least two sizes to stack."));
        return;
    }

    if (m_chart.isNull())
    {
        QMessageBox::critical(this, tr("Graded sizes"), tr("This pattern has no size chart loaded."));
        return;
    }

    if (AnchorId() == 0)
    {
        QMessageBox::information(this, tr("Graded sizes"), tr("Pick the point the sizes are lined up on."));
        return;
    }

    if (m_doc->IsModified())
    { // The helper process reads the pattern from disk; unsaved edits would be missing from the stack.
        QMessageBox::information(this, tr("Graded sizes"),
                                 tr("Save the pattern first. The sizes are evaluated from the file on disk."));
        return;
    }

    const QStringList rows = MeasurementRows();
    for (const QString &size : sizes)
    {
        const QStringList missing = VGradedSizes::MissingValues(*m_chart, rows, size);
        if (not missing.isEmpty())
        {
            QMessageBox::critical(this, tr("Graded sizes"),
                                  tr("Size '%1' has no value for: %2.\nNothing was drawn.")
                                      .arg(size, missing.join(QStringLiteral(", "))));
            return;
        }
    }

    QProgressDialog progress(tr("Evaluating the sizes..."), tr("Cancel"), 0, static_cast<int>(sizes.size()), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setValue(0);

    QString error;
    // The helper works on a copy: the person has this very pattern open, and Valentina refuses a second
    // process the lock it already holds. The chart and the measurement file are linked by relative paths,
    // so they travel along to the same relative place next to the copy.
    QStringList companionFiles;
    for (const QString &companion : {m_doc->SizeChartPath(), m_doc->MPath()})
    {
        if (not companion.isEmpty())
        {
            companionFiles.append(companion);
        }
    }

    m_geometry = VGradedSizes::Evaluate(
        m_patternPath, companionFiles, sizes, AnchorId(), &error,
        [&progress](const QString &size) -> bool
        {
            progress.setLabelText(QCoreApplication::translate("VGradedSizesView", "Evaluated size %1").arg(size));
            progress.setValue(progress.value() + 1);
            QCoreApplication::processEvents();
            return not progress.wasCanceled();
        });

    progress.close();

    if (m_geometry.isEmpty())
    {
        ReportFailure(error);
        return;
    }

    m_status->setText(tr("%1 sizes stacked on point '%2'.").arg(m_geometry.size()).arg(PointName(AnchorId())));
    BuildScene();
}
//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesView::BuildScene()
{
    m_scene->clear();

    const QString current = CurrentSize();

    QPointF currentAnchor;
    bool haveCurrentAnchor = false;
    for (const VGradedSizeGeometry &geometry : m_geometry)
    {
        if (geometry.size == current)
        {
            currentAnchor = geometry.anchor;
            haveCurrentAnchor = true;
            break;
        }
    }

    if (not haveCurrentAnchor)
    {
        m_status->setText(tr("The pattern's own size '%1' was not evaluated.").arg(current));
        return;
    }

    auto AddSize = [this, current, currentAnchor](const VGradedSizeGeometry &geometry, qsizetype styleIndex)
    {
        const bool isCurrent = geometry.size == current;
        const QPen pen = GradedPen(styleIndex, isCurrent);
        const QPointF shift = currentAnchor - geometry.anchor;

        for (auto it = geometry.pieces.constBegin(); it != geometry.pieces.constEnd(); ++it)
        {
            for (const QPolygonF &polygon : it.value().seam)
            {
                QPainterPath path;
                path.addPolygon(polygon.translated(shift));
                m_scene->addPath(path, pen);
            }

            // The seam allowance is drawn thinner so a stack of sizes stays readable.
            QPen allowancePen = pen;
            allowancePen.setWidth(1);
            for (const QPolygonF &polygon : it.value().allowance)
            {
                QPainterPath path;
                path.addPolygon(polygon.translated(shift));
                m_scene->addPath(path, allowancePen);
            }
        }
    };

    // Every size but the pattern's own first, so the pattern's own size sits on top of the stack.
    for (qsizetype i = 0; i < m_geometry.size(); ++i)
    {
        if (m_geometry.at(i).size != current)
        {
            AddSize(m_geometry.at(i), i);
        }
    }
    for (qsizetype i = 0; i < m_geometry.size(); ++i)
    {
        if (m_geometry.at(i).size == current)
        {
            AddSize(m_geometry.at(i), i);
        }
    }

    QVector<VGradedLegend::Entry> entries;
    entries.reserve(m_geometry.size());
    for (qsizetype i = 0; i < m_geometry.size(); ++i)
    {
        const bool isCurrent = m_geometry.at(i).size == current;
        VGradedLegend::Entry entry;
        entry.style = isCurrent ? Qt::SolidLine : GradedPenStyle(i);
        entry.label = m_geometry.at(i).size + (isCurrent ? tr(" (this pattern)") : QString());
        entry.current = isCurrent;
        entries.append(entry);
    }

    if (auto *legend = dynamic_cast<VGradedLegend *>(m_legend); legend != nullptr)
    {
        legend->SetEntries(entries);
    }

    m_view->fitInView(m_scene->itemsBoundingRect(), Qt::KeepAspectRatio);
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesView::accept()
{
    if (not m_chart.isNull())
    {
        try
        {
            m_doc->SetGradedSizes(SelectedSizes());
            m_doc->SetGradedAnchorId(AnchorId());
        }
        catch (const VException &e)
        { // The choice is a convenience; an unwritten one must not close the process.
            ReportFailure(e.ErrorMessage());
            return;
        }
        catch (const std::exception &e)
        {
            ReportFailure(QString::fromUtf8(e.what()));
            return;
        }
    }

    QDialog::accept();
}
