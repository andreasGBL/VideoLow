#include "include/videolowwindow.h"
#include "include/videolowpaths.h"
#include "include/videolowstyle.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QApplication a(argc, argv);
    VideoLowStyle::apply(a);
    if (!QFileInfo::exists(VideoLowPaths::ffmpegExecutable()) ||
        !QFileInfo::exists(VideoLowPaths::ffprobeExecutable())) {
        QMessageBox::critical(nullptr, "Startup Error",
            "Can't find the FFmpeg runtime files in the ffmpeg folder.");
        return 1;
    }
    VideoLowWindow w;
    w.show();
    return a.exec();
}
