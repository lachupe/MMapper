// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "FrontendLogRulesFile.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

namespace frontend_log_rules_file {

mumeproto::HostUserRules load(const QString &path)
{
    mumeproto::HostUserRules rules;
    rules.file = path;
    QFile file{path};
    if (!file.exists()) {
        return rules;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        rules.unreadable = file.errorString();
        return rules;
    }
    rules.json = file.readAll();
    if (rules.json.isEmpty()) {
        // An empty file is no rule file; it is left as it is.
        rules.unreadable = QStringLiteral("the file is empty");
    }
    return rules;
}

bool save(const QString &path, const QJsonObject &json, QString *const error)
{
    if (path.isEmpty()) {
        *error = QStringLiteral("MMapper has no file for the rules");
        return false;
    }
    if (!QDir{}.mkpath(QFileInfo{path}.absolutePath())) {
        *error = QStringLiteral("Cannot make the folder of %1").arg(path);
        return false;
    }
    if (QFile::exists(path)) {
        // The file as it was, kept once.
        const QString backup = path + QStringLiteral(".bak");
        QFile::remove(backup);
        if (!QFile::copy(path, backup)) {
            qWarning() << "[log] could not keep" << backup;
        }
    }
    QSaveFile file{path};
    if (!file.open(QIODevice::WriteOnly)) {
        *error = file.errorString();
        return false;
    }
    file.write(QJsonDocument{json}.toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        *error = file.errorString();
        return false;
    }
    return true;
}

} // namespace frontend_log_rules_file
