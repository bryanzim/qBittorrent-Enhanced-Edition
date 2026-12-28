/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2023  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2017  Tony Gregerson <tony.gregerson@gmail.com>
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
#include "base/tagset.h"

#include <QAbstractItemModel>
#include <QtContainerFwd>

class QModelIndex;

class TagModelItem;

class TagFilterModel final : public QAbstractListModel
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TagFilterModel)

public:
    explicit TagFilterModel(QObject* const parent = nullptr);
    ~TagFilterModel() override;

    [[nodiscard]] static bool isSpecialItem(const QModelIndex& index);

    [[nodiscard]] QVariant data(const QModelIndex& index, const int role = Qt::DisplayRole) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;
    [[nodiscard]] QVariant headerData(const int section, const Qt::Orientation orientation, const int role) const override;
    [[nodiscard]] QModelIndex index(const int row, const int column, const QModelIndex& parent = {}) const override;
    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;

    [[nodiscard]] QModelIndex index(const Tag& tag) const;
    [[nodiscard]] Tag tag(const QModelIndex& index) const;

private slots:
    void tagAdded(const Tag& tag);
    void tagRemoved(const Tag& tag);
    void torrentTagAdded(BitTorrent::Torrent* const torrent, const Tag& tag);
    void torrentTagRemoved([[maybe_unused]] BitTorrent::Torrent* const torrent, const Tag& tag);
    void torrentsLoaded(const QList<BitTorrent::Torrent*>& torrents);
    void torrentAboutToBeRemoved(BitTorrent::Torrent* const torrent);

private:
    void populate();
    void addToModel(const Tag& tag, const int count);
    void removeFromModel(const int row);
    [[nodiscard]] bool isValidRow(const int row) const;
    [[nodiscard]] int findRow(const Tag& tag) const;
    [[nodiscard]] TagModelItem* findItem(const Tag& tag);
    [[nodiscard]] QList<TagModelItem*> findItems(const TagSet& tags);
    [[nodiscard]] TagModelItem* allTagsItem();
    [[nodiscard]] TagModelItem* untaggedItem();

    QList<TagModelItem> m_tagItems; // Index corresponds to its row
};
