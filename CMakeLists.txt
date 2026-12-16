cmake_minimum_required(VERSION 3.12)

if(POLICY CMP0087)
    cmake_policy(SET CMP0087 NEW)
endif()

message(STATUS "project name: ${PROJECT_NAME}")

if(NOT DEFINED PROJECT_NAME)
    set(PROJECT_NAME "VideoLow")
endif()

message(STATUS "project name: ${PROJECT_NAME}")

project(${PROJECT_NAME} LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Python3 COMPONENTS Interpreter REQUIRED)
execute_process(
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/extract_ffmpeg.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/ffmpeg.zip"
        "${CMAKE_CURRENT_SOURCE_DIR}/ffmpeg"
    RESULT_VARIABLE FFMPEG_EXTRACT_RESULT
)
if(NOT FFMPEG_EXTRACT_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to extract FFmpeg runtime")
endif()

find_package(Qt5 COMPONENTS Widgets Multimedia MultimediaWidgets REQUIRED)

add_executable(${PROJECT_NAME}
    include/videolowwindow.h
    include/filedropwidget.h
    include/filepreviewwidget.h
    include/ffmpegwrapper.h
    include/videolowpaths.h
    include/videolowstyle.h
    include/loadingspinner.h
    include/windowsizing.h
    include/structs.h
    include/VideoCutWindow/videocutwindow.h
    include/VideoCutWindow/videoplayerwidget.h
    src/main.cpp
    src/videolowstyle.cpp
    src/loadingspinner.cpp
    src/windowsizing.cpp
    src/filedropwidget.cpp
    src/ffmpegwrapper.cpp
    src/videolowwindow.cpp
    src/VideoCutWindow/videocutwindow.cpp
    src/videolowwindow.ui
    src/VideoCutWindow/videocutwindow.ui
    resources/videolow.qrc
)


set(CMAKE_EXE_LINKER_FLAGS_DEBUG "${CMAKE_EXE_LINKER_FLAGS_DEBUG} /SUBSYSTEM:CONSOLE")
set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /SUBSYSTEM:WINDOWS")
set(CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO "${CMAKE_EXE_LINKER_FLAGS_RELWITHDEBINFO} /SUBSYSTEM:WINDOWS")
set(CMAKE_EXE_LINKER_FLAGS_MINSIZEREL "${CMAKE_EXE_LINKER_FLAGS_MINSIZEREL} /SUBSYSTEM:WINDOWS")

target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::Widgets Qt5::Multimedia Qt5::MultimediaWidgets Qt5::WinMain)
target_compile_options(${PROJECT_NAME} PRIVATE
    "$<$<CXX_COMPILER_ID:MSVC>:/FI${CMAKE_CURRENT_SOURCE_DIR}/include/msvc_qt_compat.h>")

#deploy QT libraries
get_target_property(_qmake_executable Qt5::qmake IMPORTED_LOCATION)
get_filename_component(_qt_bin_dir "${_qmake_executable}" DIRECTORY)

find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}")
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E env PATH="${_qt_bin_dir}" "${WINDEPLOYQT_EXECUTABLE}" "$<TARGET_FILE:${PROJECT_NAME}>"
    COMMENT "Deploying Qt library files...")

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/ffmpeg"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/ffmpeg"
    COMMENT "Copying FFmpeg runtime files...")

install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ".")

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/ffmpeg"
    DESTINATION ".")

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
    DESTINATION ".")

install(CODE
    "execute_process(
        COMMAND \"${WINDEPLOYQT_EXECUTABLE}\" --no-translations --compiler-runtime --no-opengl-sw \"\${CMAKE_INSTALL_PREFIX}/${PROJECT_NAME}.exe\"
        WORKING_DIRECTORY \"\${CMAKE_INSTALL_PREFIX}\"
        RESULT_VARIABLE QT_DEPLOY_RESULT
        OUTPUT_VARIABLE QT_DEPLOY_OUTPUT
        ERROR_VARIABLE QT_DEPLOY_ERROR
    )
    if(NOT QT_DEPLOY_RESULT EQUAL 0)
        message(FATAL_ERROR \"Qt deployment failed: \${QT_DEPLOY_ERROR}\")
    endif()")
