/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2017-2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2024  Jonathan Ketchker
 * Copyright (C) 2010  Christophe Dumez <chris@qbittorrent.org>
 * Copyright (C) 2010  Arnaud Demaiziere <arnaud@qbittorrent.org>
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

/*
 * RSS Session configuration file format (JSON):
 *
 * =============== BEGIN ===============
 * {
 *     "folder1": {
 *         "subfolder1": {
 *             "Feed name 1 (Alias)": {
 *                 "uid": "feed unique identifier",
 *                 "url": "http://some-feed-url1"
 *             }
 *             "Feed name 2 (Alias)": {
 *                 "uid": "feed unique identifier",
 *                 "url": "http://some-feed-url2"
 *             }
 *         },
 *         "subfolder2": {},
 *         "Feed name 3 (Alias)": {
 *             "uid": "feed unique identifier",
 *             "url": "http://some-feed-url3"
 *         }
 *     },
 *     "folder2": {},
 *     "folder3": {}
 * }
 * ================ END ================
 *
 * 1.   Document is JSON object (the same as Folder)
 * 2.   Folder is JSON object (keys are Item names, values are Items)
 * 3.   Feed is JSON object (keys are property names, values are property values; 'uid' and 'url' are required)
 */

#include "base/3rdparty/expected.hpp"
#include "base/settingvalue.h"
#include "base/utils/thread.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <chrono>

class QThread;

class Application;
class AsyncFileStorage;

namespace RSS
{
    class Feed;
    class Folder;
    class Item;

    class Session final : public QObject
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(Session)

        friend class ::Application;

        explicit Session();
        ~Session() override;

    public:
        [[nodiscard]] static Session* instance();

        [[nodiscard]] bool isProcessingEnabled() const;
        void setProcessingEnabled(const bool enabled);

        [[nodiscard]] QThread* workingThread() const;
        [[nodiscard]] AsyncFileStorage* confFileStorage() const;
        [[nodiscard]] AsyncFileStorage* dataFileStorage() const;

        [[nodiscard]] int maxArticlesPerFeed() const;
        void setMaxArticlesPerFeed(const int n);

        [[nodiscard]] int refreshInterval() const;
        void setRefreshInterval(const int refreshInterval);

        [[nodiscard]] std::chrono::seconds fetchDelay() const;
        void setFetchDelay(const std::chrono::seconds delay);

        [[nodiscard]] nonstd::expected<Folder*, QString> addFolder(const QString& path);
        [[nodiscard]] nonstd::expected<Feed*, QString> addFeed(const QString& url, const QString& path, const std::chrono::seconds refreshInterval = {});
        [[nodiscard]] nonstd::expected<void, QString> setFeedURL(const QString& path, const QString& url);
        [[nodiscard]] nonstd::expected<void, QString> setFeedURL(Feed* const feed, const QString& url);
        [[nodiscard]] nonstd::expected<void, QString> moveItem(const QString& itemPath, const QString& destPath);
        [[nodiscard]] nonstd::expected<void, QString> moveItem(Item* const item, const QString& destPath);
        [[nodiscard]] nonstd::expected<void, QString> removeItem(const QString& itemPath);

        [[nodiscard]] QList<Item*> items() const;
        [[nodiscard]] Item* itemByPath(const QString& path) const;
        [[nodiscard]] QList<Feed*> feeds() const;
        [[nodiscard]] Feed* feedByURL(const QString& url) const;

        [[nodiscard]] Folder* rootFolder() const;

    signals:
        void processingStateChanged(const bool enabled);
        void maxArticlesPerFeedChanged(const int n);
        void itemAdded(Item* const item);
        void itemPathChanged(Item* const item);
        void itemAboutToBeRemoved(Item* const item);
        void feedIconLoaded(Feed* const feed);
        void feedStateChanged(Feed* const feed);
        void feedURLChanged(Feed* const feed, const QString& oldURL);

    private slots:
        void handleItemAboutToBeDestroyed(Item* const item);
        void handleFeedTitleChanged(Feed* const feed);

    private:
        [[nodiscard]] QUuid generateUID() const;
        void load();
        [[nodiscard]] bool loadFolder(const QJsonObject& jsonObj, Folder* const folder);
        void loadLegacy();
        void store();
        [[nodiscard]] nonstd::expected<Folder*, QString> prepareItemDest(const QString& path);
        [[nodiscard]] Folder* addSubfolder(const QString& name, Folder* const parentFolder);
        [[nodiscard]] Feed* addFeedToFolder(const QUuid& uid, const QString& url, const QString& name, Folder* const parentFolder, const std::chrono::seconds refreshInterval);
        void addItem(Item* const item, Folder* const destFolder);
        void refresh();
        [[nodiscard]] std::chrono::system_clock::time_point refreshFeed(Feed* const feed, const std::chrono::system_clock::time_point& currentTimepoint);

        static QPointer<Session> m_instance;

        CachedSettingValue<bool> m_storeProcessingEnabled;
        CachedSettingValue<int> m_storeRefreshInterval;
        CachedSettingValue<qint64> m_storeFetchDelay;
        CachedSettingValue<int> m_storeMaxArticlesPerFeed;
        Utils::Thread::UniquePtr m_workingThread;
        AsyncFileStorage* m_confFileStorage = nullptr;
        AsyncFileStorage* m_dataFileStorage = nullptr;
        QTimer m_refreshTimer;
        QHash<QString, Item*> m_itemsByPath;
        QHash<QUuid, Feed*> m_feedsByUID;
        QHash<QString, Feed*> m_feedsByURL;
        QHash<Feed*, std::chrono::system_clock::time_point> m_refreshTimepoints;
    };
}
