#pragma once

#include "base/logger.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QString>
#include <QVector>
#include <libtorrent/peer_info.hpp>

#include <algorithm>
#include <fstream>
#include <string>

namespace
{

    [[nodiscard]] bool qregex_has_match(const QRegularExpression& re, const QString& str)
    {
        const auto m = re.match(str);
        return m.hasMatch();
    }

}

class peer_filter
{
public:
    explicit peer_filter(const QString& filter_file)
    {
        const QString log_tag = QFileInfo{ filter_file }.fileName();

        std::ifstream ifs{ filter_file.toStdString() };
        std::string peer_id, client;
        while (ifs >> peer_id >> client)
        {
            const QRegularExpression peer_id_re{ QString::fromStdString(peer_id) };
            const QRegularExpression client_re{ QString::fromStdString(client) };

            const auto msg_tmpl = u"'%1': invalid %2 matching expression '%3' detected at line %4, ignoring rule"_s;
            const int line = m_filters.size() + 1;

            if (!peer_id_re.isValid())
            {
                LogMsg(msg_tmpl.arg(log_tag).arg(u"peer id"_s).arg(peer_id_re.pattern()).arg(line), Log::WARNING);
            }

            if (!client_re.isValid())
            {
                LogMsg(msg_tmpl.arg(log_tag).arg(u"client name"_s).arg(client_re.pattern()).arg(line), Log::WARNING);
            }

            if (peer_id_re.isValid() && client_re.isValid())
            {
                m_filters.append({ peer_id_re, client_re });
            }
        }
    }

    [[nodiscard]] bool match_peer(const lt::peer_info& info, const bool skip_name) const
    {
        const QString peer_id = QString::fromLatin1(info.pid.data(), 8);
        const QString client = QString::fromStdString(info.client);
        return std::any_of(m_filters.begin(), m_filters.end(),
                           [&](const auto& filter) {
                               return qregex_has_match(filter[0], peer_id) &&
                                      (skip_name || qregex_has_match(filter[1], client));
                           });
    }

    [[nodiscard]] bool is_empty() const { return m_filters.isEmpty(); }
    [[nodiscard]] int rules_count() const { return m_filters.size(); }

private:
    QVector<QVector<QRegularExpression>> m_filters;
};
