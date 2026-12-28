/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2022  Mike Tzou (Chocobo1)
 * Copyright (C) 2015, 2019  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2006  Christophe Dumez
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#pragma once

#include "base/pathfwd.h"

#include <QMetaEnum>
#include <QtSystemDetection>

class QString;

class AddTorrentManager;
class WebUI;
struct QBtCommandLineParameters;

#ifdef Q_OS_WIN
inline namespace ApplicationSettingsEnums
{
    Q_NAMESPACE

    enum class MemoryPriority : int
    {
        Normal = 0,
        BelowNormal = 1,
        Medium = 2,
        Low = 3,
        VeryLow = 4
    };
    Q_ENUM_NS(MemoryPriority)
}
#endif

class IApplication
{
public:
    virtual ~IApplication() = default;

    [[nodiscard]] virtual QString instanceName() const = 0;
    virtual void setInstanceName(const QString& name) = 0;

    [[nodiscard]] virtual bool loadTranslation(const QString& locale) = 0;

    [[nodiscard]] virtual qint64 launchTimeSecsSinceEpoch() const = 0;

    // FileLogger properties
    [[nodiscard]] virtual bool isFileLoggerEnabled() const = 0;
    virtual void setFileLoggerEnabled(const bool value) = 0;
    [[nodiscard]] virtual Path fileLoggerPath() const = 0;
    virtual void setFileLoggerPath(const Path& path) = 0;
    [[nodiscard]] virtual bool isFileLoggerBackup() const = 0;
    virtual void setFileLoggerBackup(const bool value) = 0;
    [[nodiscard]] virtual bool isFileLoggerDeleteOld() const = 0;
    virtual void setFileLoggerDeleteOld(const bool value) = 0;
    [[nodiscard]] virtual int fileLoggerMaxSize() const = 0;
    virtual void setFileLoggerMaxSize(const int bytes) = 0;
    [[nodiscard]] virtual int fileLoggerAge() const = 0;
    virtual void setFileLoggerAge(const int value) = 0;
    [[nodiscard]] virtual int fileLoggerAgeType() const = 0;
    virtual void setFileLoggerAgeType(const int value) = 0;

    [[nodiscard]] virtual int memoryWorkingSetLimit() const = 0;
    virtual void setMemoryWorkingSetLimit(const int size) = 0;

    virtual void sendTestEmail() = 0;

#ifdef Q_OS_WIN
    [[nodiscard]] virtual MemoryPriority processMemoryPriority() const = 0;
    virtual void setProcessMemoryPriority(const MemoryPriority priority) = 0;
#endif

    [[nodiscard]] virtual AddTorrentManager* addTorrentManager() const = 0;
#ifndef DISABLE_WEBUI
    [[nodiscard]] virtual WebUI* webUI() const = 0;
#endif
};
