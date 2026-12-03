/************************************************************************
 **
 **  @file   vgradedpiecedialog.cpp
 **  @author Valentina project
 **  @date   3 12, 2025
 **
 **  @brief  The dialog behind "Grade..." in a detail's own context menu: which size chart columns this
 **          piece is graded in, the point of the piece they are lined up on, and whether the stack draws a
 **          seam allowance.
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

#include "vgradedpiecedialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <utility>

//---------------------------------------------------------------------------------------------------------------------
VGradedPieceDialog::VGradedPieceDialog(const QString &pieceName, const QStringList &sizes,
                                       const QString &currentSize, const QStringList &selectedSizes,
                                       const QVector<VGradedAnchor> &anchors, quint32 anchorId, bool seamAllowance,
                                       QWidget *parent)
  : QDialog(parent),
    m_sizes(sizes),
    m_currentSize(currentSize)
{
    setWindowTitle(tr("Grade %1").arg(pieceName));
    setModal(true);

    auto *layout = new QVBoxLayout(this);

    auto *intro = new QLabel(tr("The ticked sizes are drawn on top of each other, lined up on the anchor point."),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto *sizesBox = new QGroupBox(tr("Sizes"), this);
    auto *sizesLayout = new QVBoxLayout(sizesBox);

    auto *scroll = new QScrollArea(sizesBox);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *rows = new QWidget(scroll);
    auto *rowsLayout = new QVBoxLayout(rows);
    rowsLayout->setContentsMargins(0, 0, 0, 0);

    m_boxes.reserve(m_sizes.size());
    for (const QString &size : std::as_const(m_sizes))
    {
        const bool current = size == m_currentSize;
        auto *box = new QCheckBox(current ? tr("%1 (this pattern)").arg(size) : size, rows);

        if (current)
        { // Every other size is laid against this one, so it can never leave the stack.
            box->setChecked(true);
            box->setEnabled(false);
        }
        else
        {
            box->setChecked(selectedSizes.contains(size));
            connect(box, &QCheckBox::toggled, this, &VGradedPieceDialog::UpdateOkState);
        }

        // Not "size": QWidget already has a Q_PROPERTY of that name, and a QString never converts to its QSize,
        // so the write was dropped and every reader got an empty string back.
        box->setProperty(GradedSizeProperty, size);
        m_boxes.append(box);
        rowsLayout->addWidget(box);
    }
    rowsLayout->addStretch();

    scroll->setWidget(rows);
    sizesLayout->addWidget(scroll);
    layout->addWidget(sizesBox, 1);

    auto *form = new QFormLayout();

    m_anchor = new QComboBox(this);
    for (const VGradedAnchor &anchor : anchors)
    {
        m_anchor->addItem(anchor.name, anchor.id);
    }

    if (const int row = m_anchor->findData(anchorId); row > 0)
    {
        m_anchor->setCurrentIndex(row);
    }
    form->addRow(tr("Anchor point"), m_anchor);

    m_allowance = new QCheckBox(tr("Seam allowance"), this);
    m_allowance->setChecked(seamAllowance);
    m_allowance->setToolTip(tr("Draw the graded sizes with their seam allowance as well as their seam line."));
    form->addRow(QString(), m_allowance);

    layout->addLayout(form);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QPushButton *remove = m_buttons->addButton(tr("Remove grading"), QDialogButtonBox::DestructiveRole);
    remove->setToolTip(tr("Forget this piece's grading: no stack, and no sizes on the layout sheet."));

    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(remove, &QPushButton::clicked, this,
            [this]() -> void
            {
                m_cleared = true;
                accept();
            });

    layout->addWidget(m_buttons);

    resize(360, 460);
    UpdateOkState();
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedPieceDialog::SelectedSizes() const -> QStringList
{
    QStringList sizes;
    for (const QCheckBox *box : m_boxes)
    {
        if (box->isChecked())
        {
            sizes.append(box->property(GradedSizeProperty).toString());
        }
    }

    return sizes;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedPieceDialog::SelectedAnchor() const -> quint32
{
    bool ok = false;
    const quint32 id = m_anchor->currentData().toUInt(&ok);
    return ok ? id : 0;
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedPieceDialog::SeamAllowance() const -> bool
{
    return m_allowance != nullptr && m_allowance->isChecked();
}

//---------------------------------------------------------------------------------------------------------------------
auto VGradedPieceDialog::Cleared() const -> bool
{
    return m_cleared;
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedPieceDialog::UpdateOkState()
{
    if (m_buttons == nullptr)
    {
        return;
    }

    // The pattern's own size alone is not a stack, so OK waits for one more size or an anchor.
    bool another = false;
    for (const QCheckBox *box : m_boxes)
    {
        if (box->isEnabled() && box->isChecked())
        {
            another = true;
            break;
        }
    }

    if (QPushButton *ok = m_buttons->button(QDialogButtonBox::Ok))
    {
        ok->setEnabled(another);
    }
}
