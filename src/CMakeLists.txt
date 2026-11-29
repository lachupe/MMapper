set(mmapper_SRCS
    main.cpp
    clock/ClockStrings.cpp
    clock/ClockStrings.h
    clock/mumeclock.cpp
    clock/mumeclock.h
    clock/mumemoment.cpp
    clock/mumemoment.h
    configuration/PasswordConfig.cpp
    configuration/PasswordConfig.h
    configuration/configuration.cpp
    configuration/configuration.h
    global/AnsiOstream.cpp
    global/AnsiOstream.h
    global/AnsiTextUtils.cpp
    global/AnsiTextUtils.h
    global/Array.h
    global/Badge.cpp
    global/Badge.h
    global/CaseUtils.cpp
    global/CaseUtils.h
    global/CharUtils.cpp
    global/CharUtils.h
    global/Charset-Utf16.cpp
    global/Charset-Utf8.cpp
    global/Charset.cpp
    global/Charset.h
    global/Color.cpp
    global/Color.h
    global/ConfigConsts-Computed.h
    global/ConfigConsts.h
    global/ConfigEnums.h
    global/Consts.cpp
    global/Consts.h
    global/EnumIndexedArray.cpp
    global/EnumIndexedArray.h
    global/Flags.cpp
    global/Flags.h
    global/HideQDebug.cpp
    global/HideQDebug.h
    global/JsonArray.h
    global/JsonDoc.h
    global/JsonObj.cpp
    global/JsonObj.h
    global/JsonValue.cpp
    global/JsonValue.h
    global/LineUtils.cpp
    global/LineUtils.h
    global/MakeQPointer.h
    global/NullPointerException.cpp
    global/NullPointerException.h
    global/PrintUtils.cpp
    global/PrintUtils.h
    global/RAII.cpp
    global/RAII.h
    global/RuleOf5.h
    global/SendToUser.cpp
    global/SendToUser.h
    global/Signal2.h
    global/StringView.cpp
    global/StringView.h
    global/TabUtils.cpp
    global/TabUtils.h
    global/TaggedInt.h
    global/TaggedString.cpp
    global/TaggedString.h
    global/TextBuffer.cpp
    global/TextBuffer.h
    global/TextUtils.cpp
    global/TextUtils.h
    global/Version.h
    global/View.cpp
    global/View.h
    global/WeakHandle.cpp
    global/WeakHandle.h
    global/WinSock.cpp
    global/WinSock.h
    global/bits.h
    global/concepts.cpp
    global/concepts.h
    global/emojis.cpp
    global/emojis.h
    global/entities.cpp
    global/entities.h
    global/enums.h
    global/hash.h
    global/io.cpp
    global/io.h
    global/logging.cpp
    global/logging.h
    global/macros.h
    global/mm_source_location.h
    global/parserutils.cpp
    global/parserutils.h
    global/progresscounter.cpp
    global/progresscounter.h
    global/string_view_utils.cpp
    global/string_view_utils.h
    global/tests.cpp
    global/tests.h
    global/thread_utils.cpp
    global/thread_utils.h
    global/utils.cpp
    global/utils.h
    map/CommandId.cpp
    map/CommandId.h
    map/ExitDirection.cpp
    map/ExitDirection.h
    map/PromptFlags.cpp
    map/PromptFlags.h
    map/mmapper2room.cpp
    map/mmapper2room.h
    map/roomid.cpp
    map/roomid.h
    map/sanitizer.cpp
    map/sanitizer.h
    mpi/RemoteSessionId.h
    mpi/mpifilter.cpp
    mpi/mpifilter.h
    observer/gameobserver.cpp
    observer/gameobserver.h
    parser/Abbrev.cpp
    parser/Abbrev.h
    parser/AbstractParser-Actions.cpp
    parser/AbstractParser-Commands.cpp
    parser/AbstractParser-Commands.h
    parser/AbstractParser-Utils.cpp
    parser/AbstractParser-Utils.h
    parser/AccountLines.cpp
    parser/AccountLines.h
    parser/Action.cpp
    parser/Action.h
    parser/CharAffects.cpp
    parser/CharAffects.h
    parser/CharConsider.cpp
    parser/CharConsider.h
    parser/CharFollowers.cpp
    parser/CharFollowers.h
    parser/CharLines.cpp
    parser/CharLines.h
    parser/CharNeeds.cpp
    parser/CharNeeds.h
    parser/CharRefused.cpp
    parser/CharRefused.h
    parser/ChunkFrame.cpp
    parser/ChunkFrame.h
    parser/CombatLines.cpp
    parser/CombatLines.h
    parser/CommGroup.cpp
    parser/CommGroup.h
    parser/CommandQueue.cpp
    parser/CommandQueue.h
    parser/ContainerLines.cpp
    parser/ContainerLines.h
    parser/DoorAction.cpp
    parser/DoorAction.h
    parser/ExitLooks.cpp
    parser/ExitLooks.h
    parser/GameStateLines.cpp
    parser/GameStateLines.h
    parser/ItemLines.cpp
    parser/ItemLines.h
    parser/LineFlags.h
    parser/LineReader.cpp
    parser/LineReader.h
    parser/LineTags.cpp
    parser/LineTags.h
    parser/LineText.cpp
    parser/LineText.h
    parser/LoginLines.cpp
    parser/LoginLines.h
    parser/QuietCapture.cpp
    parser/QuietCapture.h
    parser/RoomContents.cpp
    parser/RoomContents.h
    parser/RoomDoors.cpp
    parser/RoomDoors.h
    parser/RoomPosition.h
    parser/RoomSocial.cpp
    parser/RoomSocial.h
    parser/SendToUserSourceEnum.h
    parser/TradeLines.cpp
    parser/TradeLines.h
    parser/WeatherLines.cpp
    parser/WeatherLines.h
    parser/XmlElement.cpp
    parser/XmlElement.h
    parser/XmlElementTracker.cpp
    parser/XmlElementTracker.h
    parser/abstractparser.cpp
    parser/abstractparser.h
    parser/mumexmlparser-gmcp.cpp
    parser/mumexmlparser.cpp
    parser/mumexmlparser.h
    proxy/AbstractSocket.h
    proxy/AbstractTelnet.cpp
    proxy/AbstractTelnet.h
    proxy/GmcpMessage.cpp
    proxy/GmcpMessage.h
    proxy/GmcpModule.cpp
    proxy/GmcpModule.h
    proxy/GmcpUtils.cpp
    proxy/GmcpUtils.h
    proxy/MudTelnet.cpp
    proxy/MudTelnet.h
    proxy/PromptNewlines.h
    proxy/ProxyParserApi.cpp
    proxy/ProxyParserApi.h
    proxy/TaggedBytes.h
    proxy/TcpSocket.cpp
    proxy/TcpSocket.h
    proxy/TextCodec.cpp
    proxy/TextCodec.h
    proxy/UserTelnet.cpp
    proxy/UserTelnet.h
    proxy/VirtualSocket.cpp
    proxy/VirtualSocket.h
    proxy/connectionlistener.cpp
    proxy/connectionlistener.h
    proxy/mumesocket.cpp
    proxy/mumesocket.h
    proxy/proxy.cpp
    proxy/proxy.h
    proxy/telnetfilter.cpp
    proxy/telnetfilter.h
)

if(WITH_FRONTEND)
    list(APPEND mmapper_SRCS
        frontend/CommandRunner.cpp
        frontend/CommandRunner.h
        frontend/FrontendJson.h
        frontend/FrontendLoginMemory.cpp
        frontend/FrontendLoginMemory.h
        frontend/FrontendMessages.h
        frontend/FrontendMessagesAccount.cpp
        frontend/FrontendMessagesChar.cpp
        frontend/FrontendMessagesRoom.cpp
        frontend/FrontendMessagesSession.cpp
        frontend/FrontendMessagesTime.cpp
        frontend/FrontendMessagesXml.cpp
        frontend/FrontendPublishers.cpp
        frontend/FrontendReplayCache.cpp
        frontend/FrontendReplayCache.h
        frontend/FrontendReplayPolicy.cpp
        frontend/FrontendReplayPolicy.h
        frontend/FrontendReplayState.cpp
        frontend/FrontendReplayState.h
        frontend/FrontendServer.cpp
        frontend/FrontendServer.h
        frontend/FrontendSession.cpp
        frontend/FrontendSession.h
        frontend/FrontendSubscriptions.cpp
        frontend/FrontendSubscriptions.h
        frontend/ImportantLog.cpp
        frontend/ImportantLog.h
        frontend/LogRules.cpp
        frontend/LogRules.h
        frontend/TradeMessages.cpp
        frontend/TradeMessages.h
        frontend/ViewerClaim.cpp
        frontend/ViewerClaim.h
    )
endif()

qt_add_resources(mmapper_QRC resources/core.qrc)

configure_file(global/Version.cpp.in ${CMAKE_CURRENT_BINARY_DIR}/Version.cpp)
list(APPEND mmapper_SRCS "${CMAKE_CURRENT_BINARY_DIR}/Version.cpp")

if(MMAPPER_IS_DEBUG)
    if(NOT DEFINED CHECK_ODR)
        set(CHECK_ODR YES)
    endif()
endif()

if(CHECK_ODR)
    message(STATUS "Will check headers for ODR violations (slow)")
    # ODR Violation Check
    file(GLOB_RECURSE mmapper_HDRS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *.h)
    list(SORT mmapper_HDRS)
    if(NOT WITH_FRONTEND)
        list(FILTER mmapper_HDRS EXCLUDE REGEX "^frontend/")
    endif()
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/odr.cpp "// This generated file exists to help detect ODR violations.\n"
        "// It will catch duplicate class names in header files,\n"
        "// but it will NOT catch duplicate names in source files.\n\n")
    foreach(header_path ${mmapper_HDRS})
        file(APPEND ${CMAKE_CURRENT_BINARY_DIR}/odr.cpp "#include \"${header_path}\"\n")
    endforeach()
    list(APPEND mmapper_SRCS "${CMAKE_CURRENT_BINARY_DIR}/odr.cpp")
endif()

# The value types and helpers the tests link against: global/ and the few map/ enums left.
set(mmapper_map_SRCS ${mmapper_SRCS})
set(mmapper_global_SRCS ${mmapper_SRCS})
list(FILTER mmapper_map_SRCS INCLUDE REGEX "^map/")
list(FILTER mmapper_global_SRCS INCLUDE REGEX "^global/")
list(FILTER mmapper_SRCS EXCLUDE REGEX "^map/")
list(FILTER mmapper_SRCS EXCLUDE REGEX "^global/")

add_library(mm_global STATIC ${mmapper_global_SRCS})
add_library(mm_map STATIC ${mmapper_map_SRCS})

add_executable(mmapper-core ${mmapper_SRCS} ${mmapper_QRC})

set(mm_libs mm_map mm_global)

target_link_libraries(mmapper-core PUBLIC
    Qt6::Core
    Qt6::Network
    # note: link order matters on some platforms. include ${mm_libs} twice if you have a link failure.
    ${mm_libs}
    ${CMAKE_THREAD_LIBS_INIT}
    coverage_config
)

foreach(target mmapper-core mm_global mm_map)
    set_target_properties(
      ${target} PROPERTIES
      CXX_STANDARD 20
      CXX_STANDARD_REQUIRED ON
      CXX_EXTENSIONS OFF
      COMPILE_FLAGS "${WARNING_FLAGS}"
    )
    target_include_directories(${target} SYSTEM PUBLIC ${GLM_INCLUDE_DIR} ${IMMER_INCLUDE_DIR})
    if(NOT GLM_FOUND)
        add_dependencies(${target} glm)
    endif()
    if(NOT IMMER_FOUND)
        add_dependencies(${target} immer)
    endif()
endforeach()
set_target_properties(mmapper-core PROPERTIES
  INSTALL_RPATH "${QTKEYCHAIN_LIBRARY_DIR}"
  BUILD_WITH_INSTALL_RPATH ON
)
target_link_libraries(mm_global PUBLIC Qt6::Core coverage_config)
target_link_libraries(mm_map PUBLIC mm_global Qt6::Core coverage_config)
add_dependencies(mmapper-core mm_global mm_map)
add_dependencies(mm_map mm_global)

if(WIN32)
    target_link_libraries(mmapper-core PRIVATE ws2_32)
endif()

if(WITH_ZLIB)
    target_include_directories(mmapper-core SYSTEM PUBLIC ${ZLIB_INCLUDE_DIRS})
    target_link_libraries(mmapper-core PUBLIC ${ZLIB_LIBRARIES})
    if(NOT ZLIB_FOUND)
        add_dependencies(mmapper-core zlib)
    endif()
endif()

if(WITH_OPENSSL)
    target_include_directories(mmapper-core SYSTEM PUBLIC ${OPENSSL_INCLUDE_DIR})
    target_link_libraries(mmapper-core PUBLIC ${OPENSSL_LIBRARIES})
    if(NOT OPENSSL_FOUND)
        add_dependencies(mmapper-core openssl)
    endif()
endif()

if(WITH_WEBSOCKET OR WITH_FRONTEND)
    target_link_libraries(mmapper-core PUBLIC Qt6::WebSockets)
endif()

if(WITH_QTKEYCHAIN)
    target_include_directories(mmapper-core SYSTEM PUBLIC ${QTKEYCHAIN_INCLUDE_DIR})
    target_link_libraries(mmapper-core PUBLIC ${QTKEYCHAIN_LIBRARY})
    if(NOT QTKEYCHAIN_FOUND)
        add_dependencies(mmapper-core qtkeychain)
    endif()
endif()

if(USE_TIDY)
    find_program(
        CLANG_TIDY_EXE
        NAMES clang-tidy clang-tidy-6.0
        DOC "Path to clang-tidy executable"
        PATHS /usr/local/opt/llvm/bin
        )
    if(NOT CLANG_TIDY_EXE)
        message(FATAL_ERROR "clang-tidy not found: use `-DUSE_TIDY=OFF` to disable")
    else()
        message(STATUS "clang-tidy found: ${CLANG_TIDY_EXE}")
        set_target_properties(mmapper-core PROPERTIES CXX_CLANG_TIDY "${CLANG_TIDY_EXE}")
    endif()
endif()

if(USE_IWYU)
    find_program(IWYU_EXE
        NAMES include-what-you-use iwyu
        DOC "Path to iwyu executable"
        )
    if(NOT IWYU_EXE)
        message(FATAL_ERROR "Could not find IWYU: use `-DUSE_IWYU=OFF` to disable")
    else()
        message(STATUS "Found IWYU: ${IWYU_EXE}")
        set(IWYU_MAP_FILE "${PROJECT_SOURCE_DIR}/iwyu-mapping.imp")
        set_target_properties(mmapper-core PROPERTIES
            CXX_INCLUDE_WHAT_YOU_USE "${IWYU_EXE};-Xiwyu;--mapping_file=${IWYU_MAP_FILE}")
    endif()
endif()

install(TARGETS mmapper-core RUNTIME DESTINATION bin)
