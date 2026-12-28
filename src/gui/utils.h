/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2024  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2017  Mike Tzou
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

class QPixmap;
class QPoint;
class QSize;
class QString;
class QWidget;

class Tag;

namespace Utils::Gui
{
    [[nodiscard]] bool isDarkTheme();

    [[nodiscard]] QPixmap scaledPixmap(const Path& path, const int height = 0);

    [[nodiscard]] QSize smallIconSize(const QWidget* const widget = nullptr);
    [[nodiscard]] QSize mediumIconSize(const QWidget* const widget = nullptr);
    [[nodiscard]] QSize largeIconSize(const QWidget* const widget = nullptr);

    [[nodiscard]] QPoint screenCenter(const QWidget* const w);

    void openPath(const Path& path);
    void openFolderSelect(const Path& path);

    [[nodiscard]] QString tagToWidgetText(const Tag& tag);
    [[nodiscard]] Tag widgetTextToTag(const QString& text);
}
