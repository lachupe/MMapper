add_compile_definitions(MM_TESTING)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
)

include_directories(SYSTEM ${GLM_INCLUDE_DIR})
include_directories(SYSTEM ${IMMER_INCLUDE_DIR})

if(MMAPPER_IS_DEBUG)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(
            -Wno-extra-semi-stmt
            -Wno-missing-noreturn
            -Wno-unreachable-code-return
            -Wno-unused-const-variable
            -Wno-unused-function
            -Wno-unused-parameter
            -Wno-unused-template
            -Wno-unused-variable
            -Werror=unused-result
        )
    endif()
endif()

# Glyph atlas
set(font_SRCS
    ../src/font/GlyphAtlas.cpp
    ../src/font/GlyphAtlas.h
)
set(TestFont_SRCS TestFont.cpp)
add_executable(TestFont ${TestFont_SRCS} ${font_SRCS})
add_dependencies(TestFont mm_test mm_global)
target_link_libraries(TestFont
        mm_test
        mm_global
        Qt6::Gui
        Qt6::Test
        Qt6::Widgets
        coverage_config)
set_target_properties(
  TestFont PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestFont COMMAND TestFont)

# Common test library
add_library(mm_test STATIC
    ../src/configuration/configuration.cpp
    ../src/configuration/configuration.h
    ../src/configuration/GroupConfig.cpp
    ../src/configuration/GroupConfig.h
    ../src/observer/gameobserver.cpp
    ../src/observer/gameobserver.h
    ../src/parser/ObserverAdapters.cpp
    ../src/parser/ObserverAdapters.h
    ../src/proxy/GmcpMessage.cpp
    ../src/proxy/GmcpMessage.h
)
set_target_properties(mm_test PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    COMPILE_FLAGS "${WARNING_FLAGS}"
)
target_link_libraries(mm_test
    mm_global
    mumetext
    Qt6::Core
    Qt6::Network
    coverage_config
)

# The parser's line readers are mumetext's (mume3d-libs); their own tests are there.
add_library(mm_parser_lines INTERFACE)
target_link_libraries(mm_parser_lines INTERFACE mumetext)

# Clock
set(clock_SRCS
    ../src/clock/ClockStrings.cpp
    ../src/clock/ClockStrings.h
    ../src/clock/mumeclock.cpp
    ../src/clock/mumeclock.h
    ../src/clock/mumemoment.cpp
    ../src/clock/mumemoment.h
    )
set(TestClock_SRCS testclock.cpp)
add_executable(TestClock ${TestClock_SRCS} ${clock_SRCS})
add_dependencies(TestClock mm_test mm_global)
target_link_libraries(TestClock
        mm_test
        mm_global
        Qt6::Network
        Qt6::Gui
        Qt6::Test
        Qt6::Widgets
        coverage_config)
set_target_properties(
  TestClock PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestClock COMMAND TestClock)

# Expandora
set(expandoracommon_SRCS
    ../src/parser/Abbrev.cpp
    )
set(TestExpandoraCommon_SRCS testexpandoracommon.cpp)
add_executable(TestExpandoraCommon ${TestExpandoraCommon_SRCS} ${expandoracommon_SRCS})
add_dependencies(TestExpandoraCommon mm_test mm_global mm_map)
target_link_libraries(TestExpandoraCommon
        mm_map
        mm_test
        mm_global
        Qt6::Gui
        Qt6::Network
        Qt6::Test
        Qt6::Widgets
        coverage_config)
set_target_properties(
  TestExpandoraCommon PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestExpandoraCommon COMMAND TestExpandoraCommon)

# Parser
set(TestParser_SRCS testparser.cpp)
add_executable(TestParser ${TestParser_SRCS})
add_dependencies(TestParser mm_test mm_global mm_map)
target_link_libraries(TestParser
        mm_map
        mm_test
        mm_global
        Qt6::Gui
        Qt6::Network
        Qt6::Test
        Qt6::Widgets
        coverage_config)
set_target_properties(
  TestParser PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestParser COMMAND TestParser)

# Proxy
set(proxy_SRCS
    ../src/proxy/GmcpModule.cpp
    ../src/proxy/GmcpModule.h
    ../src/proxy/GmcpUtils.cpp
    ../src/proxy/GmcpUtils.h
    ../src/proxy/telnetfilter.cpp
    ../src/proxy/telnetfilter.h
     )
set(TestProxy_SRCS TestProxy.cpp)
add_executable(TestProxy ${TestProxy_SRCS} ${proxy_SRCS})
add_dependencies(TestProxy mm_test mm_global)
target_link_libraries(TestProxy mm_test mm_global Qt6::Test coverage_config)
set_target_properties(
  TestProxy PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestProxy COMMAND TestProxy)

# Frontend protocol
if(WITH_FRONTEND)
    set(frontend_SRCS
        ../src/frontend/FrontendLoginMemory.cpp
        ../src/frontend/FrontendLoginMemory.h
        ../src/frontend/FrontendMapIdentity.cpp
        ../src/frontend/FrontendMapIdentity.h
        ../src/frontend/FrontendMessagesAccount.cpp
        ../src/frontend/FrontendMessagesChar.cpp
        ../src/frontend/FrontendMessagesRoom.cpp
        ../src/frontend/FrontendMessagesSession.cpp
        ../src/frontend/FrontendMessagesTime.cpp
        ../src/frontend/FrontendMessagesXml.cpp
        ../src/frontend/FrontendMessages.h
        ../src/frontend/FrontendReplayCache.cpp
        ../src/frontend/FrontendReplayCache.h
        ../src/frontend/FrontendReplayPolicy.cpp
        ../src/frontend/FrontendReplayPolicy.h
        ../src/frontend/FrontendReplayState.cpp
        ../src/frontend/FrontendReplayState.h
        ../src/frontend/FrontendRenderPause.h
        ../src/frontend/ImportantLog.cpp
        ../src/frontend/ImportantLog.h
        ../src/frontend/LogRules.cpp
        ../src/frontend/LogRules.h
        ../src/frontend/FrontendSubscriptions.cpp
        ../src/frontend/FrontendSubscriptions.h
        ../src/proxy/GmcpModule.cpp
        ../src/proxy/GmcpModule.h
        ../src/proxy/GmcpUtils.cpp
        ../src/proxy/GmcpUtils.h
        )
    set(TestFrontend_SRCS TestFrontend.cpp)
    # The clock is there for MMapper.Time.State, which FrontendMessages builds from a MumeMoment.
    add_executable(TestFrontend ${TestFrontend_SRCS} ${frontend_SRCS} ${clock_SRCS})
    add_dependencies(TestFrontend mm_test mm_global mm_map)
    target_link_libraries(TestFrontend
            mm_parser_lines
            mm_map
            mm_test
            mm_global
            Qt6::Gui
            Qt6::Network
            Qt6::Test
            Qt6::Widgets
            coverage_config)
    set_target_properties(
      TestFrontend PROPERTIES
      CXX_STANDARD 20
      CXX_STANDARD_REQUIRED ON
      CXX_EXTENSIONS OFF
      COMPILE_FLAGS "${WARNING_FLAGS}"
    )
    # The frames TestFrontend::goldenFramesTest compares with what the builders make now.
    target_compile_definitions(TestFrontend PRIVATE
        MM_FRONTEND_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden/frontend")
    add_test(NAME TestFrontend COMMAND TestFrontend)

    # The vocabulary file mume3d copies must match the sources it is read from.
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME ProtocolVocab
                 COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../tools/protocol_vocab.py --check)
    endif()

    # The prioritised Log: its rules, its situation, and the tags the parser's readers give
    set(TestLogRules_SRCS
        TestLogRules.cpp
        TestLogRules.h
        )
    add_executable(TestLogRules ${TestLogRules_SRCS} ${frontend_SRCS} ${clock_SRCS})
    add_dependencies(TestLogRules mm_test mm_global mm_map)
    target_link_libraries(TestLogRules
            mm_parser_lines
            mm_map
            mm_test
            mm_global
            Qt6::Gui
            Qt6::Network
            Qt6::Test
            Qt6::Widgets
            coverage_config)
    set_target_properties(
      TestLogRules PROPERTIES
      CXX_STANDARD 20
      CXX_STANDARD_REQUIRED ON
      CXX_EXTENSIONS OFF
      COMPILE_FLAGS "${WARNING_FLAGS}"
    )
    target_compile_definitions(TestLogRules PRIVATE
        MMAPPER_LOG_RULES_JSON="${CMAKE_SOURCE_DIR}/src/resources/log/rules.json")
    add_test(NAME TestLogRules COMMAND TestLogRules)

    # Trade operations: the steps, the pager answers and the viewer, against a scripted MUME;
    # and the quiet command, with the parser's readers beside the runner
    set(TestCommandRunner_SRCS
        TestCommandRunner.cpp
        ../src/frontend/FrontendSubscriptions.cpp
        ../src/frontend/FrontendSubscriptions.h
        ../src/frontend/CommandRunner.cpp
        ../src/frontend/CommandRunner.h
        ../src/frontend/TradeMessages.cpp
        ../src/frontend/TradeMessages.h
        ../src/frontend/ViewerClaim.cpp
        ../src/frontend/ViewerClaim.h
        ../src/proxy/GmcpModule.cpp
        ../src/proxy/GmcpModule.h
        ../src/proxy/GmcpUtils.cpp
        ../src/proxy/GmcpUtils.h
        )
    add_executable(TestCommandRunner ${TestCommandRunner_SRCS})
    add_dependencies(TestCommandRunner mm_test mm_global)
    target_link_libraries(TestCommandRunner
            mm_parser_lines
            mm_test
            mm_global
            Qt6::Test
            coverage_config)
    set_target_properties(
      TestCommandRunner PROPERTIES
      CXX_STANDARD 20
      CXX_STANDARD_REQUIRED ON
      CXX_EXTENSIONS OFF
      COMPILE_FLAGS "${WARNING_FLAGS}"
    )
    add_test(NAME TestCommandRunner COMMAND TestCommandRunner)

    # The trade packages' JSON, from what mumetext's trade readers give
    set(TestTradeMessages_SRCS
        TestTradeMessages.cpp
        TestTradeMessages.h
        ../src/frontend/TradeMessages.cpp
        ../src/frontend/TradeMessages.h
        )
    add_executable(TestTradeMessages ${TestTradeMessages_SRCS})
    add_dependencies(TestTradeMessages mm_test mm_global)
    target_link_libraries(TestTradeMessages
            mm_parser_lines
            mm_test
            mm_global
            Qt6::Test
            coverage_config)
    set_target_properties(
      TestTradeMessages PROPERTIES
      CXX_STANDARD 20
      CXX_STANDARD_REQUIRED ON
      CXX_EXTENSIONS OFF
      COMPILE_FLAGS "${WARNING_FLAGS}"
    )
    add_test(NAME TestTradeMessages COMMAND TestTradeMessages)
endif()

# MapScroller is a plain, rendering-independent QObject (see
# ../src/display/MapScroller.h's file comment: deliberately has no
# dependency on MapCanvas/OpenGL), so it's linked directly into
# TestMainWindow below for mapScrollerScrollMath().
set(map_scroller_SRCS
    ../src/display/MapScroller.cpp
    ../src/display/MapScroller.h
)
# MainWindow
set(mainwindow_SRCS
    ../src/global/Version.h
    ../src/mainwindow/AudioVolumeSlider.cpp
    ../src/mainwindow/AudioVolumeSlider.h
    ../src/mainwindow/FindRoomTreeWidgetItem.cpp
    ../src/mainwindow/FindRoomTreeWidgetItem.h
    ../src/mainwindow/UpdateChecker.cpp
    ../src/mainwindow/UpdateChecker.h
    )
set(TestMainWindow_SRCS TestMainWindow.cpp)
add_executable(TestMainWindow ${TestMainWindow_SRCS} ${mainwindow_SRCS} ${map_scroller_SRCS})
add_dependencies(TestMainWindow mm_test mm_global mm_map)
target_link_libraries(TestMainWindow
        mm_map
        mm_test
        mm_global
        Qt6::Network
        Qt6::Test
        Qt6::Widgets
        Qt6::OpenGL
        coverage_config)
set_target_properties(
  TestMainWindow PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestMainWindow COMMAND TestMainWindow)

# Global
set(TestGlobal_SRCS TestGlobal.cpp)
add_executable(TestGlobal ${TestGlobal_SRCS})
add_dependencies(TestGlobal mm_global)
target_link_libraries(TestGlobal
        mm_global
        Qt6::Gui
        Qt6::Test
        Qt6::Widgets
        coverage_config)
set_target_properties(
  TestGlobal PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestGlobal COMMAND TestGlobal)

# Group
set(group_SRCS
        ../src/group/CGroupChar.cpp
        ../src/group/CGroupChar.h
        ../src/group/GroupModel.cpp
        ../src/group/GroupModel.h
        ../src/group/enums.cpp
        ../src/group/enums.h
        ../src/group/mmapper2character.cpp
        ../src/group/mmapper2character.h
)
set(TestGroup_SRCS ${group_SRCS} TestGroup.cpp)
add_executable(TestGroup ${TestGroup_SRCS})
add_dependencies(TestGroup mm_test mm_global mm_map)
target_link_libraries(TestGroup
        mm_map
        mm_test
        mm_global
        Qt6::Gui
        Qt6::Network
        Qt6::Test
        Qt6::Widgets
        coverage_config)
set_target_properties(
        TestGroup PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestGroup COMMAND TestGroup)

# Map
set(TestMap_SRCS
        TestMap.cpp
)
add_executable(TestMap ${TestMap_SRCS})
add_dependencies(TestMap mm_test mm_global mm_map)
target_link_libraries(TestMap
        mm_map
        mm_test
        mm_global
        Qt6::Gui
        Qt6::Network
        Qt6::Test
        Qt6::Widgets
        coverage_config)
set_target_properties(
        TestMap PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestMap COMMAND TestMap)

# Map storage: the XML export, its room fingerprints, and reading it back
set(map_storage_SRCS
        ../src/mainwindow/UpdateChecker.cpp
        ../src/mainwindow/UpdateChecker.h
        ../src/mapfrontend/MapHistory.cpp
        ../src/mapfrontend/MapHistory.h
        ../src/mapfrontend/mapfrontend.cpp
        ../src/mapfrontend/mapfrontend.h
        ../src/mapstorage/MapDestination.cpp
        ../src/mapstorage/MapDestination.h
        ../src/mapstorage/MapSource.cpp
        ../src/mapstorage/MapSource.h
        ../src/mapstorage/RawMapData.cpp
        ../src/mapstorage/RawMapData.h
        ../src/mapstorage/XmlMapStorage.cpp
        ../src/mapstorage/XmlMapStorage.h
        ../src/mapstorage/abstractmapstorage.cpp
        ../src/mapstorage/abstractmapstorage.h
        ../src/mapstorage/filesaver.cpp
        ../src/mapstorage/filesaver.h
)
set(TestMapStorage_SRCS TestMapStorage.cpp TestMapStorage.h)
add_executable(TestMapStorage ${TestMapStorage_SRCS} ${map_storage_SRCS})
add_dependencies(TestMapStorage mm_test mm_global mm_map)
target_link_libraries(TestMapStorage
        mm_map
        mm_test
        mm_global
        Qt6::Gui
        Qt6::Network
        Qt6::Test
        Qt6::Widgets
        coverage_config)
set_target_properties(
        TestMapStorage PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
if(MMAPPER_IS_DEBUG AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # AbstractMapStorage::saveData() saves from a MapData, and the sanitizer's vptr check wants
    # MapData's type information for it, which would bring in the whole display. The test never
    # saves from a MapData.
    target_compile_options(TestMapStorage PRIVATE -fno-sanitize=vptr)
endif()
# The rooms of mume3d's tests/fixtures/room_keys.json, copied here (fingerprintFixtureTest).
target_compile_definitions(TestMapStorage PRIVATE
        MM_ROOM_KEYS_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/golden/room_keys.json")
add_test(NAME TestMapStorage COMMAND TestMapStorage)

# Adventure
set(adventure_SRCS
        ../src/adventure/AdventureLogModel.cpp
        ../src/adventure/AdventureLogModel.h
        ../src/adventure/adventuresession.cpp
        ../src/adventure/adventuresession.h
        ../src/adventure/adventuretracker.cpp
        ../src/adventure/adventuretracker.h
        ../src/adventure/lineparsers.cpp
        ../src/adventure/lineparsers.h
        )
set(TestAdventure_SRCS testadventure.cpp testadventure.h)
add_executable(TestAdventure ${TestAdventure_SRCS} ${adventure_SRCS})
add_dependencies(TestAdventure mm_test mm_global)
target_link_libraries(TestAdventure mm_test mm_global Qt6::Widgets Qt6::Network Qt6::Test coverage_config)
set_target_properties(
        TestAdventure PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestAdventure COMMAND TestAdventure)

# AutoLogger
set(autologger_test
        ../src/logger/LogCleanup.cpp
        ../src/logger/LogCleanup.h
)
set(TestAutoLogger TestAutoLogger.cpp TestAutoLogger.h)
add_executable(TestAutoLogger ${autologger_test} ${TestAutoLogger})
add_dependencies(TestAutoLogger mm_global)
target_link_libraries(TestAutoLogger mm_global Qt6::Test coverage_config)
set_target_properties(
        TestAutoLogger PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestAutoLogger COMMAND TestAutoLogger)

# Timer
set(timer_test
        ../src/timers/CTimers.cpp
        ../src/timers/CTimers.h
        ../src/timers/TimerModel.cpp
        ../src/timers/TimerModel.h
)
set(TestTimer TestCTimers.cpp)
add_executable(TestTimer ${timer_test} ${TestTimer})
add_dependencies(TestTimer mm_global)
target_link_libraries(TestTimer mm_global Qt6::Test coverage_config)
set_target_properties(
        TestTimer PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestTimer COMMAND TestTimer)

# Remote edit draft store
set(remote_edit_draft_store
        ../src/mpi/RemoteEditDraftStore.cpp
        ../src/mpi/RemoteEditDraftStore.h
)
set(TestRemoteEditDraftStore TestRemoteEditDraftStore.cpp)
add_executable(TestRemoteEditDraftStore ${remote_edit_draft_store} ${TestRemoteEditDraftStore})
add_dependencies(TestRemoteEditDraftStore mm_global)
target_link_libraries(TestRemoteEditDraftStore mm_global Qt6::Test coverage_config)
set_target_properties(
        TestRemoteEditDraftStore PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestRemoteEditDraftStore COMMAND TestRemoteEditDraftStore)

# Room panel mob
set(room_mob
        ../src/roompanel/RoomMob.h
        ../src/roompanel/RoomMob.cpp
)
set(RoomMob roompanel/TestRoomMob.cpp)
add_executable(TestRoomMob ${room_mob} ${RoomMob})
add_dependencies(TestRoomMob mm_global)
target_link_libraries(TestRoomMob mm_global Qt6::Test Qt6::Gui Qt6::Widgets coverage_config)
set_target_properties(
        TestRoomMob PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestRoomMob COMMAND TestRoomMob)


# Room panel mobs
set(room_mobs
        ../src/roompanel/RoomMobs.h
        ../src/roompanel/RoomMobs.cpp
        ../src/roompanel/RoomMob.h
        ../src/roompanel/RoomMob.cpp
)
set(RoomMobs roompanel/TestRoomMobs.cpp)
add_executable(TestRoomMobs ${room_mobs} ${RoomMobs})
add_dependencies(TestRoomMobs mm_global)
target_link_libraries(TestRoomMobs mm_global Qt6::Test Qt6::Gui Qt6::Widgets coverage_config)
set_target_properties(
        TestRoomMobs PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestRoomMobs COMMAND TestRoomMobs)

# Room panel manager
set(room_manager
        ../src/roompanel/RoomMobs.h
        ../src/roompanel/RoomMobs.cpp
        ../src/roompanel/RoomMob.h
        ../src/roompanel/RoomMob.cpp
        ../src/roompanel/RoomManager.cpp
        ../src/roompanel/RoomManager.h
        ../src/roompanel/RoomModel.cpp
        ../src/roompanel/RoomModel.h
)
set(RoomManager roompanel/TestRoomManager.cpp)
add_executable(TestRoomManager ${room_manager} ${RoomManager})
add_dependencies(TestRoomManager mm_test mm_global)
target_link_libraries(TestRoomManager mm_test mm_global Qt6::Test Qt6::Gui Qt6::Widgets coverage_config)
set_target_properties(
        TestRoomManager PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestRoomManager COMMAND TestRoomManager)

# HotkeyManager
set(hotkey_manager_SRCS
        ../src/client/Hotkey.cpp
        ../src/client/Hotkey.h
        ../src/client/HotkeyManager.cpp
        ../src/client/HotkeyManager.h
)
set(TestHotkeyManager_SRCS TestHotkeyManager.cpp TestHotkeyManager.h)
add_executable(TestHotkeyManager ${TestHotkeyManager_SRCS} ${hotkey_manager_SRCS})
add_dependencies(TestHotkeyManager mm_test mm_global mm_map)
target_link_libraries(TestHotkeyManager mm_map mm_test mm_global Qt6::Test Qt6::Network coverage_config)
set_target_properties(
        TestHotkeyManager PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestHotkeyManager COMMAND TestHotkeyManager)

# Media
set(description_panel_SRCS
        ../src/media/StackBlur.cpp
        ../src/media/StackBlur.h
)
set(TestMedia_SRCS TestMedia.cpp TestMedia.h)
add_executable(TestMedia ${TestMedia_SRCS} ${description_panel_SRCS})
add_dependencies(TestMedia mm_test mm_global)
target_link_libraries(TestMedia mm_test mm_global Qt6::Gui Qt6::Test coverage_config)
set_target_properties(
        TestMedia PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestMedia COMMAND TestMedia)

# Client
set(TestClient_SRCS
    TestClient.cpp
    TestClient.h
    ../src/client/InputHistory.cpp
    ../src/client/InputHistory.h
    ../src/mpi/MumeEditOptions.h
    ../src/mpi/MumeEditOptionsJson.cpp
    ../src/mpi/MumeEditOptionsJson.h
    ../src/proxy/GmcpMessage.cpp
    ../src/proxy/GmcpMessage.h
    ../src/mpi/RemoteEditDocumentOps.cpp
    ../src/mpi/RemoteEditDocumentOps.h
)
add_executable(TestClient ${TestClient_SRCS})
add_dependencies(TestClient mm_test mm_global)
target_link_libraries(TestClient mm_test mm_global Qt6::Gui Qt6::Test coverage_config)
set_target_properties(
        TestClient PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        COMPILE_FLAGS "${WARNING_FLAGS}"
)
add_test(NAME TestClient COMMAND TestClient)

# No absolute /home/<user> paths in committed sources and tests (ARCH.19).
add_test(NAME NoAbsoluteHomePaths
    COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/.. -P ${CMAKE_CURRENT_SOURCE_DIR}/check_no_home_paths.cmake)
