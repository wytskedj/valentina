/************************************************************************
 **
 **  @file   vsizechart.h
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

#ifndef VSIZECHART_H
#define VSIZECHART_H

#include <QCoreApplication>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QtGlobal>

#include "../ifc/xml/vdomdocument.h"
#include "../vmisc/def.h"

class QDomElement;
class VContainer;

/**
 * @brief The VSizeChart class is a brand's size chart: free-text size headers plus one row per
 * measurement, each row either holding explicit values per size or a formula over the other rows.
 */
class VSizeChart final : public VDomDocument
{
    Q_OBJECT // NOLINT

public:
    explicit VSizeChart(QObject *parent = nullptr);
    explicit VSizeChart(Unit unit, QObject *parent = nullptr);
    ~VSizeChart() override = default;

    void setXMLContent(const QString &fileName) override;
    auto SaveSchema() const -> QString override;
    void Clear() override;

    auto Units() const -> Unit;
    void SetUnits(Unit unit);

    auto IsReadOnly() const -> bool;
    void SetReadOnly(bool ro);

    auto Notes() const -> QString;
    void SetNotes(const QString &text);

    auto Sizes() const -> QStringList;
    auto AddSize(const QString &name) -> bool;
    auto RemoveSize(const QString &name) -> bool;

    /**
     * @brief RenameSize changes the header of one size column and leaves the column where it is, with its values.
     *
     * The header text is the key a column is stored under, both in `<size name="...">` and in every `<v size="...">`
     * of that column, so a rename touches both and nothing else. Refused for an empty or blank target, a target
     * another size already holds, a source the chart does not know, and a read-only chart; renaming a size to itself
     * is a no-op that succeeds. The header stays free text: `32/34` is as valid as `S`.
     */
    auto RenameSize(const QString &from, const QString &to) -> bool;

    auto RowNames() const -> QStringList;
    auto HasRow(const QString &name) const -> bool;
    auto AddRow(const QString &name, const QString &fullName = QString(), const QString &formula = QString()) -> bool;
    auto RemoveRow(const QString &name) -> bool;

    auto FullName(const QString &name) const -> QString;
    void SetFullName(const QString &name, const QString &text);

    auto Formula(const QString &name) const -> QString;
    void SetFormula(const QString &name, const QString &formula);

    auto HasValue(const QString &name, const QString &size) const -> bool;
    auto Value(const QString &name, const QString &size) const -> qreal;

    /**
     * @brief MissingRows names the rows of this chart that have no value for @p size. Only rows the chart
     * declares are judged: a measurement the chart never heard of keeps whatever the pattern holds for it, so it
     * is never reported here. A row with a formula needs no value of its own, because the other rows compute it.
     */
    auto MissingRows(const QString &size) const -> QStringList;
    void SetValue(const QString &name, const QString &size, qreal value);
    void RemoveValue(const QString &name, const QString &size);

    /** Evaluates every row for one size column. A row with a formula wins over its stored values.
     * Returns an empty map and an error text on a cycle or an unknown reference. */
    auto Evaluate(const QString &size, QString *error = nullptr) const -> QMap<QString, qreal>;

    /** Puts one evaluated column into a pattern's container as ordinary measurements, converting
     * the chart's unit to the pattern unit. @p names maps a row name to the container variable that receives it,
     * for a pattern whose formulas name the measurement differently; a row missing from the map lands under its
     * own name. */
    auto ApplyColumn(VContainer *data, const QString &size, QString *error = nullptr,
                     const QHash<QString, QString> &names = {}) const -> bool;

    static auto IsValidRowName(const QString &name) -> bool;

    static const QString TagSizeChart;
    static const QString TagSizes;
    static const QString TagSize;
    static const QString TagMeasurements;
    static const QString TagM;
    static const QString TagV;
    static const QString TagCalculations;
    static const QString TagCalculation;

    static const QString AttrName;
    static const QString AttrFullName;
    static const QString AttrFormula;
    static const QString AttrSize;
    static const QString AttrText;

private:
    Q_DISABLE_COPY_MOVE(VSizeChart) // NOLINT

    Unit m_units{Unit::Cm};

    void CreateEmptyFile(Unit unit);
    auto ReadUnits() const -> Unit;

    auto SizeNames() const -> QStringList;
    auto FindRow(const QString &name) const -> QDomElement;
    auto EnsureRow(const QString &name) -> QDomElement;
    auto EnsureSize(const QString &name) const -> QDomElement;
    auto FindValue(const QString &name, const QString &size) const -> QDomElement;
    auto MeasurementsElement() const -> QDomElement;
};

#endif // VSIZECHART_H
