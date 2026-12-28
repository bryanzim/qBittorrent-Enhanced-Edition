/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2024  Vladimir Golovnev <glassez@yandex.ru>
 * Copyright (C) 2016  Eugene Shalygin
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

#include "base/pathfwd.h"

#include <QComboBox>
#include <QLineEdit>
#include <QValidator>
#include <QtContainerFwd>

class QAction;
class QContextMenuEvent;
class QFileIconProvider;
class QFileSystemModel;
class QKeyEvent;

namespace Private
{
    class FileSystemPathValidator final : public QValidator
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(FileSystemPathValidator)

    public:
        enum class TestResult
        {
            OK,
            DoesNotExist,
            NotADir,
            NotAFile,
            CantRead,
            CantWrite
        };

        explicit FileSystemPathValidator(QObject* const parent = nullptr);

        [[nodiscard]] bool strictMode() const;
        void setStrictMode(const bool value);

        [[nodiscard]] bool existingOnly() const;
        void setExistingOnly(const bool value);

        [[nodiscard]] bool filesOnly() const;
        void setFilesOnly(const bool value);

        [[nodiscard]] bool directoriesOnly() const;
        void setDirectoriesOnly(const bool value);

        [[nodiscard]] bool checkReadPermission() const;
        void setCheckReadPermission(const bool value);

        [[nodiscard]] bool checkWritePermission() const;
        void setCheckWritePermission(const bool value);

        [[nodiscard]] TestResult lastTestResult() const;
        [[nodiscard]] QValidator::State lastValidationState() const;

        [[nodiscard]] QValidator::State validate(QString& input, int& pos) const override;

    private:
        [[nodiscard]] TestResult testPath(const Path& path) const;

        bool m_strictMode = false;
        bool m_existingOnly = false;
        bool m_filesOnly = false;
        bool m_directoriesOnly = false;
        bool m_checkReadPermission = false;
        bool m_checkWritePermission = false;

        mutable TestResult m_lastTestResult = TestResult::DoesNotExist;
        mutable QValidator::State m_lastValidationState = QValidator::Invalid;
    };

    class IFileEditorWithCompletion
    {
    public:
        virtual ~IFileEditorWithCompletion() = default;
        virtual void completeDirectoriesOnly(const bool completeDirsOnly) = 0;
        virtual void setFilenameFilters(const QStringList& filters) = 0;
        virtual void setBrowseAction(QAction* const action) = 0;
        virtual void setValidator(QValidator* const validator) = 0;
        [[nodiscard]] virtual QString placeholder() const = 0;
        virtual void setPlaceholder(const QString& val) = 0;
        [[nodiscard]] virtual QWidget* widget() = 0;
    };

    class FileLineEdit final : public QLineEdit, public IFileEditorWithCompletion
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(FileLineEdit)

    public:
        explicit FileLineEdit(QWidget* const parent = nullptr);
        ~FileLineEdit();

        void completeDirectoriesOnly(const bool completeDirsOnly) override;
        void setFilenameFilters(const QStringList& filters) override;
        void setBrowseAction(QAction* const action) override;
        void setValidator(QValidator* const validator) override;
        [[nodiscard]] QString placeholder() const override;
        void setPlaceholder(const QString& val) override;
        [[nodiscard]] QWidget* widget() override;

    protected:
        void keyPressEvent(QKeyEvent* const event) override;
        void contextMenuEvent(QContextMenuEvent* const event) override;

    private:
        void showCompletionPopup();
        void validateText();

        [[nodiscard]] static QString warningText(const FileSystemPathValidator::TestResult result);

        QFileSystemModel* m_completerModel = nullptr;
        QAction* m_browseAction = nullptr;
        QAction* m_warningAction = nullptr;
        QFileIconProvider* m_iconProvider = nullptr;
        bool m_completeDirectoriesOnly = false;
        QStringList m_filenameFilters;
    };

    class FileComboEdit final : public QComboBox, public IFileEditorWithCompletion
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(FileComboEdit)

    public:
        explicit FileComboEdit(QWidget* const parent = nullptr);

        void completeDirectoriesOnly(const bool completeDirsOnly) override;
        void setFilenameFilters(const QStringList& filters) override;
        void setBrowseAction(QAction* const action) override;
        void setValidator(QValidator* const validator) override;
        [[nodiscard]] QString placeholder() const override;
        void setPlaceholder(const QString& val) override;
        [[nodiscard]] QWidget* widget() override;

    protected:
        [[nodiscard]] QString text() const;
    };
}
