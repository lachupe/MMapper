#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

#include "../global/macros.h"
#include "mumeproto/Host.h"

#include <QJsonObject>
#include <QString>

/// Where the GUI keeps the user's Log rules (mumeproto::FrontendHost::loadUserRules(),
/// saveUserRules()): `MMapper-log-rules.json` beside MMapper's settings file, in MMapper's format.
namespace frontend_log_rules_file {

/// What the file at `path` holds; an empty `json` where there is no file, and `unreadable` where
/// there is one that cannot be read.
NODISCARD mumeproto::HostUserRules load(const QString &path);

/// Writes `json` to `path` atomically, its folder made and the file as it was kept once as
/// `<path>.bak`. False, with `error` set, when it could not.
NODISCARD bool save(const QString &path, const QJsonObject &json, QString *error);

} // namespace frontend_log_rules_file
