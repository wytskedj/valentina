/************************************************************************
 **
 **  @file   vgradedsizesview.h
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

#ifndef VGRADEDSIZESVIEW_H
#define VGRADEDSIZESVIEW_H

#include <QDialog>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

#include "vgradedgeometry.h"

class QComboBox;
class QGraphicsScene;
class QGraphicsView;
class QListWidget;
class QLabel;
class VContainer;
class VPattern;
class VSizeChart;

/**
 * @brief The VGradedSizesView class lets a patternmaker pick the sizes to stack and the anchor point
 * they are lined up on, draws the stack, and remembers the choice in the pattern.
 */
class VGradedSizesView final : public QDialog
{
    Q_OBJECT // NOLINT

public:
    VGradedSizesView(VPattern *doc, VContainer *data, const QSharedPointer<VSizeChart> &chart,
                     const QString &patternPath, QWidget *parent = nullptr);
    ~VGradedSizesView() override = default;

protected:
    void accept() override;

private slots:
    void Draw();
    void SizeToggled();

private:
    Q_DISABLE_COPY_MOVE(VGradedSizesView) // NOLINT

    VPattern *m_doc{nullptr};
    VContainer *m_data{nullptr};
    QSharedPointer<VSizeChart> m_chart{};
    QString m_patternPath{};

    QListWidget *m_sizes{nullptr};
    QComboBox *m_anchor{nullptr};
    QGraphicsScene *m_scene{nullptr};
    QGraphicsView *m_view{nullptr};
    QWidget *m_legend{nullptr};
    QLabel *m_status{nullptr};

    QVector<VGradedSizeGeometry> m_geometry{};

    /** @brief m_startupError a failure while filling the window, kept to be shown once the widgets exist. */
    QString m_startupError{};

    auto SelectedSizes() const -> QStringList;
    auto AnchorId() const -> quint32;
    auto CurrentSize() const -> QString;
    void FillAnchorList();
    auto PointName(quint32 id) const -> QString;
    void DrawStacked();
    void ReportFailure(const QString &message);
    void BuildScene();
    auto MeasurementRows() const -> QStringList;
};

#endif // VGRADEDSIZESVIEW_H
