/************************************************************************
 **
 **  @file   vsizechart.cpp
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

#include "vsizechart.h"

#include <QDomElement>
#include <QDomNode>
#include <QDomNodeList>
#include <QHash>
#include <QLatin1String>
#include <QLocale>
#include <QRegularExpression>
#include <QScopedPointer>
#include <QSet>
#include <QSharedPointer>

#include "../ifc/xml/vsizechartconverter.h"
#include "../qmuparser/qmuparsererror.h"
#include "../vpatterndb/calculator.h"
#include "../vpatterndb/variables/vmeasurement.h"
#include "../vpatterndb/vcontainer.h"

#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
#include "../vmisc/compatibility.h"
#endif

using namespace Qt::Literals::StringLiterals;

const QString VSizeChart::TagSizeChart = QStringLiteral("size-chart");
const QString VSizeChart::TagSizes = QStringLiteral("sizes");
const QString VSizeChart::TagSize = QStringLiteral("size");
const QString VSizeChart::TagMeasurements = QStringLiteral("measurements");
const QString VSizeChart::TagM = QStringLiteral("m");
const QString VSizeChart::TagV = QStringLiteral("v");
const QString VSizeChart::TagCalculations = QStringLiteral("calculations");
const QString VSizeChart::TagCalculation = QStringLiteral("calculation");

const QString VSizeChart::AttrName = QStringLiteral("name");
const QString VSizeChart::AttrFullName = QStringLiteral("full-name");
const QString VSizeChart::AttrFormula = QStringLiteral("formula");
const QString VSizeChart::AttrSize = QStringLiteral("size");
const QString VSizeChart::AttrText = QStringLiteral("text");

//---------------------------------------------------------------------------------------------------------------------
VSizeChart::VSizeChart(QObject *parent)
  : VDomDocument(parent)
{
}

//---------------------------------------------------------------------------------------------------------------------
VSizeChart::VSizeChart(Unit unit, QObject *parent)
  : VDomDocument(parent)
{
    CreateEmptyFile(unit);
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::Clear()
{
    VDomDocument::Clear();
    m_units = Unit::Cm;
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::CreateEmptyFile(Unit unit)
{
    this->clear();

    QDomElement root = this->createElement(TagSizeChart);
    root.appendChild(createComment(QStringLiteral("Size chart created with Valentina "
                                                 "(https://smart-pattern.com.ua/).")));
    root.appendChild(CreateElementWithText(TagVersion, VSizeChartConverter::SizeChartMaxVerStr));
    root.appendChild(CreateElementWithText(QStringLiteral("read-only"), falseStr));
    root.appendChild(createElement(QStringLiteral("notes")));
    root.appendChild(CreateElementWithText(QStringLiteral("unit"), UnitsToStr(unit)));
    root.appendChild(createElement(TagSizes));
    root.appendChild(createElement(TagMeasurements));

    this->appendChild(root);
    insertBefore(createProcessingInstruction(QStringLiteral("xml"),
                                             QStringLiteral("version=\"1.0\" encoding=\"UTF-8\"")),
                 this->firstChild());

    m_units = unit;
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::setXMLContent(const QString &fileName)
{
    VDomDocument::setXMLContent(fileName);
    m_units = ReadUnits();
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::SaveSchema() const -> QString
{
    return VSizeChartConverter::CurrentSchema;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::ReadUnits() const -> Unit
{
    Unit units = StrToUnits(UniqueTagText(QStringLiteral("unit"), UnitsToStr(Unit::Cm)));

    if (units == Unit::Px)
    {
        units = Unit::Cm;
    }

    return units;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::Units() const -> Unit
{
    return m_units;
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::SetUnits(Unit unit)
{
    if (setTagText(QStringLiteral("unit"), UnitsToStr(unit)))
    {
        m_units = unit;
    }
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::IsReadOnly() const -> bool
{
    return UniqueTagText(QStringLiteral("read-only"), falseStr) == trueStr;
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::SetReadOnly(bool ro)
{
    setTagText(QStringLiteral("read-only"), ro ? trueStr : falseStr);
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::Notes() const -> QString
{
    return UniqueTagText(QStringLiteral("notes"));
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::SetNotes(const QString &text)
{
    setTagText(QStringLiteral("notes"), text);
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::Sizes() const -> QStringList
{
    return SizeNames();
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::SizeNames() const -> QStringList
{
    QStringList names;

    const QDomElement sizes = UniqueTag(TagSizes);
    if (sizes.isNull())
    {
        return names;
    }

    const QDomNodeList list = sizes.elementsByTagName(TagSize);
    const int count = list.count();
    names.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        names.append(list.at(i).toElement().attribute(AttrName));
    }

    return names;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::AddSize(const QString &name) -> bool
{
    const QString sizeName = name.simplified();
    if (sizeName.isEmpty() || IsReadOnly() || SizeNames().contains(sizeName))
    {
        return false;
    }

    if (QDomElement sizes = UniqueTag(TagSizes); not sizes.isNull())
    {
        QDomElement element = createElement(TagSize);
        SetAttribute(element, AttrName, sizeName);
        sizes.appendChild(element);
        return true;
    }

    return false;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::RemoveSize(const QString &name) -> bool
{
    if (IsReadOnly())
    {
        return false;
    }

    QDomElement sizes = UniqueTag(TagSizes);
    if (sizes.isNull())
    {
        return false;
    }

    const QDomNodeList list = sizes.elementsByTagName(TagSize);
    for (int i = 0; i < list.count(); ++i)
    {
        const QDomElement element = list.at(i).toElement();
        if (element.attribute(AttrName) == name)
        {
            sizes.removeChild(element);

            // Values that pointed at the removed header go with it, otherwise the file could not be saved.
            if (const QDomElement measurements = MeasurementsElement(); not measurements.isNull())
            {
                const QDomNodeList rows = measurements.elementsByTagName(TagM);
                for (int row = 0; row < rows.count(); ++row)
                {
                    if (QDomElement m = rows.at(row).toElement(); not m.isNull())
                    {
                        const QDomNodeList values = m.elementsByTagName(TagV);
                        for (int v = values.count() - 1; v >= 0; --v)
                        {
                            const QDomElement cell = values.at(v).toElement();
                            if (cell.attribute(AttrSize) == name)
                            {
                                m.removeChild(cell);
                            }
                        }
                    }
                }
            }

            return true;
        }
    }

    return false;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::RenameSize(const QString &from, const QString &to) -> bool
{
    if (IsReadOnly())
    {
        return false;
    }

    const QString sizeName = to.simplified();
    if (sizeName.isEmpty())
    {
        return false;
    }

    QDomElement size = EnsureSize(from);
    if (size.isNull())
    {
        return false;
    }

    if (sizeName == from)
    { // Nothing to change, and nothing is touched.
        return true;
    }

    if (SizeNames().contains(sizeName))
    {
        return false;
    }

    // The column keeps its element, so its position among the sizes and every value under it stay where they are.
    SetAttribute(size, AttrName, sizeName);

    if (const QDomElement measurements = MeasurementsElement(); not measurements.isNull())
    {
        const QDomNodeList rows = measurements.elementsByTagName(TagM);
        for (int row = 0; row < rows.count(); ++row)
        {
            if (QDomElement m = rows.at(row).toElement(); not m.isNull())
            {
                const QDomNodeList values = m.elementsByTagName(TagV);
                for (int v = 0; v < values.count(); ++v)
                {
                    if (QDomElement cell = values.at(v).toElement(); cell.attribute(AttrSize) == from)
                    {
                        SetAttribute(cell, AttrSize, sizeName);
                    }
                }
            }
        }
    }

    return true;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::MeasurementsElement() const -> QDomElement
{
    return UniqueTag(TagMeasurements);
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::FindRow(const QString &name) const -> QDomElement
{
    const QDomElement measurements = MeasurementsElement();
    if (measurements.isNull())
    {
        return {};
    }

    const QDomNodeList list = measurements.elementsByTagName(TagM);
    for (int i = 0; i < list.count(); ++i)
    {
        const QDomElement element = list.at(i).toElement();
        if (element.attribute(AttrName) == name)
        {
            return element;
        }
    }

    return {};
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::RowNames() const -> QStringList
{
    QStringList names;

    const QDomElement measurements = MeasurementsElement();
    if (measurements.isNull())
    {
        return names;
    }

    const QDomNodeList list = measurements.elementsByTagName(TagM);
    const int count = list.count();
    names.reserve(count);
    for (int i = 0; i < count; ++i)
    {
        names.append(list.at(i).toElement().attribute(AttrName));
    }

    return names;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::HasRow(const QString &name) const -> bool
{
    return not FindRow(name).isNull();
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::IsValidRowName(const QString &name) -> bool
{
    static const QRegularExpression nameRegExp(QStringLiteral("^[A-Za-z_][A-Za-z0-9_]*$"));
    return nameRegExp.match(name).hasMatch();
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::AddRow(const QString &name, const QString &fullName, const QString &formula) -> bool
{
    const QString rowName = name.simplified();
    if (IsReadOnly() || not IsValidRowName(rowName) || HasRow(rowName))
    {
        return false;
    }

    QDomElement measurements = MeasurementsElement();
    if (measurements.isNull())
    {
        return false;
    }

    QDomElement element = createElement(TagM);
    SetAttribute(element, AttrName, rowName);

    if (not fullName.isEmpty())
    {
        SetAttribute(element, AttrFullName, fullName);
    }

    if (not formula.simplified().isEmpty())
    {
        SetAttribute(element, AttrFormula, formula);
    }

    measurements.appendChild(element);
    return true;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::RemoveRow(const QString &name) -> bool
{
    if (IsReadOnly())
    {
        return false;
    }

    QDomElement measurements = MeasurementsElement();
    if (measurements.isNull())
    {
        return false;
    }

    const QDomNodeList list = measurements.elementsByTagName(TagM);
    for (int i = 0; i < list.count(); ++i)
    {
        const QDomElement element = list.at(i).toElement();
        if (element.attribute(AttrName) == name)
        {
            measurements.removeChild(element);
            return true;
        }
    }

    return false;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::EnsureRow(const QString &name) -> QDomElement
{
    if (QDomElement row = FindRow(name); not row.isNull())
    {
        return row;
    }

    QDomElement measurements = MeasurementsElement();
    if (measurements.isNull())
    {
        return {};
    }

    QDomElement element = createElement(TagM);
    SetAttribute(element, AttrName, name);
    measurements.appendChild(element);
    return element;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::FullName(const QString &name) const -> QString
{
    return FindRow(name).attribute(AttrFullName);
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::SetFullName(const QString &name, const QString &text)
{
    if (QDomElement row = EnsureRow(name); not row.isNull())
    {
        SetAttributeOrRemoveIf<QString>(row, AttrFullName, text, [](const QString &value) { return value.isEmpty(); });
    }
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::Formula(const QString &name) const -> QString
{
    return FindRow(name).attribute(AttrFormula);
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::SetFormula(const QString &name, const QString &formula)
{
    if (QDomElement row = EnsureRow(name); not row.isNull())
    {
        SetAttributeOrRemoveIf<QString>(row, AttrFormula, formula.simplified(), [](const QString &value)
                                        { return value.isEmpty(); });
    }
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::FindValue(const QString &name, const QString &size) const -> QDomElement
{
    const QDomElement row = FindRow(name);
    if (row.isNull())
    {
        return {};
    }

    const QDomNodeList list = row.elementsByTagName(TagV);
    for (int i = 0; i < list.count(); ++i)
    {
        const QDomElement cell = list.at(i).toElement();
        if (cell.attribute(AttrSize) == size)
        {
            return cell;
        }
    }

    return {};
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::HasValue(const QString &name, const QString &size) const -> bool
{
    return not FindValue(name, size).isNull();
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::MissingRows(const QString &size) const -> QStringList
{
    QStringList missing;

    const QStringList rows = RowNames();
    for (const QString &row : rows)
    {
        if (not Formula(row).simplified().isEmpty())
        { // A row computed from the other rows needs no value of its own.
            continue;
        }

        if (not HasValue(row, size))
        {
            missing.append(row);
        }
    }

    return missing;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::Value(const QString &name, const QString &size) const -> qreal
{
    const QDomElement cell = FindValue(name, size);
    if (cell.isNull())
    {
        return 0;
    }

    return QLocale::c().toDouble(cell.text().trimmed());
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::SetValue(const QString &name, const QString &size, qreal value)
{
    QDomElement row = EnsureRow(name);
    if (row.isNull() || EnsureSize(size).isNull())
    {
        return;
    }

    QLocale const locale = QLocale::c();
    const QString text = locale.toString(value).remove(LocaleGroupSeparator(locale));

    if (QDomElement cell = FindValue(name, size); not cell.isNull())
    {
        if (QDomNode const child = cell.firstChild(); not child.isNull() && child.isText())
        {
            child.toText().setData(text);
        }
        else
        {
            cell.appendChild(createTextNode(text));
        }
        return;
    }

    QDomElement cell = createElement(TagV);
    SetAttribute(cell, AttrSize, size);
    cell.appendChild(createTextNode(text));
    row.appendChild(cell);
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::EnsureSize(const QString &name) const -> QDomElement
{
    const QDomElement sizes = UniqueTag(TagSizes);
    if (sizes.isNull())
    {
        return {};
    }

    const QDomNodeList list = sizes.elementsByTagName(TagSize);
    for (int i = 0; i < list.count(); ++i)
    {
        if (const QDomElement element = list.at(i).toElement(); element.attribute(AttrName) == name)
        {
            return element;
        }
    }

    return {};
}

//---------------------------------------------------------------------------------------------------------------------
void VSizeChart::RemoveValue(const QString &name, const QString &size)
{
    if (QDomElement cell = FindValue(name, size); not cell.isNull())
    {
        if (QDomNode parent = cell.parentNode(); not parent.isNull())
        {
            parent.removeChild(cell);
        }
    }
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::Evaluate(const QString &size, QString *error) const -> QMap<QString, qreal>
{
    if (error != nullptr)
    {
        *error = QString();
    }

    QMap<QString, qreal> result;

    const QStringList rows = RowNames();
    if (rows.isEmpty())
    {
        return result;
    }

    const bool sizeDeclared = SizeNames().contains(size);

    Unit const unit = Units();
    VContainer container(nullptr, &unit, VContainer::UniqueNamespace());

    QHash<QString, QString> pending;
    for (const auto &row : rows)
    {
        const QString formula = Formula(row).simplified();
        if (formula.isEmpty())
        {
            result.insert(row, sizeDeclared ? Value(row, size) : 0);
            auto variable = QSharedPointer<VMeasurement>::create(static_cast<quint32>(result.size()),
                                                                 row,
                                                                 0,
                                                                 0,
                                                                 0,
                                                                 result.value(row));
            variable->SetGuiText(FullName(row));
            container.AddVariable(variable);
        }
        else
        {
            pending.insert(row, formula);
        }
    }

    QHash<QString, QString> failures;
    bool progress = true;
    while (not pending.isEmpty() && progress)
    {
        progress = false;
        QList<QString> resolved;

        for (auto it = pending.constBegin(); it != pending.constEnd(); ++it)
        {
            try
            {
                QScopedPointer<Calculator> const calculator(new Calculator());
                const qreal value = calculator->EvalFormula(container.DataVariables(), it.value());
                result.insert(it.key(), value);
                auto variable = QSharedPointer<VMeasurement>::create(static_cast<quint32>(result.size()),
                                                                     it.key(),
                                                                     0,
                                                                     0,
                                                                     0,
                                                                     value);
                variable->SetGuiText(FullName(it.key()));
                container.AddVariable(variable);
                resolved.append(it.key());
                progress = true;
            }
            catch (qmu::QmuParserError &e)
            {
                failures.insert(it.key(), e.GetMsg());
            }
        }

        for (const auto &row : resolved)
        {
            pending.remove(row);
            failures.remove(row);
        }
    }

    if (not pending.isEmpty())
    {
        const QSet<QString> known(rows.constBegin(), rows.constEnd());
        static const QRegularExpression identifierRegExp(QStringLiteral("\\b[A-Za-z_][A-Za-z0-9_]*\\b"));

        QString unknownName;
        for (auto it = pending.constBegin(); it != pending.constEnd(); ++it)
        {
            QRegularExpressionMatchIterator match = identifierRegExp.globalMatch(it.value());
            while (match.hasNext())
            {
                const QString identifier = match.next().captured(0);
                if (not known.contains(identifier))
                {
                    unknownName = identifier;
                    break;
                }
            }

            if (not unknownName.isEmpty())
            {
                break;
            }
        }

        if (error != nullptr)
        {
            if (not unknownName.isEmpty())
            {
                *error = tr("Unknown measurement name '%1' in a formula.").arg(unknownName);
            }
            else
            {
                const QString row = pending.constBegin().key();
                *error = tr("A formula cycle makes '%1' impossible to compute: %2")
                             .arg(row, failures.value(row));
            }
        }

        return {};
    }

    return result;
}

//---------------------------------------------------------------------------------------------------------------------
auto VSizeChart::ApplyColumn(VContainer *data, const QString &size, QString *error,
                             const QHash<QString, QString> &names) const -> bool
{
    if (data == nullptr)
    {
        return false;
    }

    if (not SizeNames().contains(size))
    {
        if (error != nullptr)
        {
            *error = tr("The chart has no size column '%1'.").arg(size);
        }
        return false;
    }

    QString evaluateError;
    const QMap<QString, qreal> values = Evaluate(size, &evaluateError);
    if (values.isEmpty() && not evaluateError.isEmpty())
    {
        if (error != nullptr)
        {
            *error = evaluateError;
        }
        return false;
    }

    const Unit patternUnit = data->GetPatternUnit() != nullptr ? *data->GetPatternUnit() : Unit::Cm;

    quint32 index = 0;
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
    {
        const qreal value = UnitConvertor(it.value(), Units(), patternUnit);

        // A pattern whose measurement is named after a custom one writes `@hw` in its formulas while the chart's
        // row is `hw`: the '@' marks the person's own name for the measurement, not a second measurement, so the
        // value has to land where the formulas look for it.
        const QString variable = names.value(it.key(), it.key());

        // Switching the chosen column must replace the old values, not leave them next to the new ones.
        data->RemoveVariable(it.key());
        if (variable != it.key())
        {
            data->RemoveVariable(variable);
        }

        auto measurement = QSharedPointer<VMeasurement>::create(data,
                                                               index,
                                                               variable,
                                                               value,
                                                               Formula(it.key()),
                                                               true);
        measurement->SetGuiText(FullName(it.key()));
        data->AddVariable(measurement);
        ++index;
    }

    return true;
}
