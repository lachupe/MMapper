#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (C) 2026 The MMapper Authors

class MapData;
class PrespammedPath;

void enterSessionTest(int &argc, char **argv);

MapData &sessionMapData();
PrespammedPath &sessionPath();
