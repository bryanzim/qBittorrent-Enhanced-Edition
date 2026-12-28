/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2015-2026  Vladimir Golovnev <glassez@yandex.ru>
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
#include "base/pathfwd.h"
#include "base/tagset.h"
#include "categoryoptions.h"
#include "sharelimits.h"
#include "torrentcontentremoveoption.h"
#include "trackerentry.h"
#include "trackerentrystatus.h"

#include <QObject>
#include <QtContainerFwd>
#include <libtorrent/version.hpp>

class QString;

namespace BitTorrent
{
    class InfoHash;
    class Torrent;
    class TorrentDescriptor;
    class TorrentID;
    class TorrentInfo;
    struct CacheStatus;
    struct SessionStatus;

    enum class TorrentRemoveOption
    {
        KeepContent,
        RemoveContent
    };

    // Using `Q_ENUM_NS()` without a wrapper namespace in our case is not advised
    // since `Q_NAMESPACE` cannot be used when the same namespace resides at different files.
    // https://www.kdab.com/new-qt-5-8-meta-object-support-namespaces/#comment-143779
    inline namespace SessionSettingsEnums
    {
        Q_NAMESPACE

        enum class BTProtocol : int
        {
            Both = 0,
            TCP = 1,
            UTP = 2
        };
        Q_ENUM_NS(BTProtocol)

        enum class ChokingAlgorithm : int
        {
            FixedSlots = 0,
            RateBased = 1
        };
        Q_ENUM_NS(ChokingAlgorithm)

        enum class DiskIOReadMode : int
        {
            DisableOSCache = 0,
            EnableOSCache = 1
        };
        Q_ENUM_NS(DiskIOReadMode)

        enum class DiskIOType : int
        {
            Default = 0,
            MMap = 1,
            Posix = 2,
            SimplePreadPwrite = 3,
#if LIBTORRENT_VERSION_NUM >= 20100
            PreadPwrite = 4
#endif
        };
        Q_ENUM_NS(DiskIOType)

        enum class DiskIOWriteMode : int
        {
            DisableOSCache = 0,
            EnableOSCache = 1,
#ifdef QBT_USES_LIBTORRENT2
            WriteThrough = 2
#endif
        };
        Q_ENUM_NS(DiskIOWriteMode)

        enum class MixedModeAlgorithm : int
        {
            TCP = 0,
            Proportional = 1
        };
        Q_ENUM_NS(MixedModeAlgorithm)

        enum class SeedChokingAlgorithm : int
        {
            RoundRobin = 0,
            FastestUpload = 1,
            AntiLeech = 2
        };
        Q_ENUM_NS(SeedChokingAlgorithm)

        enum class ResumeDataStorageType
        {
            Legacy,
            SQLite
        };
        Q_ENUM_NS(ResumeDataStorageType)
    }

    class Session : public QObject
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(Session)

    public:
        static void initInstance();
        static void freeInstance();
        [[nodiscard]] static Session* instance();

        using QObject::QObject;

        [[nodiscard]] virtual Path savePath() const = 0;
        virtual void setSavePath(const Path& path) = 0;
        [[nodiscard]] virtual Path downloadPath() const = 0;
        virtual void setDownloadPath(const Path& path) = 0;
        [[nodiscard]] virtual bool isDownloadPathEnabled() const = 0;
        virtual void setDownloadPathEnabled(const bool enabled) = 0;

        [[nodiscard]] static bool isValidCategoryName(const QString& name);
        [[nodiscard]] static QString subcategoryName(const QString& category);
        [[nodiscard]] static QString parentCategoryName(const QString& category);
        // returns category itself and all top level categories
        [[nodiscard]] static QStringList expandCategory(const QString& category);

        [[nodiscard]] virtual QStringList categories() const = 0;
        [[nodiscard]] virtual CategoryOptions categoryOptions(const QString& categoryName) const = 0;
        [[nodiscard]] virtual bool setCategoryOptions(const QString& categoryName, const CategoryOptions& options) = 0;
        [[nodiscard]] virtual Path categorySavePath(const QString& categoryName) const = 0;
        [[nodiscard]] virtual Path categorySavePath(const QString& categoryName, const CategoryOptions& options) const = 0;
        [[nodiscard]] virtual Path categoryDownloadPath(const QString& categoryName) const = 0;
        [[nodiscard]] virtual Path categoryDownloadPath(const QString& categoryName, const CategoryOptions& options) const = 0;
        [[nodiscard]] virtual ShareLimits categoryShareLimits(const QString& categoryName) const = 0;
        [[nodiscard]] virtual bool addCategory(const QString& name, const CategoryOptions& options = CategoryOptions{}) = 0;
        [[nodiscard]] virtual bool removeCategory(const QString& name) = 0;
        [[nodiscard]] virtual bool useCategoryPathsInManualMode() const = 0;
        virtual void setUseCategoryPathsInManualMode(const bool value) = 0;

        [[nodiscard]] virtual Path suggestedSavePath(const QString& categoryName, const std::optional<bool> useAutoTMM) const = 0;
        [[nodiscard]] virtual Path suggestedDownloadPath(const QString& categoryName, const std::optional<bool> useAutoTMM) const = 0;

        [[nodiscard]] virtual TagSet tags() const = 0;
        [[nodiscard]] virtual bool hasTag(const Tag& tag) const = 0;
        [[nodiscard]] virtual bool addTag(const Tag& tag) = 0;
        [[nodiscard]] virtual bool removeTag(const Tag& tag) = 0;

        // Torrent Management Mode subsystem (TMM)
        //
        // Each torrent can be either in Manual mode or in Automatic mode
        // In Manual Mode various torrent properties are set explicitly(eg save path)
        // In Automatic Mode various torrent properties are set implicitly(eg save path)
        //     based on the associated category.
        // In Automatic Mode torrent save path can be changed in following cases:
        //     1. Default save path changed
        //     2. Torrent category save path changed
        //     3. Torrent category changed
        //     (unless otherwise is specified)
        [[nodiscard]] virtual bool isAutoTMMDisabledByDefault() const = 0;
        virtual void setAutoTMMDisabledByDefault(const bool value) = 0;
        [[nodiscard]] virtual bool isDisableAutoTMMWhenCategoryChanged() const = 0;
        virtual void setDisableAutoTMMWhenCategoryChanged(const bool value) = 0;
        [[nodiscard]] virtual bool isDisableAutoTMMWhenDefaultSavePathChanged() const = 0;
        virtual void setDisableAutoTMMWhenDefaultSavePathChanged(const bool value) = 0;
        [[nodiscard]] virtual bool isDisableAutoTMMWhenCategorySavePathChanged() const = 0;
        virtual void setDisableAutoTMMWhenCategorySavePathChanged(const bool value) = 0;

        [[nodiscard]] virtual const ShareLimits& shareLimits() const = 0;
        virtual void setShareLimits(ShareLimits shareLimits) = 0;

        [[nodiscard]] virtual QString getDHTBootstrapNodes() const = 0;
        virtual void setDHTBootstrapNodes(const QString& nodes) = 0;
        [[nodiscard]] virtual QString getWebTorrentSTUNServer() const = 0;
        virtual void setWebTorrentSTUNServer(const QString& server) = 0;
        [[nodiscard]] virtual bool isDHTEnabled() const = 0;
        virtual void setDHTEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isLSDEnabled() const = 0;
        virtual void setLSDEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isPeXEnabled() const = 0;
        virtual void setPeXEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isAddTorrentToQueueTop() const = 0;
        virtual void setAddTorrentToQueueTop(const bool value) = 0;
        [[nodiscard]] virtual bool isAddTorrentStopped() const = 0;
        virtual void setAddTorrentStopped(const bool value) = 0;
        [[nodiscard]] virtual Torrent::StopCondition torrentStopCondition() const = 0;
        virtual void setTorrentStopCondition(const Torrent::StopCondition stopCondition) = 0;
        [[nodiscard]] virtual TorrentContentLayout torrentContentLayout() const = 0;
        virtual void setTorrentContentLayout(const TorrentContentLayout value) = 0;
        [[nodiscard]] virtual bool isTrackerEnabled() const = 0;
        virtual void setTrackerEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isAppendExtensionEnabled() const = 0;
        virtual void setAppendExtensionEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isUnwantedFolderEnabled() const = 0;
        virtual void setUnwantedFolderEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual int refreshInterval() const = 0;
        virtual void setRefreshInterval(const int value) = 0;
        [[nodiscard]] virtual bool isPreallocationEnabled() const = 0;
        virtual void setPreallocationEnabled(const bool enabled) = 0;

        [[nodiscard]] virtual bool isTorrentFileBackupEnabled() const = 0;
        virtual void setTorrentFileBackupEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual Path torrentBackupDirectory() const = 0;
        virtual void setTorrentBackupDirectory(const Path& path) = 0;
        [[nodiscard]] virtual bool isFinishedTorrentBackupDirectoryEnabled() const = 0;
        virtual void setFinishedTorrentBackupDirectoryEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual Path finishedTorrentBackupDirectory() const = 0;
        virtual void setFinishedTorrentBackupDirectory(const Path& path) = 0;
        [[nodiscard]] virtual bool removeTorrentFileBackup() const = 0;
        virtual void setRemoveTorrentFileBackup(const bool remove) = 0;

        [[nodiscard]] virtual bool isAddTrackersFromURLEnabled() const = 0;
        virtual void setAddTrackersFromURLEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual QString additionalTrackersURL() const = 0;
        virtual void setAdditionalTrackersURL(const QString& url) = 0;
        [[nodiscard]] virtual QString additionalTrackersFromURL() const = 0;

        // Auto ban Unknown Peer
        [[nodiscard]] virtual bool isAutoBanUnknownPeerEnabled() const = 0;
        virtual void setAutoBanUnknownPeer(const bool value) = 0;

        // Auto ban Bittorrent Media Player Peer
        [[nodiscard]] virtual bool isAutoBanBTPlayerPeerEnabled() const = 0;
        virtual void setAutoBanBTPlayerPeer(const bool value) = 0;

        // Shadowban IP
        [[nodiscard]] virtual bool isShadowBanEnabled() const = 0;
        virtual void setShadowBan(const bool value) = 0;
        [[nodiscard]] virtual QStringList shadowBannedIPs() const = 0;
        virtual void setShadowBannedIPs(const QStringList& newList) = 0;

        [[nodiscard]] virtual int globalDownloadSpeedLimit() const = 0;
        virtual void setGlobalDownloadSpeedLimit(const int limit) = 0;
        [[nodiscard]] virtual int globalUploadSpeedLimit() const = 0;
        virtual void setGlobalUploadSpeedLimit(const int limit) = 0;
        [[nodiscard]] virtual int altGlobalDownloadSpeedLimit() const = 0;
        virtual void setAltGlobalDownloadSpeedLimit(const int limit) = 0;
        [[nodiscard]] virtual int altGlobalUploadSpeedLimit() const = 0;
        virtual void setAltGlobalUploadSpeedLimit(const int limit) = 0;
        [[nodiscard]] virtual int downloadSpeedLimit() const = 0;
        virtual void setDownloadSpeedLimit(const int limit) = 0;
        [[nodiscard]] virtual int uploadSpeedLimit() const = 0;
        virtual void setUploadSpeedLimit(const int limit) = 0;
        [[nodiscard]] virtual bool isAltGlobalSpeedLimitEnabled() const = 0;
        virtual void setAltGlobalSpeedLimitEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isBandwidthSchedulerEnabled() const = 0;
        virtual void setBandwidthSchedulerEnabled(const bool enabled) = 0;

        [[nodiscard]] virtual bool isPerformanceWarningEnabled() const = 0;
        virtual void setPerformanceWarningEnabled(const bool enable) = 0;
        [[nodiscard]] virtual int saveResumeDataInterval() const = 0;
        virtual void setSaveResumeDataInterval(const int value) = 0;
        [[nodiscard]] virtual std::chrono::minutes saveStatisticsInterval() const = 0;
        virtual void setSaveStatisticsInterval(const std::chrono::minutes value) = 0;
        [[nodiscard]] virtual int shutdownTimeout() const = 0;
        virtual void setShutdownTimeout(const int value) = 0;
        [[nodiscard]] virtual int port() const = 0;
        virtual void setPort(const int port) = 0;
        [[nodiscard]] virtual bool isSSLEnabled() const = 0;
        virtual void setSSLEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual int sslPort() const = 0;
        virtual void setSSLPort(const int port) = 0;
        [[nodiscard]] virtual QString networkInterface() const = 0;
        virtual void setNetworkInterface(const QString& iface) = 0;
        [[nodiscard]] virtual QString networkInterfaceName() const = 0;
        virtual void setNetworkInterfaceName(const QString& name) = 0;
        [[nodiscard]] virtual QString networkInterfaceAddress() const = 0;
        virtual void setNetworkInterfaceAddress(const QString& address) = 0;
        [[nodiscard]] virtual int encryption() const = 0;
        virtual void setEncryption(const int state) = 0;
        [[nodiscard]] virtual int maxActiveCheckingTorrents() const = 0;
        virtual void setMaxActiveCheckingTorrents(const int val) = 0;
        [[nodiscard]] virtual bool isI2PEnabled() const = 0;
        virtual void setI2PEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual QString I2PAddress() const = 0;
        virtual void setI2PAddress(const QString& address) = 0;
        [[nodiscard]] virtual int I2PPort() const = 0;
        virtual void setI2PPort(const int port) = 0;
        [[nodiscard]] virtual bool I2PMixedMode() const = 0;
        virtual void setI2PMixedMode(const bool enabled) = 0;
        [[nodiscard]] virtual bool isI2PPeXEnabled() const = 0;
        virtual void setI2PPeXEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual int I2PInboundQuantity() const = 0;
        virtual void setI2PInboundQuantity(const int value) = 0;
        [[nodiscard]] virtual int I2POutboundQuantity() const = 0;
        virtual void setI2POutboundQuantity(const int value) = 0;
        [[nodiscard]] virtual int I2PInboundLength() const = 0;
        virtual void setI2PInboundLength(const int value) = 0;
        [[nodiscard]] virtual int I2POutboundLength() const = 0;
        virtual void setI2POutboundLength(const int value) = 0;
        [[nodiscard]] virtual int I2PInboundLengthVariance() const = 0;
        virtual void setI2PInboundLengthVariance(const int value) = 0;
        [[nodiscard]] virtual int I2POutboundLengthVariance() const = 0;
        virtual void setI2POutboundLengthVariance(const int value) = 0;
        [[nodiscard]] virtual bool isProxyPeerConnectionsEnabled() const = 0;
        virtual void setProxyPeerConnectionsEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual ChokingAlgorithm chokingAlgorithm() const = 0;
        virtual void setChokingAlgorithm(const ChokingAlgorithm mode) = 0;
        [[nodiscard]] virtual SeedChokingAlgorithm seedChokingAlgorithm() const = 0;
        virtual void setSeedChokingAlgorithm(const SeedChokingAlgorithm mode) = 0;
        [[nodiscard]] virtual bool isAddTrackersEnabled() const = 0;
        virtual void setAddTrackersEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual QString additionalTrackers() const = 0;
        virtual void setAdditionalTrackers(const QString& trackers) = 0;
        [[nodiscard]] virtual bool isIPFilteringEnabled() const = 0;
        virtual void setIPFilteringEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual Path IPFilterFile() const = 0;
        virtual void setIPFilterFile(const Path& path) = 0;
        [[nodiscard]] virtual bool announceToAllTrackers() const = 0;
        virtual void setAnnounceToAllTrackers(const bool val) = 0;
        [[nodiscard]] virtual bool announceToAllTiers() const = 0;
        virtual void setAnnounceToAllTiers(const bool val) = 0;
        [[nodiscard]] virtual int peerTurnover() const = 0;
        virtual void setPeerTurnover(const int val) = 0;
        [[nodiscard]] virtual int peerTurnoverCutoff() const = 0;
        virtual void setPeerTurnoverCutoff(const int val) = 0;
        [[nodiscard]] virtual int peerTurnoverInterval() const = 0;
        virtual void setPeerTurnoverInterval(const int val) = 0;
        [[nodiscard]] virtual int requestQueueSize() const = 0;
        virtual void setRequestQueueSize(const int val) = 0;
        [[nodiscard]] virtual int maxOutstandingBlockRequests() const = 0;
        virtual void setMaxOutstandingBlockRequests(const int val) = 0;
        [[nodiscard]] virtual int asyncIOThreads() const = 0;
        virtual void setAsyncIOThreads(const int num) = 0;
        [[nodiscard]] virtual int hashingThreads() const = 0;
        virtual void setHashingThreads(const int num) = 0;
        [[nodiscard]] virtual int filePoolSize() const = 0;
        virtual void setFilePoolSize(const int size) = 0;
        [[nodiscard]] virtual int checkingMemUsage() const = 0;
        virtual void setCheckingMemUsage(int size) = 0;
        [[nodiscard]] virtual int diskCacheSize() const = 0;
        virtual void setDiskCacheSize(int size) = 0;
        [[nodiscard]] virtual int diskCacheTTL() const = 0;
        virtual void setDiskCacheTTL(const int ttl) = 0;
        [[nodiscard]] virtual qint64 diskQueueSize() const = 0;
        virtual void setDiskQueueSize(const qint64 size) = 0;
        [[nodiscard]] virtual DiskIOType diskIOType() const = 0;
        virtual void setDiskIOType(const DiskIOType type) = 0;
        [[nodiscard]] virtual DiskIOReadMode diskIOReadMode() const = 0;
        virtual void setDiskIOReadMode(const DiskIOReadMode mode) = 0;
        [[nodiscard]] virtual DiskIOWriteMode diskIOWriteMode() const = 0;
        virtual void setDiskIOWriteMode(const DiskIOWriteMode mode) = 0;
        [[nodiscard]] virtual bool isCoalesceReadWriteEnabled() const = 0;
        virtual void setCoalesceReadWriteEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool usePieceExtentAffinity() const = 0;
        virtual void setPieceExtentAffinity(const bool enabled) = 0;
        [[nodiscard]] virtual bool isSuggestModeEnabled() const = 0;
        virtual void setSuggestMode(const bool mode) = 0;
        [[nodiscard]] virtual int sendBufferWatermark() const = 0;
        virtual void setSendBufferWatermark(const int value) = 0;
        [[nodiscard]] virtual int sendBufferLowWatermark() const = 0;
        virtual void setSendBufferLowWatermark(const int value) = 0;
        [[nodiscard]] virtual int sendBufferWatermarkFactor() const = 0;
        virtual void setSendBufferWatermarkFactor(const int value) = 0;
        [[nodiscard]] virtual int connectionSpeed() const = 0;
        virtual void setConnectionSpeed(const int value) = 0;
        [[nodiscard]] virtual bool isSeedingOutgoingConnectionsEnabled() const = 0;
        virtual void setSeedingOutgoingConnections(const bool enabled) = 0;
        [[nodiscard]] virtual int socketSendBufferSize() const = 0;
        virtual void setSocketSendBufferSize(const int value) = 0;
        [[nodiscard]] virtual int socketReceiveBufferSize() const = 0;
        virtual void setSocketReceiveBufferSize(const int value) = 0;
        [[nodiscard]] virtual int socketBacklogSize() const = 0;
        virtual void setSocketBacklogSize(const int value) = 0;
        [[nodiscard]] virtual bool isAnonymousModeEnabled() const = 0;
        virtual void setAnonymousModeEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isQueueingSystemEnabled() const = 0;
        virtual void setQueueingSystemEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool ignoreSlowTorrentsForQueueing() const = 0;
        virtual void setIgnoreSlowTorrentsForQueueing(const bool ignore) = 0;
        [[nodiscard]] virtual int downloadRateForSlowTorrents() const = 0;
        virtual void setDownloadRateForSlowTorrents(const int rateInKibiBytes) = 0;
        [[nodiscard]] virtual int uploadRateForSlowTorrents() const = 0;
        virtual void setUploadRateForSlowTorrents(const int rateInKibiBytes) = 0;
        [[nodiscard]] virtual int slowTorrentsInactivityTimer() const = 0;
        virtual void setSlowTorrentsInactivityTimer(const int timeInSeconds) = 0;
        [[nodiscard]] virtual int outgoingPortsMin() const = 0;
        virtual void setOutgoingPortsMin(const int min) = 0;
        [[nodiscard]] virtual int outgoingPortsMax() const = 0;
        virtual void setOutgoingPortsMax(const int max) = 0;
        [[nodiscard]] virtual int UPnPLeaseDuration() const = 0;
        virtual void setUPnPLeaseDuration(const int duration) = 0;
        [[nodiscard]] virtual int peerDSCP() const = 0;
        virtual void setPeerDSCP(const int value) = 0;
        [[nodiscard]] virtual bool ignoreLimitsOnLAN() const = 0;
        virtual void setIgnoreLimitsOnLAN(const bool ignore) = 0;
        [[nodiscard]] virtual bool includeOverheadInLimits() const = 0;
        virtual void setIncludeOverheadInLimits(const bool include) = 0;
        [[nodiscard]] virtual QString announceIP() const = 0;
        virtual void setAnnounceIP(const QString& ip) = 0;
        [[nodiscard]] virtual int announcePort() const = 0;
        virtual void setAnnouncePort(const int port) = 0;
        [[nodiscard]] virtual int maxConcurrentHTTPAnnounces() const = 0;
        virtual void setMaxConcurrentHTTPAnnounces(const int value) = 0;
        [[nodiscard]] virtual bool isReannounceWhenAddressChangedEnabled() const = 0;
        virtual void setReannounceWhenAddressChangedEnabled(const bool enabled) = 0;
        virtual void reannounceToAllTrackers() const = 0;
        [[nodiscard]] virtual int stopTrackerTimeout() const = 0;
        virtual void setStopTrackerTimeout(const int value) = 0;
        [[nodiscard]] virtual int maxConnections() const = 0;
        virtual void setMaxConnections(int max) = 0;
        [[nodiscard]] virtual int maxConnectionsPerTorrent() const = 0;
        virtual void setMaxConnectionsPerTorrent(int max) = 0;
        [[nodiscard]] virtual int maxUploads() const = 0;
        virtual void setMaxUploads(int max) = 0;
        [[nodiscard]] virtual int maxUploadsPerTorrent() const = 0;
        virtual void setMaxUploadsPerTorrent(int max) = 0;
        [[nodiscard]] virtual int maxActiveDownloads() const = 0;
        virtual void setMaxActiveDownloads(int max) = 0;
        [[nodiscard]] virtual int maxActiveUploads() const = 0;
        virtual void setMaxActiveUploads(int max) = 0;
        [[nodiscard]] virtual int maxActiveTorrents() const = 0;
        virtual void setMaxActiveTorrents(int max) = 0;
        [[nodiscard]] virtual BTProtocol btProtocol() const = 0;
        virtual void setBTProtocol(const BTProtocol protocol) = 0;
        [[nodiscard]] virtual bool isUTPRateLimited() const = 0;
        virtual void setUTPRateLimited(const bool limited) = 0;
        [[nodiscard]] virtual MixedModeAlgorithm utpMixedMode() const = 0;
        virtual void setUtpMixedMode(const MixedModeAlgorithm mode) = 0;
        [[nodiscard]] virtual int hostnameCacheTTL() const = 0;
        virtual void setHostnameCacheTTL(const int value) = 0;
        [[nodiscard]] virtual bool isIDNSupportEnabled() const = 0;
        virtual void setIDNSupportEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool multiConnectionsPerIpEnabled() const = 0;
        virtual void setMultiConnectionsPerIpEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool multiConnectionsPerPeerIDEnabled() const = 0;
        virtual void setMultiConnectionsPerPeerIDEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool validateHTTPSTrackerCertificate() const = 0;
        virtual void setValidateHTTPSTrackerCertificate(const bool enabled) = 0;
        [[nodiscard]] virtual bool isSSRFMitigationEnabled() const = 0;
        virtual void setSSRFMitigationEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool blockPeersOnPrivilegedPorts() const = 0;
        virtual void setBlockPeersOnPrivilegedPorts(const bool enabled) = 0;
        [[nodiscard]] virtual bool isTrackerFilteringEnabled() const = 0;
        virtual void setTrackerFilteringEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isExcludedFileNamesEnabled() const = 0;
        virtual void setExcludedFileNamesEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual QStringList excludedFileNames() const = 0;
        virtual void setExcludedFileNames(const QStringList& newList) = 0;
        virtual void applyFilenameFilter(const PathList& files, QList<BitTorrent::DownloadPriority>& priorities) = 0;
        [[nodiscard]] virtual QStringList bannedIPs() const = 0;
        virtual void setBannedIPs(const QStringList& newList) = 0;
        [[nodiscard]] virtual ResumeDataStorageType resumeDataStorageType() const = 0;
        virtual void setResumeDataStorageType(const ResumeDataStorageType type) = 0;
        [[nodiscard]] virtual bool isMergeTrackersEnabled() const = 0;
        virtual void setMergeTrackersEnabled(const bool enabled) = 0;
        [[nodiscard]] virtual bool isStartPaused() const = 0;
        virtual void setStartPaused(const bool value) = 0;
        [[nodiscard]] virtual TorrentContentRemoveOption torrentContentRemoveOption() const = 0;
        virtual void setTorrentContentRemoveOption(const TorrentContentRemoveOption option) = 0;

        [[nodiscard]] virtual bool isRestored() const = 0;

        [[nodiscard]] virtual bool isPaused() const = 0;
        virtual void pause() = 0;
        virtual void resume() = 0;

        [[nodiscard]] virtual Torrent* getTorrent(const TorrentID& id) const = 0;
        [[nodiscard]] virtual Torrent* findTorrent(const InfoHash& infoHash) const = 0;
        [[nodiscard]] virtual QList<Torrent*> torrents() const = 0;
        [[nodiscard]] virtual qsizetype torrentsCount() const = 0;
        [[nodiscard]] virtual const SessionStatus& status() const = 0;
        [[nodiscard]] virtual const CacheStatus& cacheStatus() const = 0;
        [[nodiscard]] virtual bool isListening() const = 0;

        virtual void banIP(const QString& ip) = 0;
        virtual void shadowbanIP(const QString& ip) = 0;

        [[nodiscard]] virtual bool isKnownTorrent(const InfoHash& infoHash) const = 0;
        [[nodiscard]] virtual bool addTorrent(const TorrentDescriptor& torrentDescr, const AddTorrentParams& params = AddTorrentParams{}) = 0;
        [[nodiscard]] virtual bool removeTorrent(const TorrentID& id, const TorrentRemoveOption deleteOption = TorrentRemoveOption::KeepContent) = 0;
        [[nodiscard]] virtual bool downloadMetadata(const TorrentDescriptor& torrentDescr) = 0;
        [[nodiscard]] virtual bool cancelDownloadMetadata(const TorrentID& id) = 0;

        virtual void increaseTorrentsQueuePos(const QList<TorrentID>& ids) = 0;
        virtual void decreaseTorrentsQueuePos(const QList<TorrentID>& ids) = 0;
        virtual void topTorrentsQueuePos(const QList<TorrentID>& ids) = 0;
        virtual void bottomTorrentsQueuePos(const QList<TorrentID>& ids) = 0;

        [[nodiscard]] virtual QString lastExternalIPv4Address() const = 0;
        [[nodiscard]] virtual QString lastExternalIPv6Address() const = 0;

        [[nodiscard]] virtual qint64 freeDiskSpace() const = 0;

    signals:
        void startupProgressUpdated(const int progress);
        void addTorrentFailed(const InfoHash& infoHash, const QString& reason);
        void allTorrentsFinished();
        void categoryAdded(const QString& categoryName);
        void categoryRemoved(const QString& categoryName);
        void categoryOptionsChanged(const QString& categoryName);
        void IPFilterParsed(const bool error, const int ruleCount);
        void metadataDownloaded(const TorrentInfo& info);
        void restored();
        void paused();
        void resumed();
        void speedLimitModeChanged(const bool alternative);
        void statsUpdated();
        void subcategoriesSupportChanged();
        void tagAdded(const Tag& tag);
        void tagRemoved(const Tag& tag);
        void torrentsLoaded(const QList<Torrent*>& torrents);
        void torrentsUpdated(const QList<Torrent*>& torrents);
        void freeDiskSpaceChecked(const qint64 result);

        void torrentAboutToBeRemoved(Torrent* const torrent);
        void torrentAdded(Torrent* const torrent);
        void duplicateTorrentDetected(const InfoHash& infoHash, Torrent* const torrent, const QString& message);
        void torrentCategoryChanged(Torrent* const torrent, const QString& oldCategory);
        void torrentFinished(Torrent* const torrent);
        void torrentFinishedChecking(Torrent* const torrent);
        void torrentMetadataReceived(Torrent* const torrent);
        void torrentStopped(Torrent* const torrent);
        void torrentStarted(Torrent* const torrent);
        void torrentSavePathChanged(Torrent* const torrent);
        void torrentSavingModeChanged(Torrent* const torrent);
        void torrentTagAdded(Torrent* const torrent, const Tag& tag);
        void torrentTagRemoved(Torrent* const torrent, const Tag& tag);
        void torrentContentFileRenamed(Torrent* const torrent, const int index, const Path& oldFilePath);
        void torrentContentFolderRenamed(Torrent* const torrent, const Path& newFolderPath, const Path& oldFolderPath, const QHash<int, Path>& renamedFiles);
        void torrentContentFolderRenamingFailed(Torrent* const torrent, const Path& newFolderPath, const Path& oldFolderPath, const QHash<int, Path>& renamedFiles, const QList<int>& failedFileIndexes);
        void torrentIOError(Torrent* const torrent, const QString& message);
        void torrentInfoHashChanged(Torrent* const torrent, const InfoHash& prevInfoHash);
        void trackersAdded(Torrent* const torrent, const QList<TrackerEntry>& trackers);
        void trackersReset(Torrent* const torrent, const QList<TrackerEntryStatus>& oldEntries, const QList<TrackerEntry>& newEntries);
        void trackersRemoved(Torrent* const torrent, const QStringList& trackers);
        void trackerSuccess(Torrent* const torrent, const QString& tracker);
        void trackerWarning(Torrent* const torrent, const QString& tracker);
        void trackerError(Torrent* const torrent, const QString& tracker);
        void trackerEntryStatusesUpdated(Torrent* const torrent, const QHash<QString, TrackerEntryStatus>& updatedTrackers);
    };
}
