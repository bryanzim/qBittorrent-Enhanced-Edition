/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2017-2026  Vladimir Golovnev <glassez@yandex.ru>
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

#include <QHash>
#include <QTreeWidget>

namespace RSS
{
    class Article;
    class Feed;
    class Folder;
    class Item;
}

class FeedListWidget final : public QTreeWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(FeedListWidget)

public:
    explicit FeedListWidget(QWidget* const parent);

    [[nodiscard]] QTreeWidgetItem* stickyItemAllArticles() const;
    [[nodiscard]] QTreeWidgetItem* stickyItemUnreadArticles() const;
    [[nodiscard]] bool isStickyItem(QTreeWidgetItem* const item) const;
    [[nodiscard]] QList<QTreeWidgetItem*> getAllOpenedFolders(QTreeWidgetItem* const parent = nullptr) const;
    [[nodiscard]] RSS::Item* getRSSItem(QTreeWidgetItem* const item) const;
    [[nodiscard]] QTreeWidgetItem* mapRSSItem(RSS::Item* const rssItem) const;
    [[nodiscard]] QString itemPath(QTreeWidgetItem* const item) const;
    [[nodiscard]] bool isFeed(QTreeWidgetItem* const item) const;
    [[nodiscard]] bool isFolder(QTreeWidgetItem* const item) const;

private slots:
    void handleItemAdded(RSS::Item* const rssItem);
    void handleFeedStateChanged(RSS::Feed* const feed);
    void handleFeedIconLoaded(RSS::Feed* const feed);
    void handleItemUnreadCountChanged(RSS::Item* const rssItem);
    void handleItemPathChanged(RSS::Item* const rssItem);
    void handleItemAboutToBeRemoved(RSS::Item* const rssItem);

private:
    void dragMoveEvent(QDragMoveEvent* const event) override;
    void dropEvent(QDropEvent* const event) override;
    [[nodiscard]] QTreeWidgetItem* createItem(RSS::Item* const rssItem, QTreeWidgetItem* const parentItem = nullptr);
    void fill(QTreeWidgetItem* const parent, RSS::Folder* const rssParent);

    QHash<RSS::Item*, QTreeWidgetItem*> m_rssToTreeItemMapping;
    QTreeWidgetItem* m_stickyItemAllArticles = nullptr;
    QTreeWidgetItem* m_stickyItemUnreadArticles = nullptr;
};
