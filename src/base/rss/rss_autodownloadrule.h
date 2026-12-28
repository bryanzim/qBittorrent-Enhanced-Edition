/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2017-2023  Vladimir Golovnev <glassez@yandex.ru>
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

#include "base/bittorrent/addtorrentparams.h"
#include "base/global.h"
#include "base/pathfwd.h"

#include <QSharedDataPointer>
#include <QVariant>

#include <optional>

class QDateTime;
class QJsonObject;
class QRegularExpression;

namespace RSS
{
    struct AutoDownloadRuleData;

    class AutoDownloadRule
    {
    public:
        explicit AutoDownloadRule(const QString& name = {});
        AutoDownloadRule(const AutoDownloadRule& other);
        ~AutoDownloadRule();

        AutoDownloadRule& operator=(const AutoDownloadRule& other);

        [[nodiscard]] QString name() const;
        void setName(const QString& name);

        [[nodiscard]] bool isEnabled() const;
        void setEnabled(const bool enable);

        [[nodiscard]] int priority() const;
        void setPriority(const int value);

        [[nodiscard]] QString mustContain() const;
        void setMustContain(const QString& tokens);
        [[nodiscard]] QString mustNotContain() const;
        void setMustNotContain(const QString& tokens);
        [[nodiscard]] QStringList feedURLs() const;
        void setFeedURLs(const QStringList& urls);
        [[nodiscard]] int ignoreDays() const;
        void setIgnoreDays(const int d);
        [[nodiscard]] QDateTime lastMatch() const;
        void setLastMatch(const QDateTime& lastMatch);
        [[nodiscard]] bool useRegex() const;
        void setUseRegex(const bool enabled);
        [[nodiscard]] bool useSmartFilter() const;
        void setUseSmartFilter(const bool enabled);
        [[nodiscard]] QString episodeFilter() const;
        void setEpisodeFilter(const QString& e);

        [[nodiscard]] QStringList previouslyMatchedEpisodes() const;
        void setPreviouslyMatchedEpisodes(const QStringList& previouslyMatchedEpisodes);

        [[nodiscard]] BitTorrent::AddTorrentParams addTorrentParams() const;
        void setAddTorrentParams(BitTorrent::AddTorrentParams addTorrentParams);

        [[nodiscard]] bool matches(const QVariantHash& articleData) const;
        [[nodiscard]] bool accepts(const QVariantHash& articleData);

        friend bool operator==(const AutoDownloadRule& left, const AutoDownloadRule& right);

        [[nodiscard]] QJsonObject toJsonObject() const;
        [[nodiscard]] static AutoDownloadRule fromJsonObject(const QJsonObject& jsonObj, const QString& name = {});

        [[nodiscard]] QVariantHash toLegacyDict() const;
        [[nodiscard]] static AutoDownloadRule fromLegacyDict(const QVariantHash& dict);

    private:
        [[nodiscard]] bool matchesMustContainExpression(const QString& articleTitle) const;
        [[nodiscard]] bool matchesMustNotContainExpression(const QString& articleTitle) const;
        [[nodiscard]] bool matchesEpisodeFilterExpression(const QString& articleTitle) const;
        [[nodiscard]] bool matchesSmartEpisodeFilter(const QString& articleTitle) const;
        [[nodiscard]] bool matchesExpression(const QString& articleTitle, const QString& expression) const;
        [[nodiscard]] QRegularExpression cachedRegex(const QString& expression, const bool isRegex = true) const;

        QSharedDataPointer<AutoDownloadRuleData> m_dataPtr;
    };

    [[nodiscard]] bool operator==(const AutoDownloadRule& left, const AutoDownloadRule& right);
}
