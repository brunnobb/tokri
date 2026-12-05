#ifndef WINDOWSIZESETTINGS_H
#define WINDOWSIZESETTINGS_H

#include <QSettings>
#include <QString>

#include <algorithm>
#include <cmath>

// Default basket size, measured in thumbnail tiles (columns x rows).
// Values go from 1 to 7 in steps of 0.5, so a half row/column can peek out.
namespace WindowSizeSettings {

inline constexpr double Min = 1.0;
inline constexpr double Max = 7.0;
inline constexpr double Step = 0.5;
inline constexpr double DefaultColumns = 3.0;
inline constexpr double DefaultRows = 2.0;

inline const QString ColumnsKey = QStringLiteral("window/defaultColumns");
inline const QString RowsKey = QStringLiteral("window/defaultRows");

// Clamp to [Min, Max] and snap to the nearest half.
inline double normalized(double value)
{
    return std::clamp(std::round(value / Step) * Step, Min, Max);
}

inline QSettings store()
{
    // Same store as the other Tokri settings (see main.cpp).
    return QSettings(QSettings::NativeFormat, QSettings::UserScope,
                     QStringLiteral("Tokri"), QStringLiteral("Tokri"));
}

inline double columns()
{
    return normalized(store().value(ColumnsKey, DefaultColumns).toDouble());
}

inline double rows()
{
    return normalized(store().value(RowsKey, DefaultRows).toDouble());
}

inline void setColumns(double value) { store().setValue(ColumnsKey, normalized(value)); }
inline void setRows(double value) { store().setValue(RowsKey, normalized(value)); }

}

#endif // WINDOWSIZESETTINGS_H
