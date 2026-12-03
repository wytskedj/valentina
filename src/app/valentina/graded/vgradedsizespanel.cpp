/************************************************************************
 **
 **  @file   vgradedsizespanel.cpp
 **  @author Valentina project
 **  @date   15 6, 2025
 **
 **  @brief  The detail view's dock for the graded stack: which sizes, which pieces, and the point each
 **          piece is lined up on.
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

#include "vgradedsizespanel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariant>


//---------------------------------------------------------------------------------------------------------------------
VGradedSizesPanel::VGradedSizesPanel(QWidget *parent)
  : QWidget(parent)
{
    m_hint = tr("Pick the sizes and the pieces, then draw.");

    m_sizes = new QListWidget(this);
    m_sizes->setMinimumWidth(140);

    m_draw = new QPushButton(tr("Draw"), this);
    auto *clear = new QPushButton(tr("Clear"), this);

    m_layout = new QCheckBox(tr("Put the graded sizes on the layout sheet"), this);
    m_layout->setChecked(true);
    m_layout->setToolTip(tr("Every graded size becomes its own detail when a layout is generated or exported."));

    m_status = new QLabel(m_hint, this);
    m_status->setWordWrap(true);

    auto *buttons = new QHBoxLayout();
    buttons->addWidget(m_draw);
    buttons->addWidget(clear);
    buttons->addStretch(1);

    m_piecesLayout = new QVBoxLayout();
    m_piecesLayout->setContentsMargins(0, 0, 0, 0);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("Sizes to stack"), this));
    layout->addWidget(m_sizes, 1);
    layout->addWidget(new QLabel(tr("Pieces and their anchor points"), this));
    layout->addLayout(m_piecesLayout);
    layout->addWidget(m_layout);
    layout->addLayout(buttons);
    layout->addWidget(m_status);

    connect(m_draw, &QPushButton::clicked, this, &VGradedSizesPanel::DrawRequested);
    connect(clear, &QPushButton::clicked, this, &VGradedSizesPanel::ClearRequested);
    connect(m_sizes, &QListWidget::itemChanged, this, &VGradedSizesPanel::SizeToggled);
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesPanel::SetSizes(const QStringList &sizes, const QString &current, const QStringList &selected)
{
    const QSignalBlocker blocker(m_sizes);
    m_sizes->clear();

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
            item->setCheckState(selected.contains(size) ? Qt::Checked : Qt::Unchecked);
        }
    }

    if (m_status->text().isEmpty())
    {
        m_status->setText(m_hint);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesPanel::SetPieces(const QVector<VGradedPieceChoice> &pieces)
{
    ClearRows();

    m_rows.reserve(pieces.size());
    for (const VGradedPieceChoice &piece : pieces)
    {
        auto *check = new QCheckBox(piece.name, this);
        check->setChecked(piece.graded);

        auto *anchor = new QComboBox(this);
        anchor->setMinimumWidth(120);
        for (const VGradedAnchor &candidate : piece.anchors)
        {
            anchor->addItem(candidate.name, QVariant::fromValue(candidate.id));
        }

        if (piece.selectedAnchor != 0)
        {
            const int index = anchor->findData(QVariant::fromValue(piece.selectedAnchor));
            if (index != -1)
            {
                anchor->setCurrentIndex(index);
            }
        }

        // A piece without a chosen point cannot be drawn, so it cannot be ticked either.
        check->setEnabled(anchor->count() > 0);
        anchor->setEnabled(anchor->count() > 0);
        if (anchor->count() == 0)
        {
            check->setChecked(false);
            check->setToolTip(tr("This piece has no point to line its sizes up on."));
        }

        auto *row = new QHBoxLayout();
        row->setContentsMargins(0, 0, 0, 0);
        row->addWidget(check, 1);
        row->addWidget(anchor);
        m_piecesLayout->addLayout(row);

        Row entry;
        entry.pieceId = piece.pieceId;
        entry.check = check;
        entry.anchor = anchor;
        m_rows.append(entry);
    }

    if (pieces.isEmpty())
    {
        auto *empty = new QLabel(tr("This pattern has no pieces yet."), this);
        empty->setWordWrap(true);
        m_piecesLayout->addWidget(empty);
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesPanel::ClearRows()
{
    m_rows.clear();

    while (QLayoutItem *item = m_piecesLayout->takeAt(0))
    {
        if (QWidget *widget = item->widget(); widget != nullptr)
        {
            widget->deleteLater();
        }
        else if (QLayout *layout = item->layout(); layout != nullptr)
        {
            while (QLayoutItem *child = layout->takeAt(0))
            {
                if (QWidget *childWidget = child->widget(); childWidget != nullptr)
                {
                    childWidget->deleteLater();
                }
                delete child;
            }
            delete layout;
        }
        delete item;
    }
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesPanel::SetStatus(const QString &message)
{
    m_status->setText(message.isEmpty() ? m_hint : message);
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesPanel::SetDrawing(bool drawing)
{
    m_draw->setEnabled(not drawing);
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesPanel::SelectedSizes() const -> QStringList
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
auto VGradedSizesPanel::SelectedPieces() const -> QHash<quint32, quint32>
{
    QHash<quint32, quint32> pieces;
    for (const Row &row : m_rows)
    {
        if (row.check == nullptr || row.anchor == nullptr || not row.check->isChecked())
        {
            continue;
        }

        const QVariant data = row.anchor->currentData();
        if (data.isValid() && data.toUInt() != 0)
        {
            pieces.insert(row.pieceId, data.toUInt());
        }
    }
    return pieces;
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesPanel::SizeToggled()
{
    m_status->setText(m_hint);
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedSizesPanel::IncludeInLayout() const -> bool
{
    return m_layout != nullptr && m_layout->isChecked();
}
