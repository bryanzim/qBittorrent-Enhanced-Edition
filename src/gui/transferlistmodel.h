/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2015-2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2010  Christophe Dumez <chris@qbittorrent.org>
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

#include <QAbstractListModel>
#include <QColor>
#include <QHash>
#include <QIcon>
#include <QList>
#include <boost/multi_index/hashed_index.hpp>
#include <boost/multi_index/random_access_index.hpp>
#include <boost/multi_index/tag.hpp>
#include <boost/multi_index_container.hpp>

namespace BitTorrent
{
    class InfoHash;
}

class TransferListModel final : public QAbstractListModel
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TransferListModel)

public:
    enum Column
    {
        TR_QUEUE_POSITION,
        TR_NAME,
        TR_SIZE,
        TR_TOTAL_SIZE,
        TR_PROGRESS,
        TR_STATUS,
        TR_SEEDS,
        TR_PEERS,
        TR_DLSPEED,
        TR_UPSPEED,
        TR_ETA,
        TR_RATIO,
        TR_POPULARITY,
        TR_CATEGORY,
        TR_TAGS,
        TR_ADD_DATE,
        TR_SEED_DATE,
        TR_TRACKER,
        TR_DLLIMIT,
        TR_UPLIMIT,
        TR_AMOUNT_DOWNLOADED,
        TR_AMOUNT_UPLOADED,
        TR_AMOUNT_DOWNLOADED_SESSION,
        TR_AMOUNT_UPLOADED_SESSION,
        TR_AMOUNT_LEFT,
        TR_TIME_ELAPSED,
        TR_SAVE_PATH,
        TR_COMPLETED,
        TR_RATIO_LIMIT,
        TR_SEEN_COMPLETE_DATE,
        TR_LAST_ACTIVITY,
        TR_AVAILABILITY,
        TR_DOWNLOAD_PATH,
        TR_INFOHASH_V1,
        TR_INFOHASH_V2,
        TR_REANNOUNCE,
        TR_PRIVATE,
        TR_CREATE_DATE,

        NB_COLUMNS
    };

    enum DataRole
    {
        UnderlyingDataRole = Qt::UserRole,
        AdditionalUnderlyingDataRole
    };

    explicit TransferListModel(QObject* const parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, const int role = Qt::DisplayRole) const override;
    [[nodiscard]] bool setData(const QModelIndex& index, const QVariant& value, const int role) override;
    [[nodiscard]] QVariant headerData(const int section, const Qt::Orientation orientation, const int role) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;

    [[nodiscard]] BitTorrent::Torrent* torrentHandle(const QModelIndex& index) const;

private slots:
    void addTorrents(const QList<BitTorrent::Torrent*>& torrents);
    void handleTorrentAboutToBeRemoved(BitTorrent::Torrent* const torrent);
    void handleTorrentStatusUpdated(BitTorrent::Torrent* const torrent);
    void handleTorrentsUpdated(const QList<BitTorrent::Torrent*>& torrents);

private:
    [[nodiscard]] int getTorrentRow(BitTorrent::Torrent* const torrent) const;

    void configure();
    void loadUIThemeResources();
    [[nodiscard]] QString displayValue(const BitTorrent::Torrent* const torrent, const int column) const;
    [[nodiscard]] QVariant internalValue(const BitTorrent::Torrent* const torrent, const int column, const bool alt) const;
    [[nodiscard]] QIcon getIconByState(const BitTorrent::TorrentState state) const;

    using TorrentList = boost::multi_index_container<
        BitTorrent::Torrent*,
        boost::multi_index::indexed_by<
            boost::multi_index::random_access<boost::multi_index::tag<struct ByIndex>>,
            boost::multi_index::hashed_unique<boost::multi_index::tag<struct ByHandle>, boost::multi_index::identity<BitTorrent::Torrent*>>>>;
    TorrentList m_torrents;
    const QHash<BitTorrent::TorrentState, QString> m_statusStrings;
    // row text colors
    QHash<BitTorrent::TorrentState, QColor> m_stateThemeColors;

    enum class HideZeroValuesMode
    {
        Never,
        Stopped,
        Always
    };

    HideZeroValuesMode m_hideZeroValuesMode = HideZeroValuesMode::Never;
    bool m_useTorrentStatesColors = false;

    // cached icons
    QIcon m_checkingIcon;
    QIcon m_completedIcon;
    QIcon m_downloadingIcon;
    QIcon m_errorIcon;
    QIcon m_movingIcon;
    QIcon m_stoppedIcon;
    QIcon m_queuedIcon;
    QIcon m_stalledDLIcon;
    QIcon m_stalledUPIcon;
    QIcon m_uploadingIcon;
};

Q_DECLARE_METATYPE(TransferListModel::Column)
