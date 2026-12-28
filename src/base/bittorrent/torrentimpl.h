/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2015-2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2006  Christophe Dumez <chris@qbittorrent.org>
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

#include "base/path.h"
#include "base/tagset.h"
#include "infohash.h"
#include "speedmonitor.h"
#include "sslparameters.h"
#include "torrent.h"
#include "torrentcontentlayout.h"
#include "torrentinfo.h"
#include "trackerentrystatus.h"

#include <QBitArray>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QMap>
#include <QObject>
#include <QQueue>
#include <QString>
#include <libtorrent/add_torrent_params.hpp>
#include <libtorrent/fwd.hpp>
#include <libtorrent/torrent_handle.hpp>
#include <libtorrent/torrent_info.hpp>
#include <libtorrent/torrent_status.hpp>

#include <functional>
#include <memory>

namespace BitTorrent
{
    class SessionImpl;
    struct LoadTorrentParams;

    enum class MoveStorageMode
    {
        FailIfExist,
        KeepExistingFiles,
        Overwrite
    };

    enum class MoveStorageContext
    {
        AdjustCurrentLocation,
        ChangeSavePath,
        ChangeDownloadPath
    };

    enum class MaintenanceJob
    {
        None,
        HandleMetadata
    };

    struct FileErrorInfo
    {
        lt::error_code error;
        lt::operation_t operation = lt::operation_t::unknown;
    };

    class TorrentImpl final : public Torrent
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(TorrentImpl)

    public:
        TorrentImpl(SessionImpl* const session, const lt::torrent_handle& nativeHandle, LoadTorrentParams params);
        ~TorrentImpl() override;

        [[nodiscard]] bool isValid() const;

        [[nodiscard]] Session* session() const override;

        [[nodiscard]] InfoHash infoHash() const override;
        [[nodiscard]] QString name() const override;
        [[nodiscard]] QDateTime creationDate() const override;
        [[nodiscard]] QString creator() const override;
        [[nodiscard]] QString comment() const override;
        void setComment(const QString& comment) override;
        [[nodiscard]] bool isPrivate() const override;
        [[nodiscard]] qlonglong totalSize() const override;
        [[nodiscard]] qlonglong wantedSize() const override;
        [[nodiscard]] qlonglong completedSize() const override;
        [[nodiscard]] qlonglong pieceLength() const override;
        [[nodiscard]] qlonglong wastedSize() const override;
        [[nodiscard]] QString currentTracker() const override;

        [[nodiscard]] bool isAutoTMMEnabled() const override;
        void setAutoTMMEnabled(const bool enabled) override;
        [[nodiscard]] Path savePath() const override;
        void setSavePath(const Path& path) override;
        [[nodiscard]] Path downloadPath() const override;
        void setDownloadPath(const Path& path) override;
        [[nodiscard]] Path actualStorageLocation() const override;
        [[nodiscard]] Path rootPath() const override;
        [[nodiscard]] Path contentPath() const override;
        [[nodiscard]] QString category() const override;
        [[nodiscard]] bool belongsToCategory(const QString& category) const override;
        [[nodiscard]] bool setCategory(const QString& category) override;

        [[nodiscard]] TagSet tags() const override;
        [[nodiscard]] bool hasTag(const Tag& tag) const override;
        [[nodiscard]] bool addTag(const Tag& tag) override;
        [[nodiscard]] bool removeTag(const Tag& tag) override;
        void clearTags() override;

        [[nodiscard]] int filesCount() const override;
        [[nodiscard]] int piecesCount() const override;
        [[nodiscard]] int piecesHave() const override;
        [[nodiscard]] qreal progress() const override;

        [[nodiscard]] QDateTime addedTime() const override;
        [[nodiscard]] QDateTime completedTime() const override;
        [[nodiscard]] QDateTime lastSeenComplete() const override;
        [[nodiscard]] qlonglong activeTime() const override;
        [[nodiscard]] qlonglong finishedTime() const override;
        [[nodiscard]] qlonglong timeSinceUpload() const override;
        [[nodiscard]] qlonglong timeSinceDownload() const override;
        [[nodiscard]] qlonglong timeSinceActivity() const override;

        [[nodiscard]] const ShareLimits& shareLimits() const override;
        void setShareLimits(ShareLimits shareLimits) override;
        [[nodiscard]] ShareLimits effectiveShareLimits() const override;

        [[nodiscard]] Path filePath(const int index) const override;
        [[nodiscard]] Path actualFilePath(const int index) const override;
        [[nodiscard]] qlonglong fileSize(const int index) const override;
        [[nodiscard]] PathList filePaths() const override;
        [[nodiscard]] PathList actualFilePaths() const override;
        [[nodiscard]] QList<DownloadPriority> filePriorities() const override;

        [[nodiscard]] TorrentInfo info() const override;
        [[nodiscard]] bool isFinished() const override;
        [[nodiscard]] bool isStopped() const override;
        [[nodiscard]] bool isQueued() const override;
        [[nodiscard]] bool isForced() const override;
        [[nodiscard]] bool isChecking() const override;
        [[nodiscard]] bool isDownloading() const override;
        [[nodiscard]] bool isMoving() const override;
        [[nodiscard]] bool isUploading() const override;
        [[nodiscard]] bool isCompleted() const override;
        [[nodiscard]] bool isActive() const override;
        [[nodiscard]] bool isInactive() const override;
        [[nodiscard]] bool isErrored() const override;
        [[nodiscard]] bool isSequentialDownload() const override;
        [[nodiscard]] bool hasFirstLastPiecePriority() const override;
        [[nodiscard]] TorrentState state() const override;
        [[nodiscard]] bool hasMetadata() const override;
        [[nodiscard]] bool hasMissingFiles() const override;
        [[nodiscard]] bool hasError() const override;
        [[nodiscard]] int queuePosition() const override;
        [[nodiscard]] QList<TrackerEntryStatus> trackers() const override;
        [[nodiscard]] QList<QUrl> urlSeeds() const override;
        [[nodiscard]] QString error() const override;
        [[nodiscard]] qlonglong totalDownload() const override;
        [[nodiscard]] qlonglong totalUpload() const override;
        [[nodiscard]] qlonglong eta() const override;
        [[nodiscard]] QList<qreal> filesProgress() const override;
        [[nodiscard]] int seedsCount() const override;
        [[nodiscard]] int peersCount() const override;
        [[nodiscard]] int leechsCount() const override;
        [[nodiscard]] int totalSeedsCount() const override;
        [[nodiscard]] int totalPeersCount() const override;
        [[nodiscard]] int totalLeechersCount() const override;
        [[nodiscard]] int downloadLimit() const override;
        [[nodiscard]] int uploadLimit() const override;
        [[nodiscard]] bool superSeeding() const override;
        [[nodiscard]] bool isDHTDisabled() const override;
        [[nodiscard]] bool isPEXDisabled() const override;
        [[nodiscard]] bool isLSDDisabled() const override;
        [[nodiscard]] QBitArray pieces() const override;
        [[nodiscard]] qreal distributedCopies() const override;
        [[nodiscard]] qreal realRatio() const override;
        [[nodiscard]] qreal popularity() const override;
        [[nodiscard]] int uploadPayloadRate() const override;
        [[nodiscard]] int downloadPayloadRate() const override;
        [[nodiscard]] qlonglong totalPayloadUpload() const override;
        [[nodiscard]] qlonglong totalPayloadDownload() const override;
        [[nodiscard]] int connectionsCount() const override;
        [[nodiscard]] int connectionsLimit() const override;
        [[nodiscard]] qlonglong nextAnnounce() const override;
        [[nodiscard]] TorrentAnnounceStatus announceStatus() const override;

        void setName(const QString& name) override;
        void setSequentialDownload(const bool enable) override;
        void setFirstLastPiecePriority(const bool enabled) override;
        void stop() override;
        void start(const TorrentOperatingMode mode = TorrentOperatingMode::AutoManaged) override;
        void forceReannounce(const int index = -1) override;
        void forceDHTAnnounce() override;
        void forceRecheck() override;
        void renameFile(const int index, const Path& path) override;
        void prioritizeFiles(const QList<DownloadPriority>& priorities) override;
        void setUploadLimit(const int limit) override;
        void setDownloadLimit(const int limit) override;
        void setSuperSeeding(const bool enable) override;
        void setDHTDisabled(const bool disable) override;
        void setPEXDisabled(const bool disable) override;
        void setLSDDisabled(const bool disable) override;
        void flushCache() const override;
        void addTrackers(QList<TrackerEntry> trackers) override;
        void removeTrackers(const QStringList& trackers) override;
        void replaceTrackers(QList<TrackerEntry> trackers) override;
        void addUrlSeeds(const QList<QUrl>& urlSeeds) override;
        void removeUrlSeeds(const QList<QUrl>& urlSeeds) override;
        [[nodiscard]] bool connectPeer(const PeerAddress& peerAddress) override;
        void clearPeers() override;
        void setMetadata(const TorrentInfo& torrentInfo) override;

        [[nodiscard]] StopCondition stopCondition() const override;
        void setStopCondition(const StopCondition stopCondition) override;
        [[nodiscard]] SSLParameters getSSLParameters() const override;
        void setSSLParameters(const SSLParameters& sslParams) override;
        [[nodiscard]] bool applySSLParameters();

        [[nodiscard]] QString createMagnetURI() const override;
        [[nodiscard]] nonstd::expected<QByteArray, QString> exportToBuffer() const override;
        [[nodiscard]] nonstd::expected<void, QString> exportToFile(const Path& path) const override;

        [[nodiscard]] QFuture<QList<PeerInfo>> fetchPeerInfo() const override;
        [[nodiscard]] QFuture<QList<QUrl>> fetchURLSeeds() const override;
        [[nodiscard]] QFuture<QList<int>> fetchPieceAvailability() const override;
        [[nodiscard]] QFuture<QBitArray> fetchDownloadingPieces() const override;
        [[nodiscard]] QFuture<QList<qreal>> fetchAvailableFileFractions() const override;

        [[nodiscard]] bool needSaveResumeData() const;

        // Session interface
        [[nodiscard]] lt::torrent_handle nativeHandle() const;

        [[nodiscard]] int fileIndexFromNative(const lt::file_index_t nativeFileIndex) const;

        void handleStateUpdate(const lt::torrent_status& nativeStatus);
        void handleFastResumeRejected();
        void handleFileCompleted(const lt::file_index_t nativeFileIndex);
        void handleFileError(FileErrorInfo fileError);
        void handleFileRenamed(const lt::file_index_t nativeFileIndex, const Path& newActualFilePath, const Path& oldActualFilePath);
        void handleFileRenameFailed(const lt::file_index_t nativeFileIndex);
        void handleMetadataReceived();
        void handleSaveResumeData(lt::add_torrent_params params);
        void handleTorrentChecked();
        void handleTorrentFinished();
        void handleQueueingModeChanged();
        void handleCategoryOptionsChanged();
        void handleAppendExtensionToggled();
        void handleUnwantedFolderToggled();
        void requestResumeData(const lt::resume_data_flags_t flags = {});
        void deferredRequestResumeData();
        void handleMoveStorageJobFinished(const Path& path, const MoveStorageContext context, const bool hasOutstandingJob);
        [[nodiscard]] TrackerEntryStatus updateTrackerEntryStatus(const lt::announce_entry& announceEntry, const QHash<lt::tcp::endpoint, QMap<int, int>>& updateInfo);
        void resetTrackerEntryStatuses();

    private:
        using EventTrigger = std::function<void()>;

        struct FileRenameInfo
        {
            int index = 0;
            int folderRenameJobID = -1;
        };

        struct FolderRenameInfo
        {
            int folderRenameJobID = -1;
            Path oldFolderPath{};
            Path newFolderPath{};
            QHash<int, Path> renamedFiles{};
            QList<int> failedFileIndexes{};
        };

        [[nodiscard]] std::shared_ptr<const lt::torrent_info> nativeTorrentInfo() const;

        void updateStatus(const lt::torrent_status& nativeStatus);
        void updateProgress();
        void updateState();

        [[nodiscard]] bool isMoveInProgress() const;

        void setAutoManaged(const bool enable);

        void doRenameFile(const int index, const Path& path, const int folderRenameJobID = -1);
        void doRenameFolder(const Path& oldFolderPath, const Path& newFolderPath) override;

        [[nodiscard]] Path makeActualPath(const int index, const Path& path) const;
        [[nodiscard]] Path makeUserPath(const Path& path) const;
        void adjustStorageLocation();
        void moveStorage(const Path& newPath, const MoveStorageContext context);
        void manageActualFilePaths();
        void applyFirstLastPiecePriority(const bool enabled);

        void prepareResumeData(lt::add_torrent_params resumeData);
        void endReceivedMetadataHandling(const Path& savePath, const PathList& fileNames);
        void reload();

        [[nodiscard]] nonstd::expected<lt::entry, QString> exportTorrent() const;

        template <typename Func>
        [[nodiscard]] QFuture<std::invoke_result_t<Func>> invokeAsync(Func&& func) const;

        SessionImpl* const m_session = nullptr;
        lt::torrent_handle m_nativeHandle;
        mutable lt::torrent_status m_nativeStatus;
        TorrentState m_state = TorrentState::Unknown;
        TorrentInfo m_torrentInfo;
        PathList m_filePaths;
        QHash<lt::file_index_t, int> m_indexMap;
        QList<DownloadPriority> m_filePriorities;
        QBitArray m_completedFiles;
        SpeedMonitor m_payloadRateMonitor;

        InfoHash m_infoHash;

        QDateTime m_creationDate;
        QString m_creator;
        QString m_comment;

        QDateTime m_addedTime;
        QDateTime m_completedTime;
        QDateTime m_lastSeenComplete;

        // m_moveFinishedTriggers is activated only when the following conditions are met:
        // all file rename jobs complete, all file move jobs complete
        QQueue<EventTrigger> m_moveFinishedTriggers;
        bool m_storageIsMoving = false;

        QQueue<FileRenameInfo> m_renamingFiles;
        QQueue<FolderRenameInfo> m_renamingFolders;
        int m_nextFolderRenameJobID = 0;

        QQueue<EventTrigger> m_statusUpdatedTriggers;

        MaintenanceJob m_maintenanceJob = MaintenanceJob::None;

        QList<TrackerEntryStatus> m_trackerEntryStatuses;
        mutable std::optional<TorrentAnnounceStatus> m_announceStatus;
        QList<QUrl> m_urlSeeds;
        FileErrorInfo m_lastFileError;

        // Persistent data
        QString m_name;
        Path m_savePath;
        Path m_downloadPath;
        QString m_category;
        TagSet m_tags;
        ShareLimits m_shareLimits;
        TorrentOperatingMode m_operatingMode = TorrentOperatingMode::AutoManaged;
        TorrentContentLayout m_contentLayout = TorrentContentLayout::Original;
        bool m_hasFinishedStatus = false;
        bool m_hasMissingFiles = false;
        bool m_hasFirstLastPiecePriority = false;
        bool m_useAutoTMM = false;
        bool m_isStopped = false;
        StopCondition m_stopCondition = StopCondition::None;
        SSLParameters m_sslParams;

        bool m_unchecked = false;

        mutable lt::add_torrent_params m_ltAddTorrentParams;

        int m_downloadLimit = 0;
        int m_uploadLimit = 0;

        QBitArray m_pieces;
        QList<std::int64_t> m_filesProgress;

        bool m_deferredRequestResumeDataInvoked = false;
    };
}
