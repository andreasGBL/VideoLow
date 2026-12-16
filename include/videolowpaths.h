#pragma once

#include <QCoreApplication>
#include <QDir>
#include <QString>

namespace VideoLowPaths {
inline QString temporaryDirectory()
{
	return QDir::temp().filePath("VideoLow");
}

inline QString ffmpegExecutable()
{
	return QDir(QCoreApplication::applicationDirPath()).filePath("ffmpeg/ffmpeg.exe");
}

inline QString ffprobeExecutable()
{
	return QDir(QCoreApplication::applicationDirPath()).filePath("ffmpeg/ffprobe.exe");
}

inline QString settingsFile()
{
	return QDir(temporaryDirectory()).filePath("settings.ini");
}
}
