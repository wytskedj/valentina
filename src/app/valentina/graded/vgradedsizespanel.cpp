/************************************************************************
 **
 **  @file   vgradedsizespanel.cpp
 **  @author Valentina project
 **  @date   3 12, 2025
 **
 **  @brief  The dock that holds the graded sizes controls: which size chart columns to stack, the anchor
 **          point they are lined up on, the action that draws them and one line of status.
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
    m_hint = tr("Pick the sizes, then draw.");

    m_sizes = new QListWidget(this);
    m_sizes->setMinimumWidth(140);

    m_anchor = new QComboBox(this);
    m_anchor->setMinimumWidth(140);

    m_draw = new QPushButton(tr("Draw"), this);
    auto *clear = new QPushButton(tr("Clear"), this);

    m_status = new QLabel(m_hint, this);
    m_status->setWordWrap(true);

    auto *buttons = new QHBoxLayout();
    buttons->addWidget(m_draw);
    buttons->addWidget(clear);
    buttons->addStretch(1);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("Sizes to stack"), this));
    layout->addWidget(m_sizes, 1);
    layout->addWidget(new QLabel(tr("Anchor point"), this));
    layout->addWidget(m_anchor);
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
void VGradedSizesPanel::SetAnchors(const QVector<VGradedAnchor> &anchors, quint32 selected)
{
    const QSignalBlocker blocker(m_anchor);
    m_anchor->clear();

    for (const VGradedAnchor &anchor : anchors)
    {
        m_anchor->addItem(anchor.name, QVariant::fromValue(anchor.id));
    }

    if (selected != 0)
    {
        const int index = m_anchor->findData(QVariant::fromValue(selected));
        if (index != -1)
        {
            m_anchor->setCurrentIndex(index);
        }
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
auto VGradedSizesPanel::AnchorId() const -> quint32
{
    const QVariant data = m_anchor->currentData();
    return data.isValid() ? data.toUInt() : 0;
}

//---------------------------------------------------------------------------------------------------------------------
void VGradedSizesPanel::SizeToggled()
{
    m_status->setText(m_hint);
}
