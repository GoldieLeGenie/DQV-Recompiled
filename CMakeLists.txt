cmake_minimum_required(VERSION 3.24)
project(DQV_PC VERSION 1.0.0 LANGUAGES C CXX RC)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The original game resources contain 32-bit pointers: configure a Win32 build (cmake --preset windows-game).")
endif()
if(MSVC)
    # Native C ABI adapters can report errors with C++ exceptions.
    string(REPLACE "/EHsc" "/EHs" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
    # File names in messages (SDL's assertions) without the builder's folders.
    cmake_path(NATIVE_PATH CMAKE_SOURCE_DIR source_folder)
    add_compile_options("/d1trimfile:${source_folder}\\")
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.16/SDL3-3.4.16.tar.gz
    URL_HASH SHA256=7322236cd12090c3eb40b9728be4d49c76f66ad17d04369584d4ecad5cf77c68
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(SDL3)

# Ogg Vorbis decoder (public domain) for the smartphone version's music.
set(DQV_STB_VORBIS "${CMAKE_BINARY_DIR}/_deps/stb/stb_vorbis.c")
if(NOT EXISTS "${DQV_STB_VORBIS}")
    file(DOWNLOAD https://raw.githubusercontent.com/nothings/stb/2c980bb59875b0d32144a71867fbdebb2f77cd20/stb_vorbis.c
        "${DQV_STB_VORBIS}"
        EXPECTED_HASH SHA256=4c7cb2ff1f7011e9d67950446b7eb9ca044f2e464d76bfbb0b84dd2e23e65636)
endif()
add_library(dqv_vorbis STATIC native/VorbisDecoder.c)
target_include_directories(dqv_vorbis PRIVATE "${CMAKE_BINARY_DIR}/_deps/stb")
if(MSVC)
    target_compile_options(dqv_vorbis PRIVATE /W0)
endif()

# PC platform: memory, math, video, 3D, display, sound mixing, files, settings.
add_library(dqv_core STATIC
    game/src/main/dss/RandomGenerator.cpp
    game/src/main/dss/Utf8Iterator.cpp
    game/src/main/data/DataObject.cpp
    game/src/main/dss/Pad.cpp
    game/src/main/global/GlobalSystem.cpp
    game/src/main/dss/DssFix.cpp
    game/src/main/dss/DssVector.cpp
    native/Entropy.cpp
    native/FixedMath.cpp
    native/NitroMath.cpp
    native/NitroMemory.cpp
    native/NitroAlgorithms.cpp
    game/libs/NitroSDK/src/os/os_printf.c
    native/NitroOs.cpp
    native/GxGeometry.cpp
    native/GxTextures.cpp
    native/GxRasterizer.cpp
    native/NitroVideo.cpp
    native/Display.cpp
    native/HdPictures.cpp
    game/libs/NitroSDK/src/gx/gx.c
    game/libs/NitroSDK/src/gx/gx_vramcnt.c
    game/libs/NitroSDK/src/gx/gx_bgcnt.c
    game/libs/NitroSDK/src/gx/gx_load2d.c
    game/libs/NitroSDK/src/gx/gx_load3d.c
    game/libs/NitroSDK/src/gx/g2.c
    native/NitroGeometry.cpp
    game/libs/NitroSDK/src/gx/g3_util.c
    native/SaveStore.cpp
    native/SoundWave.cpp
    native/SoundMixer.cpp
    game/libs/NitroSDK/src/fx/fx_atan.c
    game/libs/NitroSDK/src/fx/fx.c
    game/libs/NitroSDK/src/fx/fx_trig.c
    game/libs/NitroSDK/src/std/std_sprintf.c
    game/libs/NitroSDK/src/math/math_md5.c
    native/NitroTouch.cpp
    game/libs/NitroSDK/src/fx/fx_mtx22.c
    game/libs/NitroSDK/src/fx/fx_mtx33.c
    game/libs/NitroSDK/src/fx/fx_mtx43.c
    game/libs/NitroSDK/src/fx/fx_mtx44.c
    game/libs/NitroSDK/src/fx/fx_vec.c
    game/libs/NitroSDK/src/std/std_string.c
    native/Assets.cpp
    native/AssetPack.cpp
    native/GameInstall.cpp
    native/Archive.cpp
    native/Compression.cpp
    native/GameServices.cpp
    native/Input.cpp
    native/Texture.cpp
    native/DualScreen.cpp
    native/Achievements.cpp
    native/AchievementList.cpp
    native/Settings.cpp
    native/SettingsFile.cpp
    native/SettingsText.cpp
    native/MobileSound.cpp
    native/Profile.cpp)
target_include_directories(dqv_core PUBLIC native native/compat game/include game/libs/NitroSDK/include game/libs/NitroSystem/include)
target_compile_definitions(dqv_core PUBLIC DQV_NATIVE=1)
target_link_libraries(dqv_core PUBLIC dqv_vorbis)
add_library(dqv_audio STATIC native/AudioOutput.cpp)
target_link_libraries(dqv_audio PUBLIC dqv_core SDL3::SDL3)

# Packs the game resources into the executable (dist\DragonQuestV.exe).
add_executable(dqv_pack native/PackMain.cpp)
target_link_libraries(dqv_pack PRIVATE dqv_core)

# The original game (decompiled sources), each DS overlay in its own sections.
include(cmake/NativeOverlays.cmake)
file(GLOB_RECURSE DQV_GAME_SOURCES CONFIGURE_DEPENDS "game/src/*.cpp")
list(FILTER DQV_GAME_SOURCES EXCLUDE REGEX "/ModulePadding_[^/]+\\.cpp$")
list(FILTER DQV_GAME_SOURCES EXCLUDE REGEX "/main/main\\.cpp$")
list(FILTER DQV_GAME_SOURCES EXCLUDE REGEX "/dss/(RandomGenerator|Utf8Iterator|Pad|DssFix|DssVector|DssCore|MainHeap)\\.cpp$")
list(FILTER DQV_GAME_SOURCES EXCLUDE REGEX "/(DataObject|GlobalSystem)\\.cpp$")
add_library(dqv_game STATIC EXCLUDE_FROM_ALL ${DQV_GAME_SOURCES})
target_link_libraries(dqv_game PUBLIC dqv_core)
add_library(dqv_platform STATIC native/NitroFilesystem.cpp native/NitroBackup.cpp native/NitroPower.cpp
    native/NitroThreads.cpp native/NitroOverlays.cpp native/NitroIdentity.cpp native/NitroWireless.cpp game/libs/NitroSDK/src/os/os_message.c
    game/libs/NitroSDK/src/wm/wm_gameinfo.c)
target_link_libraries(dqv_platform PUBLIC dqv_core)
add_library(dqv_sound STATIC native/NitroSound.cpp native/SoundVoices.cpp native/SoundSequence.cpp
    native/SequenceInterpreter.cpp
    game/libs/NitroSDK/src/snd/snd_main.c
    game/libs/NitroSDK/src/snd/snd_interface.c
    game/libs/NitroSDK/src/snd/snd_command.c
    game/libs/NitroSDK/src/snd/snd_alarm.c
    game/libs/NitroSDK/src/snd/snd_work.c
    game/libs/NitroSDK/src/snd/snd_bank.c
    game/libs/NitroSDK/src/snd/snd_util.c)
target_link_libraries(dqv_sound PUBLIC dqv_platform)
file(GLOB_RECURSE DQV_NNS_SOURCES CONFIGURE_DEPENDS "game/libs/NitroSystem/src/*.c")
add_library(dqv_nitro_system STATIC EXCLUDE_FROM_ALL ${DQV_NNS_SOURCES})
target_link_libraries(dqv_nitro_system PUBLIC dqv_core)

# The game: a window without console; output and crash reports go to a
# journal beside the save.
add_executable(DragonQuestV WIN32 native/GameBoot.cpp native/FrameScript.cpp native/SceneScript.cpp native/GameWindow.cpp
    native/GpuRenderer.cpp native/GpuGeometry.cpp native/GpuTextures.cpp native/GlLoader.cpp
    native/TextCanvas.cpp native/InputBindings.cpp native/FramePresenter.cpp native/FrameInterpolation.cpp native/DssRuntime.cpp
    native/CrashHandler.cpp native/TestHarness.cpp native/FunctionTrace.cpp native/DragonQuestV.rc)
target_link_libraries(DragonQuestV PRIVATE dqv_game dqv_nitro_system dqv_sound dqv_audio)
set(overlay_ids "")
foreach(id RANGE 0 43)
    if(id LESS 10)
        set(directory "ov00${id}")
    else()
        set(directory "ov0${id}")
    endif()
    file(GLOB_RECURSE overlay_sources CONFIGURE_DEPENDS "game/src/${directory}/*.cpp")
    dqv_overlay_source(${id} dqv_game ${overlay_sources})
    list(APPEND overlay_ids ${id})
endforeach()
set(main_sources ${DQV_GAME_SOURCES})
list(FILTER main_sources INCLUDE REGEX "/game/src/main/")
dqv_overlay_source(44 dqv_game ${main_sources})
dqv_overlay_registry(DragonQuestV gameOverlayImages ${overlay_ids} 44)
# Every module initializer must survive archive extraction even when no
# currently linked scene refers to an individual global object by name.
# The DS keeps read-only data in RAM and the game writes to some of it
# (battle effect parameters, for one): constant data stays writable.
target_link_options(DragonQuestV PRIVATE "/WHOLEARCHIVE:$<TARGET_FILE:dqv_game>" /SECTION:.rdata,RW
    /ENTRY:mainCRTStartup /DEBUG:FULL /INCREMENTAL:NO
    # The shared executable names its symbol file without the builder's folders.
    /PDBALTPATH:%_PDB%)

if(MSVC)
    target_compile_options(dqv_core PRIVATE /utf-8 /W4 /wd4068)
    # The decompiled sources are written for the DS compiler (Metrowerks): string
    # literals convert to char*, and stdarg.h comes with its prefix file.
    target_compile_options(dqv_game PRIVATE /utf-8 /wd4068 /Gy /MP8 /Zc:strictStrings- /FIstdarg.h)
    target_compile_options(dqv_nitro_system PRIVATE /utf-8 /wd4068 /Gy /Gw /MP8)
    target_compile_options(DragonQuestV PRIVATE /utf-8)
endif()
# A trace build (for naming the decompiled functions): every game function records when
# it first runs (native/FunctionTrace.cpp writes saves/trace.txt).
option(DQV_TRACE "Record which game functions run, and when" OFF)
if(DQV_TRACE)
    target_compile_options(dqv_game PRIVATE /Gh)
    target_compile_definitions(DragonQuestV PRIVATE DQV_TRACE)
    target_link_libraries(DragonQuestV PRIVATE dbghelp)
endif()

# The icon resource is rebuilt when the icon changes.
set_source_files_properties(native/DragonQuestV.rc PROPERTIES OBJECT_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/icon/DragonQuestV.ico)

# The installer embeds only the unpacked engine. Regenerate the resource after every relink.
set(setup_rc "${CMAKE_CURRENT_BINARY_DIR}/setup-$<CONFIG>.rc")
add_custom_command(OUTPUT "${setup_rc}"
    COMMAND ${CMAKE_COMMAND} "-DENGINE=$<TARGET_FILE:DragonQuestV>" "-DOUTPUT=${setup_rc}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/SetupResource.cmake"
    DEPENDS DragonQuestV cmake/SetupResource.cmake VERBATIM)
add_executable(DQV-PC-Setup WIN32 native/Setup.cpp native/SetupUI.cpp native/SetupView.cpp
    native/Setup.rc native/DragonQuestV.rc "${setup_rc}")
target_compile_definitions(DQV-PC-Setup PRIVATE UNICODE _UNICODE NOMINMAX)
target_compile_options(DQV-PC-Setup PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/utf-8>)
target_link_libraries(DQV-PC-Setup PRIVATE dqv_core comctl32 comdlg32 shell32 ole32 uuid)
