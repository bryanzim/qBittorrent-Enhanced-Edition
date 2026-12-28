/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2022-2024  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2012  Christophe Dumez <chris@qbittorrent.org>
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

/**
 * Utility functions related to file system.
 */

#include "base/3rdparty/expected.hpp"
#include "base/global.h"
#include "base/pathfwd.h"

#include <QString>

class QDateTime;
class QStringView;

namespace Utils::Fs
{
    [[nodiscard]] qint64 computePathSize(const Path& path);
    [[nodiscard]] qint64 freeDiskSpaceOnPath(const Path& path);

    [[nodiscard]] bool isValidFileName(const QStringView name);
    [[nodiscard]] bool isRegularFile(const Path& path);
    [[nodiscard]] bool isDir(const Path& path);
    [[nodiscard]] bool isReadable(const Path& path);
    [[nodiscard]] bool isWritable(const Path& path);
    [[nodiscard]] bool isNetworkFileSystem(const Path& path);
    [[nodiscard]] QDateTime lastModified(const Path& path);
    [[nodiscard]] bool isSameFile(const Path& path1, const Path& path2);

    [[nodiscard]] QString toValidFileName(QStringView name, const QString& pad = u"_"_s);
    [[nodiscard]] Path toAbsolutePath(const Path& path);
    [[nodiscard]] Path toCanonicalPath(const Path& path);

    [[nodiscard]] bool copyFile(const Path& from, const Path& to);
    [[nodiscard]] bool renameFile(const Path& from, const Path& to);
    [[nodiscard]] nonstd::expected<void, QString> removeFile(const Path& path);
    [[nodiscard]] nonstd::expected<void, QString> moveFileToTrash(const Path& path);
    [[nodiscard]] bool mkdir(const Path& dirPath);
    [[nodiscard]] bool mkpath(const Path& dirPath);
    [[nodiscard]] bool rmdir(const Path& dirPath);
    void removeDirRecursively(const Path& path);
    [[nodiscard]] bool smartRemoveEmptyFolderTree(const Path& path);

    [[nodiscard]] Path homePath();
    [[nodiscard]] Path tempPath();
}
