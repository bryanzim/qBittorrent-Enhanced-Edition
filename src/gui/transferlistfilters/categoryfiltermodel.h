/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2016-2025  Vladimir Golovnev <glassez@yandex.ru>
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

#include "base/bittorrent/torrent.h"

#include <QAbstractItemModel>
#include <QtContainerFwd>

class QModelIndex;

class CategoryModelItem;

class CategoryFilterModel final : public QAbstractItemModel
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(CategoryFilterModel)

public:
    explicit CategoryFilterModel(QObject* const parent = nullptr);
    ~CategoryFilterModel();

    [[nodiscard]] static bool isSpecialItem(const QModelIndex& index);

    [[nodiscard]] int columnCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, const int role = Qt::DisplayRole) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;
    [[nodiscard]] QVariant headerData(const int section, const Qt::Orientation orientation, const int role) const override;
    [[nodiscard]] QModelIndex index(const int row, const int column, const QModelIndex& parent = {}) const override;
    [[nodiscard]] QModelIndex parent(const QModelIndex& index) const override;
    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;

    [[nodiscard]] QModelIndex index(const QString& categoryName) const;
    [[nodiscard]] QString categoryName(const QModelIndex& index) const;

private slots:
    void categoryAdded(const QString& categoryName);
    void categoryRemoved(const QString& categoryName);
    void torrentsLoaded(const QList<BitTorrent::Torrent*>& torrents);
    void torrentAboutToBeRemoved(BitTorrent::Torrent* const torrent);
    void torrentCategoryChanged(BitTorrent::Torrent* const torrent, const QString& oldCategory);
    void subcategoriesSupportChanged();

private:
    void populate();
    [[nodiscard]] QModelIndex index(CategoryModelItem* const item) const;
    [[nodiscard]] CategoryModelItem* findItem(const QString& fullName) const;

    CategoryModelItem* m_rootItem = nullptr;
};
