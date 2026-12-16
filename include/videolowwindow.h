#pragma once


class FFMPEGWrapper;
class VideoCutWindow;

struct CodecConfig;
struct TrimSettings;
struct Video;

class QTime;
class QString;
class LoadingSpinner;
#include <QMainWindow>
#include <memory>


QT_BEGIN_NAMESPACE
namespace Ui { class VideoLowWindow; }
QT_END_NAMESPACE


class VideoLowWindow : public QMainWindow
{
	Q_OBJECT

private slots:
	void quickH264_2();
	void quickH264_4();
	void quickH264_8();
	void quickH264_16();
	void quickHEVC_2();
	void quickHEVC_4();
	void quickHEVC_8();
	void quickHEVC_16();
	void exportVideo();
	void reviewVideo();
	void quickTrimOnly();
	void codecConfigChanged(int);
	void gotCutInformation(QTime start, QTime end, bool cancelled);
	void startTimeEdited();
	void endTimeEdited();
	void uncheckRemoveAudio(bool isAudioOnlyChecked);
	void uncheckAudioOnly(bool isRemoveAudioChecked);
	void handleExportFinished(bool success, bool hardwareAcc, const QString& outputPath, bool cancelled, const QString& cancellationError);
	void handleExportProgressChanged(double percent);
	void handleMediaAnalysisFailed();
	void handleMediaAnalysisStarted();
	void revealExportedFile(const QString& link);

public slots:
	void newVideoFile(Video const & vid);

public:
	VideoLowWindow(QWidget * parent = nullptr);
	~VideoLowWindow();
	void connectSlots();
	void showEvent(QShowEvent* event) override;

private:
	CodecConfig getCodecConfig();
	void quickH264(double MBitRate);
	void quickHEVC(double MBitRate);
	void handleExportStart(bool started);
	void setExportButtonCancelMode(bool cancelMode);
	void setQuickExportsEnabled(bool enabled);
	void setExportControlsEnabled(bool enabled);
	void loadHardwareAccelerationSettings();
	void saveHardwareAccelerationSetting(const QString& key, int index);

	TrimSettings getTrimSettings();
	std::unique_ptr<FFMPEGWrapper> ffmpeg;
	std::unique_ptr<Ui::VideoLowWindow> ui;
	std::unique_ptr<VideoCutWindow> cutWindow;
	std::unique_ptr<Video> currentVideo;
	LoadingSpinner* exportSpinner = nullptr;
	QString lastExportPath;
	bool mediaAnalysisInProgress = false;
};


