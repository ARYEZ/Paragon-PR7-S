# Third-party dependencies, pinned to exact versions so every machine and CI
# runner builds against identical code. (The same JUCE as the rest of the PR7 family.)

include(FetchContent)

# JUCE: audio application framework (AGPLv3 for open-source projects).
# (0.76.1) Patched after fetching: cmake/PatchJuce.cmake (DRAW WITHOUT THE GRAPHICS CARD: no Direct2D at all).
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.4
    GIT_SHALLOW    TRUE
    UPDATE_DISCONNECTED TRUE
    PATCH_COMMAND  ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_LIST_DIR}/PatchJuce.cmake)

FetchContent_MakeAvailable(juce)

# Signalsmith Stretch: time-stretching and pitch-shifting (MIT licence; it fetches its own
# signalsmith-linear 0.6.4, also MIT). 0.23.0, the owner's choice: the MediaBay's previews
# stretched to the song's tempo and transposed.
FetchContent_Declare(signalsmith-stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG        1.4.0
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(signalsmith-stretch)

# Rubber Band Library: time-stretching (GPL v2 or later, used under GPL v3 with PR7-S's AGPLv3).
# 0.188.0: a fifth Time Stretch Algorithm, RUBBER BAND (its R3 "finer" engine), to compare with
# CLEAN on the same clip. Built from its single-file source (single/RubberBandSingle.cpp: the
# built-in FFT and resampler, no other libraries) straight into PR7SCore: CMakeLists.txt.
# It has no CMakeLists of its own (it builds with Meson), so only its files are fetched.
FetchContent_Declare(rubberband
    GIT_REPOSITORY https://github.com/breakfastquay/rubberband.git
    GIT_TAG        v4.0.0
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  no-cmake-here)

FetchContent_MakeAvailable(rubberband)

# LAME (LGPL v2 or later): the MP3 encoder. 0.200.0, the owner asked ("build LAME in"): EXPORT
# writes MP3 files. Only libmp3lame's C sources are compiled (CMakeLists.txt: the pr7s_lame
# library, with our own config.h in cmake/lame/: no assembly, no decoder); the tarball has no
# CMakeLists of its own, so only its files are fetched. (github's mirror isn't reachable from
# every machine; SourceForge's is LAME's own download.)
FetchContent_Declare(lame
    URL            https://downloads.sourceforge.net/project/lame/lame/3.100/lame-3.100.tar.gz
    URL_HASH       SHA256=ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR  no-cmake-here)

FetchContent_MakeAvailable(lame)

# (0.277.0) ONNX Runtime 1.24.4 (MIT), for stem separation's models. Loaded at run time from beside the app
# (engine/StemSeparator.cpp), not linked: the studio starts without it, and separation says what's missing.
# The headers come from the DirectML build's package (the same C API, plus the DirectML provider's header).
# Windows: that build's onnxruntime.dll runs the models on the graphics card through DirectML (any DirectX 12
# card: NVIDIA, AMD, Intel), with DirectML.dll from Microsoft's own package. Linux: the plain build, on the
# processor. NuGet packages are zips (DOWNLOAD_NAME makes CMake unpack them).
FetchContent_Declare(onnxruntime_dml
    URL            https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime.directml/1.24.4/microsoft.ml.onnxruntime.directml.1.24.4.nupkg
    URL_HASH       SHA256=57e9f11b73437bef7a309496135d4c1f96b1a8e9ddba60013fa27bfc1d788681
    DOWNLOAD_NAME  onnxruntime-directml-1.24.4.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR  no-cmake-here)
FetchContent_MakeAvailable(onnxruntime_dml)
set(PR7S_ORT_INCLUDE "${onnxruntime_dml_SOURCE_DIR}/build/native/include")

if(WIN32)
    FetchContent_Declare(directml
        URL            https://api.nuget.org/v3-flatcontainer/microsoft.ai.directml/1.15.4/microsoft.ai.directml.1.15.4.nupkg
        URL_HASH       SHA256=4e7cb7ddce8cf837a7a75dc029209b520ca0101470fcdf275c1f49736a3615b9
        DOWNLOAD_NAME  directml-1.15.4.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR  no-cmake-here)
    FetchContent_MakeAvailable(directml)
    set(PR7S_ORT_RUNTIME
        "${onnxruntime_dml_SOURCE_DIR}/runtimes/win-x64/native/onnxruntime.dll"
        "${directml_SOURCE_DIR}/bin/x64-win/DirectML.dll")
elseif(UNIX AND NOT APPLE)
    FetchContent_Declare(onnxruntime_cpu
        URL            https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime/1.24.4/microsoft.ml.onnxruntime.1.24.4.nupkg
        URL_HASH       SHA256=4b978d5065b85e7004b6c6f60ca494bd978fbe6836cbf0a0b52d82b61ab99638
        DOWNLOAD_NAME  onnxruntime-1.24.4.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR  no-cmake-here)
    FetchContent_MakeAvailable(onnxruntime_cpu)
    set(PR7S_ORT_RUNTIME "${onnxruntime_cpu_SOURCE_DIR}/runtimes/linux-x64/native/libonnxruntime.so")
else()
    set(PR7S_ORT_RUNTIME "")
endif()

# (0.279.0) Spotify's Basic Pitch note model (Apache 2.0: github.com/spotify/basic-pitch, its ICASSP 2022
# model as ONNX, 230 KB), for Notes to MIDI with several notes at once: copied beside the app and the tests as
# basic_pitch.onnx with the runtime files.
if(PR7S_ORT_RUNTIME)
    set(PR7S_BASIC_PITCH "${CMAKE_BINARY_DIR}/basic_pitch.onnx")
    if(NOT EXISTS "${PR7S_BASIC_PITCH}")
        file(DOWNLOAD
            https://raw.githubusercontent.com/spotify/basic-pitch/fa5997af0a8210982619003269994a1be25eddf3/basic_pitch/saved_models/icassp_2022/nmp.onnx
            "${PR7S_BASIC_PITCH}"
            EXPECTED_HASH SHA256=2c3c1d144bfa61ad236e92e169c13535c880469a12a047d4e73451f2c059a0ec
            STATUS basic_pitch_status)
    endif()
    list(APPEND PR7S_ORT_RUNTIME "${PR7S_BASIC_PITCH}")

    # (0.314.0) SwiftF0's pitch model (MIT: github.com/lars76/swift-f0, version 0.3.0's model.onnx, 135 KB, taken
    # from its PyPI wheel, which is a zip), for ORACLE's pitch: copied beside the app and the tests as swift_f0.onnx.
    FetchContent_Declare(swift_f0
        URL            https://files.pythonhosted.org/packages/07/21/ac6c76119a776e4281da61e22828f992bb2e34b74edfcd3987dca97a6180/swift_f0-0.3.0-py3-none-any.whl
        URL_HASH       SHA256=d7240c7c94b1d3e8f0e0cd2701b79be89a0f23a19cd5f944895a6518ecad72f3
        DOWNLOAD_NAME  swift_f0-0.3.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        SOURCE_SUBDIR  no-cmake-here)
    FetchContent_MakeAvailable(swift_f0)
    set(PR7S_SWIFT_F0 "${CMAKE_BINARY_DIR}/swift_f0.onnx")
    configure_file("${swift_f0_SOURCE_DIR}/swift_f0/model.onnx" "${PR7S_SWIFT_F0}" COPYONLY)
    list(APPEND PR7S_ORT_RUNTIME "${PR7S_SWIFT_F0}")
endif()
