// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>
#include <optional>
namespace KDEGlance {
struct OfficeConverter {QString executable;bool calligra=false;};
inline std::optional<OfficeConverter> officeConverter(const QString &suffix={}) {
    QString office=QStringLiteral("/usr/bin/libreoffice");
    if(!QFileInfo(office).isExecutable())office=QStandardPaths::findExecutable(QStringLiteral("libreoffice"));
    if(!office.isEmpty())return OfficeConverter{office,false};
    // Calligra 26.12 produced an empty PPTX PDF in real conversion tests.
    // Wide spreadsheets lost cells too. Do not advertise those importers,
    // or untested macro/template formats.
    // Only the native, batch converter is supported. No office server, browser
    // runtime or persistent UNO process is installed or started.
    const QStringList supported{QStringLiteral("odt"),QStringLiteral("doc"),QStringLiteral("docx"),QStringLiteral("odp"),QStringLiteral("ppt")};
    if(!suffix.isEmpty() && !supported.contains(suffix))return std::nullopt;
    auto calligra=QStandardPaths::findExecutable(QStringLiteral("calligraconverter"));
    if(!calligra.isEmpty())return OfficeConverter{calligra,true};
    return std::nullopt;
}
}
