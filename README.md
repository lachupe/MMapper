MMapper
============================

## This fork

This is [lachupe/MMapper](https://github.com/lachupe/MMapper), branch `mume3d`: upstream MMapper plus the
**frontend protocol** that [mume3d](https://github.com/lachupe/mume3d), a 3D graphical client for MUME, talks to.
MMapper keeps the connection to MUME, the parsing and the map, and publishes what it knows (session state, position,
the character, the group, rooms, fights, shops and guilds) as `MMapper.*` packages over a local WebSocket
(`src/frontend/`, port 4243 by default; off until "Frontend protocol enabled" is set). mume3d can be your only window,
or run beside your usual client connected to the same MMapper. The protocol's spec lives in mume3d:
`docs/specs/mmapper_frontend_protocol_spec.md`. Everything below is upstream's README.

**Branch `exp/core-backend`** is an experiment: MMapper cut down to a headless backend for mume3d
(`mmapper-core`: no GUI, no map, no path machine). See [CORE-BACKEND.md](CORE-BACKEND.md) for what changed,
how to run it, and the protocol fields mume3d has to follow.

[![Discord Chat](https://img.shields.io/discord/1091792379503190086.svg)](https://discord.gg/bztx2wjrR9)
[![Contributors](https://img.shields.io/github/contributors/MUME/MMapper.svg?style=flat)](https://github.com/MUME/MMapper/graphs/contributors)
[![Code Coverage](https://codecov.io/gh/MUME/MMapper/branch/master/graph/badge.svg)](https://codecov.io/gh/MUME/MMapper)
[![GitHub](https://img.shields.io/github/license/MUME/MMapper.svg)](https://github.com/MUME/MMapper/blob/master/COPYING.txt)
[![snapcraft](https://snapcraft.io/mmapper/badge.svg)](https://snapcraft.io/mmapper)
[![Flathub Downloads](https://img.shields.io/flathub/downloads/org.mume.MMapper)](https://flathub.org/apps/org.mume.MMapper)

[![MMapper Screenshot](/../master/appdata/screenshot1.png?raw=true "MMapper")<br>Download the latest version of MMapper](https://github.com/MUME/MMapper/releases)

## Overview
MMapper is a graphical mapping tool for the MUD (Multi-User Dungeon) game MUME (Multi-Users in Middle Earth). While MUME traditionally offers a text-only interface, MMapper enhances the experience by providing a **dynamic, interactive map** of the game world. Acting as a bridge between the MUME server and your game client, MMapper analyzes real-time game data and visually displays your character’s position on the map.

## Why Use MMapper?
- **Visualize Your World**: Tired of memorizing directions? MMapper automatically maps rooms, terrain, and exits, updating the map in real time as you explore, so you always have an accurate view of your surroundings.
- **Navigate Easily**: By highlighting terrain types (e.g., forests, roads, mountains) and exits, MMapper helps you quickly understand your environment and find the fastest path.
- **Enhanced Gameplay**: With features like terrain detection, pseudo-3D views, and group map sharing, MMapper adds an extra layer of convenience and immersion to your MUME experience.

## Key Features
- **Automated Mapping**: Rooms, terrain types, exits, and connections are automatically mapped and updated as you explore. The map updates in real-time as you move through the game world.
- **Interactive Map**: Fast OpenGL rendering provides smooth navigation, and the pseudo-3D view allows you to manage room layers with drag-and-drop functionality.
- **Multi-Platform Support**: MMapper is available for Windows, Linux, and macOS, allowing you to use it on any major platform.
- **Group Map Sharing**: See the movement of other players on your map in real-time, making it easier to track team members and collaborate.
- **Built-In MUD Client**: MMapper includes a MUD client, letting you easily interact with the game world while simultaneously managing your map.
- **Remote Editing**: Instead of using the MUD’s built-in editor, you can edit your map’s text file with your favorite text editor or MMapper’s built-in editor for a more comfortable editing experience.

## Getting Started and Installation
To get started with MMapper, follow the [setup instructions](https://github.com/MUME/MMapper/wiki) in our wiki. It includes detailed steps for configuring MMapper with your MUME client and installing it on Linux, Windows, and macOS. Once installed, you'll be ready to start your mapping with ease.

## Contributing
We welcome contributions to MMapper! If you're interested in improving the tool, simply submit a pull request on GitHub. Your contributions will help improve the experience for all MUME players. You can also read the [BUILD.md](BUILD.md) to get started with building MMapper from source.
