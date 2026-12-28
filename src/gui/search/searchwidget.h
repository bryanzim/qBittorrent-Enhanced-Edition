/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2015-2025  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2020, Will Da Silva <will@willdasilva.xyz>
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

#include "base/utils/thread.h"
#include "gui/guiapplicationcomponent.h"

#include <QPointer>
#include <QSet>
#include <QWidget>

class QEvent;
class QObject;
class QStringListModel;

class SearchJobWidget;

namespace Ui
{
    class SearchWidget;
}

class SearchWidget : public GUIApplicationComponent<QWidget>
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SearchWidget)

public:
    explicit SearchWidget(IGUIApplication* const app, QWidget* const parent);
    ~SearchWidget() override;

    void giveFocusToSearchInput();

signals:
    void searchFinished(const bool failed);

private:
    [[nodiscard]] bool eventFilter(QObject* const object, QEvent* const event) override;

    void onPreferencesChanged();

    void pluginsButtonClicked();
    void searchButtonClicked();
    void stopButtonClicked();
    void searchTextEdited(const QString& text);
    void currentTabChanged(const int index);

    void tabStatusChanged(SearchJobWidget* const tab);

    void closeTab(const int index);
    void closeAllTabs();
    void refreshTab(SearchJobWidget* const searchJobWidget);
    void showTabMenu(const int index);

    void selectMultipleBox(const int index);
    void toggleFocusBetweenLineEdits();
    void adjustSearchButton();

    void fillCatCombobox();
    void fillPluginComboBox();
    void selectActivePage();

    [[nodiscard]] QString selectedCategory() const;
    [[nodiscard]] QStringList selectedPlugins() const;

    [[nodiscard]] QString generateTabID() const;
    [[nodiscard]] int addTab(const QString& tabID, SearchJobWidget* const searchJobWdget);

    void loadHistory();
    void restoreSession();
    void updateHistory(const QString& newSearchPattern);
    void saveSession();

    void createSearchPatternCompleter();

    Ui::SearchWidget* m_ui = nullptr;
    QPointer<SearchJobWidget> m_currentSearchTab; // Selected tab
    bool m_isNewQueryString = false;
    QHash<QString, SearchJobWidget*> m_tabWidgets;

    bool m_storeOpenedTabs = false;
    bool m_storeOpenedTabsResults = false;
    bool m_isSessionRestored = false;
    bool m_isSessionChanged = false;
    int m_historyLength = 0;

    Utils::Thread::UniquePtr m_ioThread;

    class DataStorage;
    DataStorage* m_dataStorage = nullptr;

    QStringListModel* m_searchPatternCompleterModel = nullptr;
};
