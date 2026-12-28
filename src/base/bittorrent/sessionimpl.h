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

#include "addtorrentparams.h"
#include "base/net/downloadmanager.h"
#include "base/path.h"
#include "base/settingvalue.h"
#include "base/utils/thread.h"
#include "cachestatus.h"
#include "categoryoptions.h"
#include "session.h"
#include "sessionstatus.h"
#include "torrentinfo.h"

#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QMap>
#include <QMutex>
#include <QPointer>
#include <QSet>
#include <QThreadPool>
#include <QtContainerFwd>
#include <libtorrent/fwd.hpp>
#include <libtorrent/portmap.hpp>
#include <libtorrent/torrent_handle.hpp>

#include <chrono>
#include <functional>
#include <utility>
#include <vector>

class QString;
class QTimer;
class QUrl;

template <typename T>
class QFuture;

class BandwidthScheduler;
class FileSearcher;
class FilterParserThread;
class FreeDiskSpaceChecker;
class KeyValueDataStorage;
class NativeSessionExtension;

struct FileSearchResult;

namespace BitTorrent
{
    enum class MoveStorageMode;
    enum class MoveStorageContext;

    class InfoHash;
    class ResumeDataStorage;
    class Torrent;
    class TorrentContentRemover;
    class TorrentDescriptor;
    class TorrentImpl;
    class Tracker;

    struct LoadTorrentParams;
    struct TrackerEntry;

    struct SessionMetricIndices
    {
        struct
        {
            int hasIncomingConnections = -1;
            int sentPayloadBytes = -1;
            int recvPayloadBytes = -1;
            int sentBytes = -1;
            int recvBytes = -1;
            int sentIPOverheadBytes = -1;
            int recvIPOverheadBytes = -1;
            int sentTrackerBytes = -1;
            int recvTrackerBytes = -1;
            int recvRedundantBytes = -1;
            int recvFailedBytes = -1;
        } net;

        struct
        {
            int numPeersConnected = -1;
            int numPeersUpDisk = -1;
            int numPeersDownDisk = -1;
        } peer;

        struct
        {
            int dhtBytesIn = -1;
            int dhtBytesOut = -1;
            int dhtNodes = -1;
        } dht;

        struct
        {
            int diskBlocksInUse = -1;
            int numBlocksRead = -1;
#ifndef QBT_USES_LIBTORRENT2
            int numBlocksCacheHits = -1;
#endif
            int writeJobs = -1;
            int readJobs = -1;
            int hashJobs = -1;
            int queuedDiskJobs = -1;
            int diskJobTime = -1;    // microseconds
            int requestLatency = -1; // microseconds
        } disk;

        struct
        {
            int numQueuedTrackerAnnounces = -1;
        } tracker;
    };

    class SessionImpl final : public Session
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(SessionImpl)

    public:
        [[nodiscard]] Path savePath() const override;
        void setSavePath(const Path& path) override;
        [[nodiscard]] Path downloadPath() const override;
        void setDownloadPath(const Path& path) override;
        [[nodiscard]] bool isDownloadPathEnabled() const override;
        void setDownloadPathEnabled(const bool enabled) override;

        [[nodiscard]] QStringList categories() const override;
        [[nodiscard]] CategoryOptions categoryOptions(const QString& categoryName) const override;
        [[nodiscard]] bool setCategoryOptions(const QString& categoryName, const CategoryOptions& options) override;
        [[nodiscard]] Path categorySavePath(const QString& categoryName) const override;
        [[nodiscard]] Path categorySavePath(const QString& categoryName, const CategoryOptions& options) const override;
        [[nodiscard]] Path categoryDownloadPath(const QString& categoryName) const override;
        [[nodiscard]] Path categoryDownloadPath(const QString& categoryName, const CategoryOptions& options) const override;
        [[nodiscard]] ShareLimits categoryShareLimits(const QString& categoryName) const override;
        [[nodiscard]] bool addCategory(const QString& name, const CategoryOptions& options = CategoryOptions{}) override;
        [[nodiscard]] bool removeCategory(const QString& name) override;
        [[nodiscard]] bool useCategoryPathsInManualMode() const override;
        void setUseCategoryPathsInManualMode(const bool value) override;

        [[nodiscard]] Path suggestedSavePath(const QString& categoryName, const std::optional<bool> useAutoTMM) const override;
        [[nodiscard]] Path suggestedDownloadPath(const QString& categoryName, const std::optional<bool> useAutoTMM) const override;

        [[nodiscard]] TagSet tags() const override;
        [[nodiscard]] bool hasTag(const Tag& tag) const override;
        [[nodiscard]] bool addTag(const Tag& tag) override;
        [[nodiscard]] bool removeTag(const Tag& tag) override;

        [[nodiscard]] bool isAutoTMMDisabledByDefault() const override;
        void setAutoTMMDisabledByDefault(const bool value) override;
        [[nodiscard]] bool isDisableAutoTMMWhenCategoryChanged() const override;
        void setDisableAutoTMMWhenCategoryChanged(const bool value) override;
        [[nodiscard]] bool isDisableAutoTMMWhenDefaultSavePathChanged() const override;
        void setDisableAutoTMMWhenDefaultSavePathChanged(const bool value) override;
        [[nodiscard]] bool isDisableAutoTMMWhenCategorySavePathChanged() const override;
        void setDisableAutoTMMWhenCategorySavePathChanged(const bool value) override;

        [[nodiscard]] const ShareLimits& shareLimits() const override;
        void setShareLimits(ShareLimits shareLimits) override;

        [[nodiscard]] QString getDHTBootstrapNodes() const override;
        void setDHTBootstrapNodes(const QString& nodes) override;
        [[nodiscard]] QString getWebTorrentSTUNServer() const override;
        void setWebTorrentSTUNServer(const QString& server) override;
        [[nodiscard]] bool isDHTEnabled() const override;
        void setDHTEnabled(const bool enabled) override;
        [[nodiscard]] bool isLSDEnabled() const override;
        void setLSDEnabled(const bool enabled) override;
        [[nodiscard]] bool isPeXEnabled() const override;
        void setPeXEnabled(const bool enabled) override;
        [[nodiscard]] bool isAddTorrentToQueueTop() const override;
        void setAddTorrentToQueueTop(const bool value) override;
        [[nodiscard]] bool isAddTorrentStopped() const override;
        void setAddTorrentStopped(const bool value) override;
        [[nodiscard]] Torrent::StopCondition torrentStopCondition() const override;
        void setTorrentStopCondition(const Torrent::StopCondition stopCondition) override;
        [[nodiscard]] TorrentContentLayout torrentContentLayout() const override;
        void setTorrentContentLayout(const TorrentContentLayout value) override;
        [[nodiscard]] bool isTrackerEnabled() const override;
        void setTrackerEnabled(const bool enabled) override;
        [[nodiscard]] bool isAppendExtensionEnabled() const override;
        void setAppendExtensionEnabled(const bool enabled) override;
        [[nodiscard]] bool isUnwantedFolderEnabled() const override;
        void setUnwantedFolderEnabled(const bool enabled) override;
        [[nodiscard]] int refreshInterval() const override;
        void setRefreshInterval(const int value) override;
        [[nodiscard]] bool isPreallocationEnabled() const override;
        void setPreallocationEnabled(const bool enabled) override;

        [[nodiscard]] bool isTorrentFileBackupEnabled() const override;
        void setTorrentFileBackupEnabled(const bool enabled) override;
        [[nodiscard]] Path torrentBackupDirectory() const override;
        void setTorrentBackupDirectory(const Path& path) override;
        [[nodiscard]] bool isFinishedTorrentBackupDirectoryEnabled() const override;
        void setFinishedTorrentBackupDirectoryEnabled(const bool enabled) override;
        [[nodiscard]] Path finishedTorrentBackupDirectory() const override;
        void setFinishedTorrentBackupDirectory(const Path& path) override;
        [[nodiscard]] bool removeTorrentFileBackup() const override;
        void setRemoveTorrentFileBackup(const bool remove) override;

        [[nodiscard]] int globalDownloadSpeedLimit() const override;
        void setGlobalDownloadSpeedLimit(const int limit) override;
        [[nodiscard]] int globalUploadSpeedLimit() const override;
        void setGlobalUploadSpeedLimit(const int limit) override;
        [[nodiscard]] int altGlobalDownloadSpeedLimit() const override;
        void setAltGlobalDownloadSpeedLimit(const int limit) override;
        [[nodiscard]] int altGlobalUploadSpeedLimit() const override;
        void setAltGlobalUploadSpeedLimit(const int limit) override;
        [[nodiscard]] int downloadSpeedLimit() const override;
        void setDownloadSpeedLimit(const int limit) override;
        [[nodiscard]] int uploadSpeedLimit() const override;
        void setUploadSpeedLimit(const int limit) override;
        [[nodiscard]] bool isAltGlobalSpeedLimitEnabled() const override;
        void setAltGlobalSpeedLimitEnabled(const bool enabled) override;
        [[nodiscard]] bool isBandwidthSchedulerEnabled() const override;
        void setBandwidthSchedulerEnabled(const bool enabled) override;

        [[nodiscard]] bool isPerformanceWarningEnabled() const override;
        void setPerformanceWarningEnabled(const bool enable) override;
        [[nodiscard]] int saveResumeDataInterval() const override;
        void setSaveResumeDataInterval(const int value) override;
        [[nodiscard]] std::chrono::minutes saveStatisticsInterval() const override;
        void setSaveStatisticsInterval(const std::chrono::minutes value) override;
        [[nodiscard]] int shutdownTimeout() const override;
        void setShutdownTimeout(const int value) override;
        [[nodiscard]] int port() const override;
        void setPort(const int port) override;
        [[nodiscard]] bool isSSLEnabled() const override;
        void setSSLEnabled(const bool enabled) override;
        [[nodiscard]] int sslPort() const override;
        void setSSLPort(const int port) override;
        [[nodiscard]] QString networkInterface() const override;
        void setNetworkInterface(const QString& iface) override;
        [[nodiscard]] QString networkInterfaceName() const override;
        void setNetworkInterfaceName(const QString& name) override;
        [[nodiscard]] QString networkInterfaceAddress() const override;
        void setNetworkInterfaceAddress(const QString& address) override;
        [[nodiscard]] int encryption() const override;
        void setEncryption(const int state) override;
        [[nodiscard]] int maxActiveCheckingTorrents() const override;
        void setMaxActiveCheckingTorrents(const int val) override;
        [[nodiscard]] bool isI2PEnabled() const override;
        void setI2PEnabled(const bool enabled) override;
        [[nodiscard]] QString I2PAddress() const override;
        void setI2PAddress(const QString& address) override;
        [[nodiscard]] int I2PPort() const override;
        void setI2PPort(const int port) override;
        [[nodiscard]] bool I2PMixedMode() const override;
        void setI2PMixedMode(const bool enabled) override;
        [[nodiscard]] bool isI2PPeXEnabled() const override;
        void setI2PPeXEnabled(const bool enabled) override;
        [[nodiscard]] int I2PInboundQuantity() const override;
        void setI2PInboundQuantity(const int value) override;
        [[nodiscard]] int I2POutboundQuantity() const override;
        void setI2POutboundQuantity(const int value) override;
        [[nodiscard]] int I2PInboundLength() const override;
        void setI2PInboundLength(const int value) override;
        [[nodiscard]] int I2POutboundLength() const override;
        void setI2POutboundLength(const int value) override;
        [[nodiscard]] int I2PInboundLengthVariance() const override;
        void setI2PInboundLengthVariance(const int value) override;
        [[nodiscard]] int I2POutboundLengthVariance() const override;
        void setI2POutboundLengthVariance(const int value) override;
        [[nodiscard]] bool isProxyPeerConnectionsEnabled() const override;
        void setProxyPeerConnectionsEnabled(const bool enabled) override;
        [[nodiscard]] ChokingAlgorithm chokingAlgorithm() const override;
        void setChokingAlgorithm(const ChokingAlgorithm mode) override;
        [[nodiscard]] SeedChokingAlgorithm seedChokingAlgorithm() const override;
        void setSeedChokingAlgorithm(const SeedChokingAlgorithm mode) override;
        [[nodiscard]] bool isAddTrackersEnabled() const override;
        void setAddTrackersEnabled(const bool enabled) override;
        [[nodiscard]] QString additionalTrackers() const override;
        void setAdditionalTrackers(const QString& trackers) override;
        [[nodiscard]] bool isIPFilteringEnabled() const override;
        void setIPFilteringEnabled(const bool enabled) override;
        [[nodiscard]] Path IPFilterFile() const override;
        void setIPFilterFile(const Path& path) override;
        [[nodiscard]] bool announceToAllTrackers() const override;
        void setAnnounceToAllTrackers(const bool val) override;
        [[nodiscard]] bool announceToAllTiers() const override;
        void setAnnounceToAllTiers(const bool val) override;
        [[nodiscard]] int peerTurnover() const override;
        void setPeerTurnover(const int val) override;
        [[nodiscard]] int peerTurnoverCutoff() const override;
        void setPeerTurnoverCutoff(const int val) override;
        [[nodiscard]] int peerTurnoverInterval() const override;
        void setPeerTurnoverInterval(const int val) override;
        [[nodiscard]] int requestQueueSize() const override;
        void setRequestQueueSize(const int val) override;
        [[nodiscard]] int maxOutstandingBlockRequests() const override;
        void setMaxOutstandingBlockRequests(const int val) override;
        [[nodiscard]] int asyncIOThreads() const override;
        void setAsyncIOThreads(const int num) override;
        [[nodiscard]] int hashingThreads() const override;
        void setHashingThreads(const int num) override;
        [[nodiscard]] int filePoolSize() const override;
        void setFilePoolSize(const int size) override;
        [[nodiscard]] int checkingMemUsage() const override;
        void setCheckingMemUsage(int size) override;
        [[nodiscard]] int diskCacheSize() const override;
        void setDiskCacheSize(int size) override;
        [[nodiscard]] int diskCacheTTL() const override;
        void setDiskCacheTTL(const int ttl) override;
        [[nodiscard]] qint64 diskQueueSize() const override;
        void setDiskQueueSize(const qint64 size) override;
        [[nodiscard]] DiskIOType diskIOType() const override;
        void setDiskIOType(const DiskIOType type) override;
        [[nodiscard]] DiskIOReadMode diskIOReadMode() const override;
        void setDiskIOReadMode(const DiskIOReadMode mode) override;
        [[nodiscard]] DiskIOWriteMode diskIOWriteMode() const override;
        void setDiskIOWriteMode(const DiskIOWriteMode mode) override;
        [[nodiscard]] bool isCoalesceReadWriteEnabled() const override;
        void setCoalesceReadWriteEnabled(const bool enabled) override;
        [[nodiscard]] bool usePieceExtentAffinity() const override;
        void setPieceExtentAffinity(const bool enabled) override;
        [[nodiscard]] bool isSuggestModeEnabled() const override;
        void setSuggestMode(const bool mode) override;
        [[nodiscard]] int sendBufferWatermark() const override;
        void setSendBufferWatermark(const int value) override;
        [[nodiscard]] int sendBufferLowWatermark() const override;
        void setSendBufferLowWatermark(const int value) override;
        [[nodiscard]] int sendBufferWatermarkFactor() const override;
        void setSendBufferWatermarkFactor(const int value) override;
        [[nodiscard]] int connectionSpeed() const override;
        void setConnectionSpeed(const int value) override;
        [[nodiscard]] bool isSeedingOutgoingConnectionsEnabled() const override;
        void setSeedingOutgoingConnections(const bool enabled) override;
        [[nodiscard]] int socketSendBufferSize() const override;
        void setSocketSendBufferSize(const int value) override;
        [[nodiscard]] int socketReceiveBufferSize() const override;
        void setSocketReceiveBufferSize(const int value) override;
        [[nodiscard]] int socketBacklogSize() const override;
        void setSocketBacklogSize(const int value) override;
        [[nodiscard]] bool isAnonymousModeEnabled() const override;
        void setAnonymousModeEnabled(const bool enabled) override;
        [[nodiscard]] bool isQueueingSystemEnabled() const override;
        void setQueueingSystemEnabled(const bool enabled) override;
        [[nodiscard]] bool ignoreSlowTorrentsForQueueing() const override;
        void setIgnoreSlowTorrentsForQueueing(const bool ignore) override;
        [[nodiscard]] int downloadRateForSlowTorrents() const override;
        void setDownloadRateForSlowTorrents(const int rateInKibiBytes) override;
        [[nodiscard]] int uploadRateForSlowTorrents() const override;
        void setUploadRateForSlowTorrents(const int rateInKibiBytes) override;
        [[nodiscard]] int slowTorrentsInactivityTimer() const override;
        void setSlowTorrentsInactivityTimer(const int timeInSeconds) override;
        [[nodiscard]] int outgoingPortsMin() const override;
        void setOutgoingPortsMin(const int min) override;
        [[nodiscard]] int outgoingPortsMax() const override;
        void setOutgoingPortsMax(const int max) override;
        [[nodiscard]] int UPnPLeaseDuration() const override;
        void setUPnPLeaseDuration(const int duration) override;
        [[nodiscard]] int peerDSCP() const override;
        void setPeerDSCP(const int value) override;
        [[nodiscard]] bool ignoreLimitsOnLAN() const override;
        void setIgnoreLimitsOnLAN(const bool ignore) override;
        [[nodiscard]] bool includeOverheadInLimits() const override;
        void setIncludeOverheadInLimits(const bool include) override;
        [[nodiscard]] QString announceIP() const override;
        void setAnnounceIP(const QString& ip) override;
        [[nodiscard]] int announcePort() const override;
        void setAnnouncePort(const int port) override;
        [[nodiscard]] int maxConcurrentHTTPAnnounces() const override;
        void setMaxConcurrentHTTPAnnounces(const int value) override;
        [[nodiscard]] bool isReannounceWhenAddressChangedEnabled() const override;
        void setReannounceWhenAddressChangedEnabled(const bool enabled) override;
        void reannounceToAllTrackers() const override;
        [[nodiscard]] int stopTrackerTimeout() const override;
        void setStopTrackerTimeout(const int value) override;
        [[nodiscard]] int maxConnections() const override;
        void setMaxConnections(int max) override;
        [[nodiscard]] int maxConnectionsPerTorrent() const override;
        void setMaxConnectionsPerTorrent(int max) override;
        [[nodiscard]] int maxUploads() const override;
        void setMaxUploads(int max) override;
        [[nodiscard]] int maxUploadsPerTorrent() const override;
        void setMaxUploadsPerTorrent(int max) override;
        [[nodiscard]] int maxActiveDownloads() const override;
        void setMaxActiveDownloads(int max) override;
        [[nodiscard]] int maxActiveUploads() const override;
        void setMaxActiveUploads(int max) override;
        [[nodiscard]] int maxActiveTorrents() const override;
        void setMaxActiveTorrents(int max) override;
        [[nodiscard]] BTProtocol btProtocol() const override;
        void setBTProtocol(const BTProtocol protocol) override;
        [[nodiscard]] bool isUTPRateLimited() const override;
        void setUTPRateLimited(const bool limited) override;
        [[nodiscard]] MixedModeAlgorithm utpMixedMode() const override;
        void setUtpMixedMode(const MixedModeAlgorithm mode) override;
        [[nodiscard]] int hostnameCacheTTL() const override;
        void setHostnameCacheTTL(const int value) override;
        [[nodiscard]] bool isIDNSupportEnabled() const override;
        void setIDNSupportEnabled(const bool enabled) override;
        [[nodiscard]] bool multiConnectionsPerIpEnabled() const override;
        void setMultiConnectionsPerIpEnabled(const bool enabled) override;
        [[nodiscard]] bool multiConnectionsPerPeerIDEnabled() const override;
        void setMultiConnectionsPerPeerIDEnabled(const bool enabled) override;
        [[nodiscard]] bool validateHTTPSTrackerCertificate() const override;
        void setValidateHTTPSTrackerCertificate(const bool enabled) override;
        [[nodiscard]] bool isSSRFMitigationEnabled() const override;
        void setSSRFMitigationEnabled(const bool enabled) override;
        [[nodiscard]] bool blockPeersOnPrivilegedPorts() const override;
        void setBlockPeersOnPrivilegedPorts(const bool enabled) override;
        [[nodiscard]] bool isTrackerFilteringEnabled() const override;
        void setTrackerFilteringEnabled(const bool enabled) override;
        [[nodiscard]] bool isExcludedFileNamesEnabled() const override;
        void setExcludedFileNamesEnabled(const bool enabled) override;
        [[nodiscard]] QStringList excludedFileNames() const override;
        void setExcludedFileNames(const QStringList& excludedFileNames) override;
        void applyFilenameFilter(const PathList& files, QList<BitTorrent::DownloadPriority>& priorities) override;
        [[nodiscard]] QStringList bannedIPs() const override;
        void setBannedIPs(const QStringList& newList) override;
        [[nodiscard]] ResumeDataStorageType resumeDataStorageType() const override;
        void setResumeDataStorageType(const ResumeDataStorageType type) override;
        [[nodiscard]] bool isMergeTrackersEnabled() const override;
        void setMergeTrackersEnabled(const bool enabled) override;
        [[nodiscard]] bool isStartPaused() const override;
        void setStartPaused(const bool value) override;
        [[nodiscard]] TorrentContentRemoveOption torrentContentRemoveOption() const override;
        void setTorrentContentRemoveOption(const TorrentContentRemoveOption option) override;

        [[nodiscard]] bool isRestored() const override;

        [[nodiscard]] bool isPaused() const override;
        void pause() override;
        void resume() override;

        [[nodiscard]] Torrent* getTorrent(const TorrentID& id) const override;
        [[nodiscard]] Torrent* findTorrent(const InfoHash& infoHash) const override;
        [[nodiscard]] QList<Torrent*> torrents() const override;
        [[nodiscard]] qsizetype torrentsCount() const override;
        [[nodiscard]] const SessionStatus& status() const override;
        [[nodiscard]] const CacheStatus& cacheStatus() const override;
        [[nodiscard]] bool isListening() const override;

        void banIP(const QString& ip) override;
        void shadowbanIP(const QString& ip) override;

        [[nodiscard]] bool isKnownTorrent(const InfoHash& infoHash) const override;
        [[nodiscard]] bool addTorrent(const TorrentDescriptor& torrentDescr, const AddTorrentParams& params = AddTorrentParams{}) override;
        [[nodiscard]] bool removeTorrent(const TorrentID& id, const TorrentRemoveOption deleteOption = TorrentRemoveOption::KeepContent) override;
        [[nodiscard]] bool downloadMetadata(const TorrentDescriptor& torrentDescr) override;
        [[nodiscard]] bool cancelDownloadMetadata(const TorrentID& id) override;

        void increaseTorrentsQueuePos(const QList<TorrentID>& ids) override;
        void decreaseTorrentsQueuePos(const QList<TorrentID>& ids) override;
        void topTorrentsQueuePos(const QList<TorrentID>& ids) override;
        void bottomTorrentsQueuePos(const QList<TorrentID>& ids) override;

        [[nodiscard]] QString lastExternalIPv4Address() const override;
        [[nodiscard]] QString lastExternalIPv6Address() const override;

        [[nodiscard]] qint64 freeDiskSpace() const override;

        // Torrent interface
        void handleTorrentResumeDataRequested(const TorrentImpl* const torrent);
        void handleTorrentShareLimitChanged(TorrentImpl* const torrent);
        void handleTorrentNameChanged(TorrentImpl* const torrent);
        void handleTorrentSavePathChanged(TorrentImpl* const torrent);
        void handleTorrentCategoryChanged(TorrentImpl* const torrent, const QString& oldCategory);
        void handleTorrentTagAdded(TorrentImpl* const torrent, const Tag& tag);
        void handleTorrentTagRemoved(TorrentImpl* const torrent, const Tag& tag);
        void handleTorrentSavingModeChanged(TorrentImpl* const torrent);
        void handleTorrentMetadataReceived(TorrentImpl* const torrent);
        void handleTorrentStopped(TorrentImpl* const torrent);
        void handleTorrentStarted(TorrentImpl* const torrent);
        void handleTorrentChecked(TorrentImpl* const torrent);
        void handleTorrentFinished(TorrentImpl* const torrent);
        void handleTorrentTrackersAdded(TorrentImpl* const torrent, const QList<TrackerEntry>& newTrackers);
        void handleTorrentTrackersRemoved(TorrentImpl* const torrent, const QStringList& deletedTrackers);
        void handleTorrentTrackersReset(TorrentImpl* const torrent, const QList<TrackerEntryStatus>& oldEntries, const QList<TrackerEntry>& newEntries);
        void handleTorrentUrlSeedsAdded(TorrentImpl* const torrent, const QList<QUrl>& newUrlSeeds);
        void handleTorrentUrlSeedsRemoved(TorrentImpl* const torrent, const QList<QUrl>& urlSeeds);
        void handleTorrentResumeDataReady(TorrentImpl* const torrent, LoadTorrentParams data);
        void handleTorrentInfoHashChanged(TorrentImpl* const torrent, const InfoHash& prevInfoHash);
        void handleTorrentContentFileRenamed(TorrentImpl* const torrent, const int index, const Path& oldFilePath);
        void handleTorrentContentFolderRenamed(TorrentImpl* const torrent, const Path& newFolderPath, const Path& oldFolderPath, const QHash<int, Path>& renamedFiles);
        void handleTorrentContentFolderRenamingFailed(TorrentImpl* const torrent, const Path& newFolderPath, const Path& oldFolderPath, const QHash<int, Path>& renamedFiles, const QList<int>& failedFileIndexes);
        void handleTorrentStorageMovingStateChanged(TorrentImpl* const torrent);

        [[nodiscard]] bool addMoveTorrentStorageJob(TorrentImpl* const torrent, const Path& newPath, const MoveStorageMode mode, const MoveStorageContext context);

        [[nodiscard]] lt::torrent_handle reloadTorrent(const lt::torrent_handle& currentHandle, lt::add_torrent_params params);

        [[nodiscard]] QFuture<FileSearchResult> findIncompleteFiles(const Path& savePath, const Path& downloadPath, const PathList& filePaths = {}) const;

        void enablePortMapping();
        void disablePortMapping();
        void addMappedPorts(const QSet<quint16>& ports);
        void removeMappedPorts(const QSet<quint16>& ports);

        template <typename Func>
        void invoke(Func&& func)
        {
            QMetaObject::invokeMethod(this, std::forward<Func>(func), Qt::QueuedConnection);
        }

        template <typename Func>
        void invokeAsync(Func&& func)
        {
            m_asyncWorker->start(std::forward<Func>(func));
        }

        [[nodiscard]] bool isAddTrackersFromURLEnabled() const override;
        void setAddTrackersFromURLEnabled(const bool enabled) override;
        [[nodiscard]] QString additionalTrackersURL() const override;
        void setAdditionalTrackersURL(const QString& url) override;
        [[nodiscard]] QString additionalTrackersFromURL() const override;

        // Auto ban Unknown Peer
        [[nodiscard]] bool isAutoBanUnknownPeerEnabled() const override;
        void setAutoBanUnknownPeer(const bool value) override;

        // Auto ban Bittorrent Media Player Peer
        [[nodiscard]] bool isAutoBanBTPlayerPeerEnabled() const override;
        void setAutoBanBTPlayerPeer(const bool value) override;

        // Shadowban Peers
        [[nodiscard]] bool isShadowBanEnabled() const override;
        void setShadowBan(const bool value) override;
        [[nodiscard]] QStringList shadowBannedIPs() const override;
        void setShadowBannedIPs(const QStringList& newList) override;

    signals:
        void addTorrentAlertsReceived(const qsizetype count);

    private slots:
        void configureDeferred();
        void readAlerts();
        void enqueueRefresh();
        void generateResumeData();
        void handleIPFilterParsed(const int ruleCount);
        void handleIPFilterError();
        void torrentContentRemovingFinished(const QString& torrentName, const QString& errorMessage);

    private:
        struct ResumeSessionContext;

        struct MoveStorageJob
        {
            lt::torrent_handle torrentHandle;
            Path path{};
            MoveStorageMode mode{};
            MoveStorageContext context{};
        };

        struct RemovingTorrentData
        {
            QString name;
            Path contentStoragePath{};
            PathList fileNames;
            TorrentRemoveOption removeOption{};
        };

        explicit SessionImpl(QObject* const parent = nullptr);
        ~SessionImpl();

        // Session configuration
        Q_INVOKABLE void configure();
        void configureComponents();
        void initializeNativeSession();
        [[nodiscard]] lt::settings_pack loadLTSettings() const;
        void applyNetworkInterfacesSettings(lt::settings_pack& settingsPack) const;
        void configurePeerClasses();
        void initMetrics();
        void applyBandwidthLimits();
        void processBannedIPs(lt::ip_filter& filter);
        [[nodiscard]] QStringList getListeningIPs() const;
        void configureListeningInterface();
        void enableTracker(const bool enable);
        void enableBandwidthScheduler();
        void populateAdditionalTrackers();
        void enableIPFilter();
        void disableIPFilter();
        void processTorrentShareLimits(TorrentImpl* const torrent);
        void populateExcludedFileNamesRegExpList();
        void prepareStartup();
        void handleLoadedResumeData(ResumeSessionContext* const context);
        void processNextResumeData(ResumeSessionContext* const context);
        void endStartup(ResumeSessionContext* const context);

        [[nodiscard]] LoadTorrentParams initLoadTorrentParams(const AddTorrentParams& addTorrentParams);
        [[nodiscard]] bool addTorrent_impl(const TorrentDescriptor& source, const AddTorrentParams& addTorrentParams);

        void updateShareLimitsTimer();
        void backupTorrentFile(const Torrent* const torrent, const TorrentDescriptor& torrentDescr);
        void backupTorrentFile(const Torrent* const torrent, const QString& magnetURI, const Path& backupDirPathConf);

        void handleAlert(lt::alert* const alert);
        void handleAddTorrentAlert(const lt::add_torrent_alert* const alert);
        void handleStateUpdateAlert(const lt::state_update_alert* const alert);
        void handleMetadataReceivedAlert(const lt::metadata_received_alert* const alert);
        void handleFileErrorAlert(const lt::file_error_alert* const alert);
        void handleTorrentRemovedAlert(const lt::torrent_removed_alert* const alert);
        void handleTorrentDeletedAlert(const lt::torrent_deleted_alert* const alert);
        void handleTorrentDeleteFailedAlert(const lt::torrent_delete_failed_alert* const alert);
        void handleTorrentNeedCertAlert(const lt::torrent_need_cert_alert* const alert);
        void handlePortmapWarningAlert(const lt::portmap_error_alert* const alert);
        void handlePortmapAlert(const lt::portmap_alert* const alert);
        void handlePeerBlockedAlert(const lt::peer_blocked_alert* const alert);
        void handlePeerBanAlert(const lt::peer_ban_alert* const alert);
        void handleUrlSeedAlert(const lt::url_seed_alert* const alert);
        void handleListenSucceededAlert(const lt::listen_succeeded_alert* const alert);
        void handleListenFailedAlert(const lt::listen_failed_alert* const alert);
        void handleExternalIPAlert(const lt::external_ip_alert* const alert);
        void handleSessionErrorAlert(const lt::session_error_alert* const alert) const;
        void handleSessionStatsAlert(const lt::session_stats_alert* const alert);
        void handleAlertsDroppedAlert(const lt::alerts_dropped_alert* const alert) const;
        void handleStorageMovedAlert(const lt::storage_moved_alert* const alert);
        void handleStorageMovedFailedAlert(const lt::storage_moved_failed_alert* const alert);
        void handleSocks5Alert(const lt::socks5_alert* const alert) const;
        void handleI2PAlert(const lt::i2p_alert* const alert) const;
        void handleTrackerAlert(const lt::tracker_alert* const alert);
#ifdef QBT_USES_LIBTORRENT2
        void handleTorrentConflictAlert(const lt::torrent_conflict_alert* const alert);
        void handleFilePrioAlert(const lt::file_prio_alert* const alert);
#endif
        void handleFastResumeRejectedAlert(const lt::fastresume_rejected_alert* const alert);
        void handleFileCompletedAlert(const lt::file_completed_alert* const alert);
        void handleFileRenamedAlert(const lt::file_renamed_alert* const alert);
        void handleFileRenameFailedAlert(const lt::file_rename_failed_alert* const alert);
        void handlePerformanceAlert(const lt::performance_alert* const alert) const;
        void handleSaveResumeDataAlert(lt::save_resume_data_alert* const alert);
        void handleSaveResumeDataFailedAlert(const lt::save_resume_data_failed_alert* const alert);
        void handleTorrentCheckedAlert(const lt::torrent_checked_alert* const alert);
        void handleTorrentFinishedAlert(const lt::torrent_finished_alert* const alert);
#if LIBTORRENT_VERSION_NUM >= 20101
        void handleIPBanAlert(const lt::ip_ban_alert* const alert);
#endif

        [[nodiscard]] TorrentImpl* createTorrent(const lt::torrent_handle& nativeHandle, LoadTorrentParams params);
        [[nodiscard]] TorrentImpl* getTorrent(const lt::torrent_handle& nativeHandle) const;
        [[nodiscard]] QList<TorrentImpl*> getQueuedTorrentsByID(const QList<TorrentID>& torrentIDs) const;

        void saveResumeData();
        void saveTorrentsQueue();
        void removeTorrentsQueue();

        void populateAdditionalTrackersFromURL();

        void postTorrentUpdates();
        void fetchPendingAlerts(const lt::time_duration time = lt::time_duration::zero());
        void endAlertSequence(const int alertType, const qsizetype alertCount);

        void moveTorrentStorage(const MoveStorageJob& job) const;
        void handleMoveTorrentStorageJobFinished(const Path& newPath);
        void processPendingFinishedTorrents();

        void loadCategories();
        void storeCategories() const;
        void upgradeCategories();
        [[nodiscard]] DownloadPathOption resolveCategoryDownloadPathOption(const QString& categoryName, const std::optional<DownloadPathOption>& option) const;

        void saveStatistics() const;
        void loadStatistics();

        void updateTrackerEntryStatuses(lt::torrent_handle torrentHandle);

        void handleRemovedTorrent(const TorrentID& torrentID, const QString& partfileRemoveError = {});

        void setAdditionalTrackersFromURL(const QString& trackers);
        void updateTrackersFromURL();
        void updateTrackersFromFile();

        CachedSettingValue<QString> m_DHTBootstrapNodes;
        CachedSettingValue<QString> m_webTorrentSTUNServer;
        CachedSettingValue<bool> m_isDHTEnabled;
        CachedSettingValue<bool> m_isLSDEnabled;
        CachedSettingValue<bool> m_isPeXEnabled;
        CachedSettingValue<bool> m_isIPFilteringEnabled;
        CachedSettingValue<bool> m_isTrackerFilteringEnabled;
        CachedSettingValue<Path> m_IPFilterFile;
        CachedSettingValue<bool> m_announceToAllTrackers;
        CachedSettingValue<bool> m_announceToAllTiers;
        CachedSettingValue<int> m_asyncIOThreads;
        CachedSettingValue<int> m_hashingThreads;
        CachedSettingValue<int> m_filePoolSize;
        CachedSettingValue<int> m_checkingMemUsage;
        CachedSettingValue<int> m_diskCacheSize;
        CachedSettingValue<int> m_diskCacheTTL;
        CachedSettingValue<qint64> m_diskQueueSize;
        CachedSettingValue<DiskIOType> m_diskIOType;
        CachedSettingValue<DiskIOReadMode> m_diskIOReadMode;
        CachedSettingValue<DiskIOWriteMode> m_diskIOWriteMode;
        CachedSettingValue<bool> m_coalesceReadWriteEnabled;
        CachedSettingValue<bool> m_usePieceExtentAffinity;
        CachedSettingValue<bool> m_isSuggestMode;
        CachedSettingValue<int> m_sendBufferWatermark;
        CachedSettingValue<int> m_sendBufferLowWatermark;
        CachedSettingValue<int> m_sendBufferWatermarkFactor;
        CachedSettingValue<int> m_connectionSpeed;
        CachedSettingValue<bool> m_isSeedingOutgoingConnectionsEnabled;
        CachedSettingValue<int> m_socketSendBufferSize;
        CachedSettingValue<int> m_socketReceiveBufferSize;
        CachedSettingValue<int> m_socketBacklogSize;
        CachedSettingValue<bool> m_isAnonymousModeEnabled;
        CachedSettingValue<bool> m_isQueueingEnabled;
        CachedSettingValue<int> m_maxActiveDownloads;
        CachedSettingValue<int> m_maxActiveUploads;
        CachedSettingValue<int> m_maxActiveTorrents;
        CachedSettingValue<bool> m_ignoreSlowTorrentsForQueueing;
        CachedSettingValue<int> m_downloadRateForSlowTorrents;
        CachedSettingValue<int> m_uploadRateForSlowTorrents;
        CachedSettingValue<int> m_slowTorrentsInactivityTimer;
        CachedSettingValue<int> m_outgoingPortsMin;
        CachedSettingValue<int> m_outgoingPortsMax;
        CachedSettingValue<int> m_UPnPLeaseDuration;
        CachedSettingValue<int> m_peerDSCP;
        CachedSettingValue<bool> m_ignoreLimitsOnLAN;
        CachedSettingValue<bool> m_includeOverheadInLimits;
        CachedSettingValue<QString> m_announceIP;
        CachedSettingValue<int> m_announcePort;
        CachedSettingValue<int> m_maxConcurrentHTTPAnnounces;
        CachedSettingValue<bool> m_isReannounceWhenAddressChangedEnabled;
        CachedSettingValue<int> m_stopTrackerTimeout;
        CachedSettingValue<int> m_maxConnections;
        CachedSettingValue<int> m_maxUploads;
        CachedSettingValue<int> m_maxConnectionsPerTorrent;
        CachedSettingValue<int> m_maxUploadsPerTorrent;
        CachedSettingValue<BTProtocol> m_btProtocol;
        CachedSettingValue<bool> m_isUTPRateLimited;
        CachedSettingValue<MixedModeAlgorithm> m_utpMixedMode;
        CachedSettingValue<int> m_hostnameCacheTTL;
        CachedSettingValue<bool> m_IDNSupportEnabled;
        CachedSettingValue<bool> m_multiConnectionsPerIpEnabled;
        CachedSettingValue<bool> m_multiConnectionsPerPeerIDEnabled;
        CachedSettingValue<bool> m_validateHTTPSTrackerCertificate;
        CachedSettingValue<bool> m_SSRFMitigationEnabled;
        CachedSettingValue<bool> m_blockPeersOnPrivilegedPorts;
        CachedSettingValue<bool> m_isAddTrackersEnabled;
        CachedSettingValue<QString> m_additionalTrackers;
        CachedSettingValue<bool> m_isAddTrackersFromURLEnabled;
        CachedSettingValue<QString> m_additionalTrackersURL;
        CachedSettingValue<qreal> m_globalMaxRatio;
        CachedSettingValue<int> m_globalMaxSeedingMinutes;
        CachedSettingValue<int> m_globalMaxInactiveSeedingMinutes;
        CachedSettingValue<bool> m_isAddTorrentToQueueTop;
        CachedSettingValue<bool> m_isAddTorrentStopped;
        CachedSettingValue<Torrent::StopCondition> m_torrentStopCondition;
        CachedSettingValue<TorrentContentLayout> m_torrentContentLayout;
        CachedSettingValue<bool> m_isAppendExtensionEnabled;
        CachedSettingValue<bool> m_isUnwantedFolderEnabled;
        CachedSettingValue<int> m_refreshInterval;
        CachedSettingValue<bool> m_isPreallocationEnabled;
        CachedSettingValue<bool> m_isTorrentFileBackupEnabled;
        CachedSettingValue<Path> m_torrentBackupDirectory;
        CachedSettingValue<bool> m_isFinishedTorrentBackupDirectoryEnabled;
        CachedSettingValue<Path> m_finishedTorrentBackupDirectory;
        CachedSettingValue<bool> m_removeTorrentFileBackup;
        CachedSettingValue<int> m_globalDownloadSpeedLimit;
        CachedSettingValue<int> m_globalUploadSpeedLimit;
        CachedSettingValue<int> m_altGlobalDownloadSpeedLimit;
        CachedSettingValue<int> m_altGlobalUploadSpeedLimit;
        CachedSettingValue<bool> m_isAltGlobalSpeedLimitEnabled;
        CachedSettingValue<bool> m_isBandwidthSchedulerEnabled;
        CachedSettingValue<bool> m_isPerformanceWarningEnabled;
        CachedSettingValue<int> m_saveResumeDataInterval;
        CachedSettingValue<int> m_saveStatisticsInterval;
        CachedSettingValue<int> m_shutdownTimeout;
        CachedSettingValue<int> m_port;
        CachedSettingValue<bool> m_sslEnabled;
        CachedSettingValue<int> m_sslPort;
        CachedSettingValue<QString> m_networkInterface;
        CachedSettingValue<QString> m_networkInterfaceName;
        CachedSettingValue<QString> m_networkInterfaceAddress;
        CachedSettingValue<int> m_encryption;
        CachedSettingValue<int> m_maxActiveCheckingTorrents;
        CachedSettingValue<bool> m_isProxyPeerConnectionsEnabled;
        CachedSettingValue<ChokingAlgorithm> m_chokingAlgorithm;
        CachedSettingValue<SeedChokingAlgorithm> m_seedChokingAlgorithm;
        CachedSettingValue<QStringList> m_storedTags;
        CachedSettingValue<ShareLimitAction> m_shareLimitAction;
        CachedSettingValue<ShareLimitsMode> m_shareLimitsMode;
        CachedSettingValue<Path> m_savePath;
        CachedSettingValue<Path> m_downloadPath;
        CachedSettingValue<bool> m_isDownloadPathEnabled;
        CachedSettingValue<bool> m_useCategoryPathsInManualMode;
        CachedSettingValue<bool> m_isAutoTMMDisabledByDefault;
        CachedSettingValue<bool> m_isDisableAutoTMMWhenCategoryChanged;
        CachedSettingValue<bool> m_isDisableAutoTMMWhenDefaultSavePathChanged;
        CachedSettingValue<bool> m_isDisableAutoTMMWhenCategorySavePathChanged;
        CachedSettingValue<bool> m_isTrackerEnabled;
        CachedSettingValue<int> m_peerTurnover;
        CachedSettingValue<int> m_peerTurnoverCutoff;
        CachedSettingValue<int> m_peerTurnoverInterval;
        CachedSettingValue<int> m_requestQueueSize;
        CachedSettingValue<int> m_maxOutstandingBlockRequests;
        CachedSettingValue<bool> m_isExcludedFileNamesEnabled;
        CachedSettingValue<QStringList> m_excludedFileNames;
        CachedSettingValue<QStringList> m_bannedIPs;
        CachedSettingValue<ResumeDataStorageType> m_resumeDataStorageType;
        CachedSettingValue<bool> m_isMergeTrackersEnabled;
        CachedSettingValue<bool> m_isI2PEnabled;
        CachedSettingValue<QString> m_I2PAddress;
        CachedSettingValue<int> m_I2PPort;
        CachedSettingValue<bool> m_I2PMixedMode;
        CachedSettingValue<bool> m_isI2PPeXEnabled;
        CachedSettingValue<int> m_I2PInboundQuantity;
        CachedSettingValue<int> m_I2POutboundQuantity;
        CachedSettingValue<int> m_I2PInboundLength;
        CachedSettingValue<int> m_I2POutboundLength;
        CachedSettingValue<int> m_I2PInboundLengthVariance;
        CachedSettingValue<int> m_I2POutboundLengthVariance;
        CachedSettingValue<TorrentContentRemoveOption> m_torrentContentRemoveOption;
        SettingValue<bool> m_startPaused;

        lt::session* m_nativeSession = nullptr;
        NativeSessionExtension* m_nativeSessionExtension = nullptr;

        bool m_deferredConfigureScheduled = false;
        bool m_IPFilteringConfigured = false;
        mutable bool m_listenInterfaceConfigured = false;

        QString m_additionalTrackersFromURL;
        QTimer* m_updateTrackersFromURLTimer = nullptr;

        CachedSettingValue<bool> m_autoBanUnknownPeer;
        CachedSettingValue<bool> m_autoBanBTPlayerPeer;
        CachedSettingValue<bool> m_shadowBan;
        CachedSettingValue<QStringList> m_shadowBannedIPs;

        bool m_isRestored = false;
        bool m_isPaused = isStartPaused();

        // Order is important. This needs to be declared after its CachedSettingsValue
        // counterpart, because it uses it for initialization in the constructor
        // initialization list.
        const bool m_wasPexEnabled = m_isPeXEnabled;

        int m_numResumeData = 0;
        QList<TrackerEntry> m_additionalTrackerEntries;
        QList<TrackerEntry> m_additionalTrackerEntriesFromURL;
        QList<QRegularExpression> m_excludedFileNamesRegExpList;

        // Statistics
        mutable QElapsedTimer m_statisticsLastUpdateTimer;
        mutable bool m_isStatisticsDirty = false;
        qint64 m_previouslyUploaded = 0;
        qint64 m_previouslyDownloaded = 0;

        bool m_torrentsQueueChanged = false;
        bool m_needSaveTorrentsQueue = false;
        bool m_refreshEnqueued = false;
        QTimer* m_seedingLimitTimer = nullptr;
        QTimer* m_resumeDataTimer = nullptr;
        // IP filtering
        QPointer<FilterParserThread> m_filterParser;
        QPointer<BandwidthScheduler> m_bwScheduler;
        // Tracker
        QPointer<Tracker> m_tracker;

        Utils::Thread::UniquePtr m_ioThread;
        QThreadPool* m_asyncWorker = nullptr;
        ResumeDataStorage* m_resumeDataStorage = nullptr;
        FileSearcher* m_fileSearcher = nullptr;
        TorrentContentRemover* m_torrentContentRemover = nullptr;

        using AddTorrentAlertHandler = std::function<void(const lt::add_torrent_alert* const alert)>;
        QList<AddTorrentAlertHandler> m_addTorrentAlertHandlers;

        QHash<TorrentID, lt::torrent_handle> m_downloadedMetadata;

        QHash<TorrentID, TorrentImpl*> m_torrents;
        QHash<TorrentID, TorrentImpl*> m_hybridTorrentsByAltID;
        QHash<TorrentID, RemovingTorrentData> m_removingTorrents;
        QHash<TorrentID, TorrentID> m_changedTorrentIDs;
        QMap<QString, CategoryOptions> m_categories;
        TagSet m_tags;

        std::vector<lt::alert*> m_alerts; // make it a class variable so it can preserve its allocated `capacity`
        qsizetype m_receivedAddTorrentAlertsCount = 0;
        QList<Torrent*> m_loadedTorrents;

        // This field holds amounts of peers reported by trackers in their responses to announces
        // (torrent.tracker_name.tracker_local_endpoint.protocol_version.num_peers)
        QHash<lt::torrent_handle, QHash<std::string, QHash<lt::tcp::endpoint, QMap<int, int>>>> m_updatedTrackerStatuses;
        QMutex m_updatedTrackerStatusesMutex;

        // I/O errored torrents
        QSet<TorrentID> m_recentErroredTorrents;
        QTimer* m_recentErroredTorrentsTimer = nullptr;

        SessionMetricIndices m_metricIndices;
        lt::time_point m_statsLastTimestamp = lt::clock_type::now();

        SessionStatus m_status;
        CacheStatus m_cacheStatus;

        QList<MoveStorageJob> m_moveStorageQueue;

        QString m_lastExternalIPv4Address;
        QString m_lastExternalIPv6Address;

        bool m_needUpgradeDownloadPath = false;

        // All port mapping related routines are invoked from working thread
        // so there are no synchronization used. If multithreaded access is
        // ever required, synchronization should also be provided.
        bool m_isPortMappingEnabled = false;
        QHash<quint16, std::vector<lt::port_mapping_t>> m_mappedPorts;

        QElapsedTimer m_wakeupCheckTimestamp;

        QList<TorrentImpl*> m_pendingFinishedTorrents;

        FreeDiskSpaceChecker* m_freeDiskSpaceChecker = nullptr;
        QTimer* m_freeDiskSpaceCheckingTimer = nullptr;
        qint64 m_freeDiskSpace = -1;

        ShareLimits m_shareLimits;

        KeyValueDataStorage* m_backupTorrentFilesRegistry = nullptr;

        friend void Session::initInstance();
        friend void Session::freeInstance();
        friend Session* Session::instance();
        static Session* m_instance;
    };
}
