#include "include/videolowwindow.h"
#include "./ui_videolowwindow.h"

#include "include/VideoCutWindow/videocutwindow.h"
#include "include/ffmpegwrapper.h"
#include "include/videolowpaths.h"
#include "include/windowsizing.h"
#include "include/loadingspinner.h"

#include "include/structs.h"

#include <QString>
#include <QAction>
#include <QDir>
#include <QDialog>
#include <QMenu>
#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QStyle>
#include <QTextBrowser>
#include <QTimer>
#include <QVBoxLayout>
#include <iostream>

namespace {
constexpr int HardwareAccelerationCount = 3;
}

//TODO: "as Input" checkbox for bitrate

VideoLowWindow::VideoLowWindow(QWidget* parent)
	: QMainWindow(parent)
	, ffmpeg(std::make_unique<FFMPEGWrapper>())
	, ui(std::make_unique<Ui::VideoLowWindow>())
	, cutWindow(std::make_unique<VideoCutWindow>())
{

	ui->setupUi(this);
	exportSpinner = new LoadingSpinner(ui->ErrorLabel);
	ui->ExportProgressBar->setTextVisible(false);
	ui->ErrorLabel->setTextFormat(Qt::RichText);
	ui->ErrorLabel->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
	ui->ErrorLabel->setOpenExternalLinks(false);
	WindowSizing::makeScrollable(ui->centralwidget, ui->verticalLayoutWidget, QSize(771, 900));
	auto* helpMenu = ui->menubar->addMenu(tr("&Help"));
	auto* howToAction = helpMenu->addAction(tr("How to use"));
	QObject::connect(howToAction, &QAction::triggered, this, [this]() {
		QDialog dialog(this);
		dialog.setWindowTitle(tr("How to use VideoLow"));
		dialog.resize(620, 470);
		auto* layout = new QVBoxLayout(&dialog);
		auto* text = new QTextBrowser(&dialog);
		text->setHtml(tr(R"HTML(
<h2>Quick start</h2>
<ol>
<li><b>Import:</b> Drag and drop a supported video or audio file onto the left side of the app.</li>
<li><b>Trim:</b> Choose start/end times directly, or open <b>Review Media</b>. Play the media and use the boundary buttons for start and end points, then confirm.</li>
<li><b>Choose output:</b> Select video codec, bitrate, resolution, frame rate, audio codec, and hardware acceleration.</li>
<li><b>Export:</b> Use <b>Export</b> for custom settings or a quick H.264/HEVC preset.</li>
<li><b>Trim without re-encoding (faster):</b> Enable <b>Trim Media</b>, then choose <b>Only Trim Media</b>.</li>
</ol>
<h3>Audio files</h3>
<p>Audio-only files switch to the Audio tab. Use <b>Audio Only</b> to save AAC or MP3 output.</p>
<h3>Output location</h3>
<p>The exported file is saved in the same folder. After completion, click the saved filename in the status area to reveal it in Explorer.</p>
<h3>Tip</h3>
<p>If hardware encoding fails, update the GPU driver or select <b>None</b> to use CPU encoding.</p>
)HTML"));
		layout->addWidget(text);
		dialog.exec();
	});
	auto* aboutAction = helpMenu->addAction(tr("About VideoLow"));
	QObject::connect(aboutAction, &QAction::triggered, this, [this]() {
		QDialog dialog(this);
		dialog.setWindowTitle(tr("About VideoLow"));
		dialog.resize(720, 520);
		auto* layout = new QVBoxLayout(&dialog);
		auto* text = new QTextBrowser(&dialog);
		text->setOpenExternalLinks(true);
		text->setHtml(tr(R"HTML(
<h2>VideoLow</h2>
<p>Copyright (C) 2021-2026 <a href="https://github.com/andreasGBL">andreasGBL</a>.<br>
Project: <a href="https://github.com/andreasGBL/VideoLow">github.com/andreasGBL/VideoLow</a></p>
<p>VideoLow is distributed under the GNU General Public License, version 3. It is provided "as is", without any express or implied warranty, including merchantability or fitness for a particular purpose. See the project's <b>LICENSE</b> file in its source repository or the <a href="https://www.gnu.org/licenses/gpl-3.0.html">GPLv3 text</a> for the license terms.</p>
<h2>FFmpeg and FFprobe 9.1</h2>
<p>VideoLow launches FFmpeg and FFprobe as separate command-line programs; it does not link to FFmpeg libraries. The bundled binaries were downloaded from <a href="https://github.com/BtbN/FFmpeg-Builds/releases">BtbN's FFmpeg-Builds releases</a> and use GPL-enabled components.</p>
<p>FFmpeg legal information: <a href="https://ffmpeg.org/legal.html">ffmpeg.org/legal.html</a><br>
BtbN build sources: <a href="https://github.com/BtbN/FFmpeg-Builds">github.com/BtbN/FFmpeg-Builds</a></p>
<p>Redistribution of these binaries requires compliance with the applicable GPL terms, including providing the corresponding source and build information for the exact binaries and included components.</p>
<h2>Qt 5</h2>
<p>VideoLow uses Qt shared libraries, including Qt Core, Gui, Widgets, Multimedia, and MultimediaWidgets. They are dynamically linked and deployed as DLLs. Qt open-source modules are available under LGPL version 3 or GPL version 3, depending on the module.</p>
<p>Qt licensing: <a href="https://doc.qt.io/archives/qt-5.15/licensing.html">Qt 5 licensing</a><br>
Qt third-party components: <a href="https://doc.qt.io/archives/qt-5.15/licenses-used-in-qt.html">Licenses used in Qt 5.15</a><br>
LGPL version 3: <a href="https://www.gnu.org/licenses/lgpl-3.0.html">gnu.org/licenses/lgpl-3.0.html</a></p>
<p>Qt and FFmpeg are trademarks or projects of their respective owners. This notice is informational and does not replace any license texts or corresponding-source obligations.</p>
)HTML"));
		layout->addWidget(text);
		dialog.exec();
	});
	loadHardwareAccelerationSettings();
	ui->HardwareAccelerationComboBox->update();
	ui->DropWidget->setPreviewLabelPointer(ui->PreviewLabel);
	ui->PreviewLabel->setDropWidgetPointer(ui->DropWidget);
	connectSlots();
	this->statusBar()->setSizeGripEnabled(false);
	//fill Comboboxes with content
	for (int i = 0; i < AUDIO_CODEC::UNSUPPORTED_AUDIO; i++) {
		ui->AudioCodecComboBox->addItem(AUDIO_CODEC_STRINGS[i]);
	}
	for (int i = 0; i < VIDEO_CODEC::UNSUPPORTED_VIDEO; i++) {
		ui->CodecComboBox->addItem(VIDEO_CODEC_STRINGS[i]);
	}
	//load default codec settings for codec 0
	codecConfigChanged(0);
}

VideoLowWindow::~VideoLowWindow() = default;

void VideoLowWindow::showEvent(QShowEvent* event)
{
	QMainWindow::showEvent(event);
	WindowSizing::fitToScreen(this, QSize(773, 944));
	QTimer::singleShot(0, this, [this]() { WindowSizing::applyDarkTitleBar(this); });
}

void VideoLowWindow::connectSlots()
{
	QObject::connect(ui->trimVideoCheckBox, &QCheckBox::toggled, this, [this](bool checked) {
		ui->trimVideoButton->setEnabled(checked && currentVideo &&
			!mediaAnalysisInProgress && !ffmpeg->isExporting());
	});
	QObject::connect(ui->CodecComboBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &VideoLowWindow::codecConfigChanged);
	QObject::connect(ui->HardwareAccelerationComboBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &VideoLowWindow::codecConfigChanged);
	QObject::connect(ui->HardwareAccelerationComboBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
		[this](int index) { saveHardwareAccelerationSetting("hardwareAcceleration/custom", index); });
	QObject::connect(ui->HardwareAccelerationQuickComboBox, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this,
		[this](int index) { saveHardwareAccelerationSetting("hardwareAcceleration/quick", index); });
	QObject::connect(ui->trimVideoButton, &QPushButton::clicked, this, &VideoLowWindow::quickTrimOnly);
	QObject::connect(ui->H264_2, &QPushButton::clicked, this, &VideoLowWindow::quickH264_2);
	QObject::connect(ui->H264_4, &QPushButton::clicked, this, &VideoLowWindow::quickH264_4);
	QObject::connect(ui->H264_8, &QPushButton::clicked, this, &VideoLowWindow::quickH264_8);
	QObject::connect(ui->H264_16, &QPushButton::clicked, this, &VideoLowWindow::quickH264_16);

	QObject::connect(ui->HEVC_2, &QPushButton::clicked, this, &VideoLowWindow::quickHEVC_2);
	QObject::connect(ui->HEVC_4, &QPushButton::clicked, this, &VideoLowWindow::quickHEVC_4);
	QObject::connect(ui->HEVC_8, &QPushButton::clicked, this, &VideoLowWindow::quickHEVC_8);
	QObject::connect(ui->HEVC_16, &QPushButton::clicked, this, &VideoLowWindow::quickHEVC_16);

	QObject::connect(ui->ExportButton, &QPushButton::clicked, this, &VideoLowWindow::exportVideo);

	QObject::connect(ui->reviewVideoButton, &QPushButton::clicked, this, &VideoLowWindow::reviewVideo);
	QObject::connect(cutWindow.get(), &VideoCutWindow::newCutInformation, this, &VideoLowWindow::gotCutInformation);

	QObject::connect(ui->startTimeEdit, &QTimeEdit::editingFinished, this, &VideoLowWindow::startTimeEdited);
	QObject::connect(ui->EndTimeEdit, &QTimeEdit::editingFinished, this, &VideoLowWindow::endTimeEdited);

	QObject::connect(ui->DropWidget, &FileDropWidget::newVideoFileDropped, this, &VideoLowWindow::newVideoFile);
	QObject::connect(ui->DropWidget, &FileDropWidget::mediaAnalysisFailed, this, &VideoLowWindow::handleMediaAnalysisFailed);
	QObject::connect(ui->DropWidget, &FileDropWidget::mediaAnalysisStarted, this, &VideoLowWindow::handleMediaAnalysisStarted);

	QObject::connect(ui->AudioOnlyCheckBox, &QCheckBox::toggled, this, &VideoLowWindow::uncheckRemoveAudio);
	QObject::connect(ui->RemoveAudioCheckBox, &QCheckBox::toggled, this, &VideoLowWindow::uncheckAudioOnly);
	QObject::connect(ffmpeg.get(), &FFMPEGWrapper::exportFinished, this, &VideoLowWindow::handleExportFinished);
	QObject::connect(ffmpeg.get(), &FFMPEGWrapper::exportProgressChanged, this, &VideoLowWindow::handleExportProgressChanged);
	QObject::connect(ui->ErrorLabel, &QLabel::linkActivated, this, &VideoLowWindow::revealExportedFile);
}

void VideoLowWindow::loadHardwareAccelerationSettings()
{
	QSettings settings(VideoLowPaths::settingsFile(), QSettings::IniFormat);
	const auto loadIndex = [&settings](const QString& key) {
		bool valid = false;
		int index = settings.value(key, HARDWARE_ACCELERATION::NONE).toInt(&valid);
		return valid && index >= HARDWARE_ACCELERATION::NONE && index < HardwareAccelerationCount
			? index
			: HARDWARE_ACCELERATION::NONE;
	};

	ui->HardwareAccelerationComboBox->setCurrentIndex(loadIndex("hardwareAcceleration/custom"));
	ui->HardwareAccelerationQuickComboBox->setCurrentIndex(loadIndex("hardwareAcceleration/quick"));

	settings.setValue("hardwareAcceleration/custom", ui->HardwareAccelerationComboBox->currentIndex());
	settings.setValue("hardwareAcceleration/quick", ui->HardwareAccelerationQuickComboBox->currentIndex());
	settings.sync();
	if (settings.status() != QSettings::NoError)
		std::cerr << "Can't save hardware acceleration settings to "
			<< settings.fileName().toStdString() << std::endl;
}

void VideoLowWindow::saveHardwareAccelerationSetting(const QString& key, int index)
{
	if (index < HARDWARE_ACCELERATION::NONE || index >= HardwareAccelerationCount)
		return;

	QSettings settings(VideoLowPaths::settingsFile(), QSettings::IniFormat);
	settings.setValue(key, index);
	settings.sync();
	if (settings.status() != QSettings::NoError)
		std::cerr << "Can't save hardware acceleration settings to "
			<< settings.fileName().toStdString() << std::endl;
}

CodecConfig VideoLowWindow::getCodecConfig()
{
	CodecConfig codec = DefaultCodecs[VIDEO_CODEC(ui->CodecComboBox->currentIndex())][HARDWARE_ACCELERATION(ui->HardwareAccelerationComboBox->currentIndex())];
	if (!codec.profiles.empty())
		codec.profile = ui->ProfileComboBox->currentIndex();
	codec.audioCodec = ui->AudioCodecComboBox->currentIndex();
	codec.audioCodecName = AUDIO_CODEC_STRINGS[codec.audioCodec];
	codec.audioEncoderName = AUDIO_ENCODER_STRINGS[codec.audioCodec];
	codec.audioBitrateIdx = ui->audioBitrateComboBox->currentIndex();
	return codec;
}

void VideoLowWindow::quickH264(double MBitRate)
{
	if (currentVideo) {
		CodecConfig h264 = DefaultCodecs[VIDEO_CODEC::H264][HARDWARE_ACCELERATION(ui->HardwareAccelerationQuickComboBox->currentIndex())];
		h264.profile = h264.mainProfile;
		ExportSettings exp = {
			MBitRate,
			FRAMERATES[ui->FramerateQuickComboBox->currentIndex()],
			false,
			false,
			false,
			false,
			TRANSFORM_CONFIG::IDENTITY
		};
		handleExportStart(ffmpeg->exportFile(
			*currentVideo,
			getTrimSettings(),
			RESOLUTIONS[RESOLUTION_IDX::RESOLUTION_AS_INPUT],
			h264,
			exp,
			ui->HardwareAccelerationQuickComboBox->currentIndex() != 0
		));
	}
}

void VideoLowWindow::quickHEVC(double MBitRate)
{
	if (currentVideo) {
		CodecConfig hevc = DefaultCodecs[VIDEO_CODEC::HEVC][HARDWARE_ACCELERATION(ui->HardwareAccelerationQuickComboBox->currentIndex())];
		hevc.profile = hevc.mainProfile;
		ExportSettings exp = {
			MBitRate,
			FRAMERATES[ui->FramerateQuickComboBox->currentIndex()],
			false,
			false,
			false,
			false,
			TRANSFORM_CONFIG::IDENTITY
		};
		handleExportStart(ffmpeg->exportFile(
			*currentVideo,
			getTrimSettings(),
			RESOLUTIONS[RESOLUTION_IDX::RESOLUTION_AS_INPUT],
			hevc,
			exp,
			ui->HardwareAccelerationQuickComboBox->currentIndex() != 0
		));

	}
}

void VideoLowWindow::handleExportStart(bool started)
{
	if (!started) {
		setExportButtonCancelMode(false);
		ui->ExportButton->setText(tr("Export"));
		ui->ExportProgressBar->setValue(0);
		const QString error = ffmpeg->lastStartError();
		ui->ErrorLabel->setText(error.isEmpty()
			? tr("FFmpeg could not be started.")
			: error);
		return;
	}
	if (!ffmpeg->isExporting())
		return;
	setExportControlsEnabled(false);
	ui->DropWidget->setDropsBlocked(true);
	ui->reviewVideoButton->setEnabled(false);
	setExportButtonCancelMode(true);
	ui->ExportButton->setText(tr("Cancel"));
	ui->ExportButton->setEnabled(true);
	ui->ExportProgressBar->setValue(0);
	ui->ErrorLabel->setText(tr("Exporting..."));
	exportSpinner->move(12, (ui->ErrorLabel->height() - exportSpinner->height()) / 2);
	exportSpinner->start();
}

void VideoLowWindow::handleExportProgressChanged(double percent)
{
	ui->ExportProgressBar->setValue(static_cast<int>(percent * 10.0));
	ui->ExportProgressBar->repaint();
}

void VideoLowWindow::handleExportFinished(bool success, bool hardwareAcc, const QString& outputPath, bool cancelled, const QString& cancellationError)
{
	exportSpinner->stop();
	setExportControlsEnabled(true);
	ui->DropWidget->setDropsBlocked(false);
	ui->reviewVideoButton->setEnabled(currentVideo && currentVideo->hasVideo);
	setExportButtonCancelMode(false);
	ui->ExportButton->setText(tr("Export"));
	if (cancelled) {
		ui->ExportProgressBar->setValue(0);
		ui->ErrorLabel->setText(cancellationError.isEmpty()
			? tr("Export cancelled.")
			: tr("Export cancelled, but the output file could not be removed: %1")
				.arg(cancellationError));
		return;
	}

	QString text("Error during Export!");
	if (hardwareAcc)
		text += " Update your drivers or try other settings!";
	if (!success) {
		std::cout << "Error during export!" << std::endl;
		ui->ExportProgressBar->setValue(0);
		ui->ErrorLabel->setText(tr(text.toStdString().c_str()));
	}
	else {
		std::cout << "Successful export!" << std::endl;
		ui->ExportProgressBar->setValue(1000);
		lastExportPath = QDir::toNativeSeparators(QFileInfo(outputPath).absoluteFilePath());
		ui->ErrorLabel->setText(tr(
			"Saved as: <a href=\"export\"><span style=\"color:#aebcff;\">%1</span></a>"
		).arg(QFileInfo(lastExportPath).fileName().toHtmlEscaped()));
	}
}

void VideoLowWindow::revealExportedFile(const QString&)
{
	if (lastExportPath.isEmpty() || !QFileInfo::exists(lastExportPath))
		return;

	QProcess::startDetached(
		"explorer.exe",
		{ "/select,", lastExportPath });
}

void VideoLowWindow::handleMediaAnalysisFailed()
{
	mediaAnalysisInProgress = false;
	currentVideo.reset();
	exportSpinner->stop();
	setExportControlsEnabled(false);
	ui->reviewVideoButton->setEnabled(false);
	ui->ErrorLabel->setText(tr("File analysis failed."));
}

void VideoLowWindow::handleMediaAnalysisStarted()
{
	mediaAnalysisInProgress = true;
	ui->ExportProgressBar->setValue(0);
	if (cutWindow->isVisible())
		cutWindow->close();
	currentVideo.reset();
	setExportControlsEnabled(false);
	ui->reviewVideoButton->setEnabled(false);
	ui->DropWidget->setDropsBlocked(true);
	ui->ErrorLabel->setText(tr("Analyzing file..."));
}

void VideoLowWindow::setQuickExportsEnabled(bool enabled)
{
	ui->H264_2->setEnabled(enabled);
	ui->H264_4->setEnabled(enabled);
	ui->H264_8->setEnabled(enabled);
	ui->H264_16->setEnabled(enabled);

	ui->HEVC_2->setEnabled(enabled);
	ui->HEVC_4->setEnabled(enabled);
	ui->HEVC_8->setEnabled(enabled);
	ui->HEVC_16->setEnabled(enabled);
}

void VideoLowWindow::setExportControlsEnabled(bool enabled)
{
	const bool supportedMedia = currentVideo &&
		(currentVideo->hasVideo || currentVideo->hasAudio) &&
		!mediaAnalysisInProgress;
	const bool supportedVideo = supportedMedia && currentVideo->hasVideo;
	ui->ExportButton->setEnabled(enabled && supportedMedia);
	ui->reviewVideoButton->setEnabled(enabled && supportedVideo);
	setQuickExportsEnabled(enabled && supportedVideo);
	ui->trimVideoButton->setEnabled(enabled && supportedMedia &&
		ui->trimVideoCheckBox->isChecked());
}

void VideoLowWindow::setExportButtonCancelMode(bool cancelMode)
{
	ui->ExportButton->setProperty("cancelMode", cancelMode);
	ui->ExportButton->style()->unpolish(ui->ExportButton);
	ui->ExportButton->style()->polish(ui->ExportButton);
	ui->ExportButton->update();
}

TrimSettings VideoLowWindow::getTrimSettings()
{
	QTime start = ui->startTimeEdit->time();
	QTime end = ui->EndTimeEdit->time();
	bool trim = ui->trimVideoCheckBox->isChecked();
	return TrimSettings{ start, end, trim };
}


//TODO: replace quick Bitrate options with crf quality options
void VideoLowWindow::quickH264_2()
{
	std::cout << "H264_2" << std::endl;
	quickH264(2.0);
}
void VideoLowWindow::quickH264_4()
{
	std::cout << "H264_4" << std::endl;
	quickH264(4.0);
}
void VideoLowWindow::quickH264_8()
{
	std::cout << "H264_8" << std::endl;
	quickH264(8.0);
}
void VideoLowWindow::quickH264_16()
{
	std::cout << "H264_16" << std::endl;
	quickH264(16.0);
}
void VideoLowWindow::quickHEVC_2()
{
	std::cout << "HEVC_2" << std::endl;
	quickHEVC(2.0);
}
void VideoLowWindow::quickHEVC_4()
{
	std::cout << "HEVC_4" << std::endl;
	quickHEVC(4.0);
}
void VideoLowWindow::quickHEVC_8()
{
	std::cout << "HEVC_8" << std::endl;
	quickHEVC(8.0);
}

void VideoLowWindow::quickHEVC_16()
{
	std::cout << "HEVC_16" << std::endl;
	quickHEVC(16.0);
}

void VideoLowWindow::exportVideo()
{
	if (ffmpeg->isExporting()) {
		ffmpeg->cancelExport();
		return;
	}

	std::cout << "export" << std::endl;
	if (currentVideo) {
		auto codec = getCodecConfig();
		int transformIndex = ui->transformCombobox->currentIndex();
		TRANSFORM_CONFIG transform = static_cast<TRANSFORM_CONFIG>((transformIndex < TRANSFORM_CONFIG::IDENTITY || transformIndex >= TRANSFORM_CONFIG::SIZE) ? 0 : transformIndex);

		ExportSettings exp = {
			ui->BitrateDoubleSpinBox->value(),
			FRAMERATES[ui->FramerateComboBox->currentIndex()],
			false,
			ui->verticalVideoCheckbox->isChecked(),
			ui->AudioOnlyCheckBox->isChecked(),
			ui->RemoveAudioCheckBox->isChecked(),
			transform
		};

		handleExportStart(ffmpeg->exportFile(
			*currentVideo,
			getTrimSettings(),
			RESOLUTIONS[ui->ResolutionComboBox->currentIndex()],
			codec,
			exp,
			ui->HardwareAccelerationComboBox->currentIndex() != 0
		));
	}
}

void VideoLowWindow::reviewVideo()
{
	cutWindow->resetAll();
	cutWindow->loadVideo(*this->currentVideo);
	cutWindow->setInitialStartAndEnd(ui->startTimeEdit->time(), ui->EndTimeEdit->time());
	cutWindow->show();
}

void VideoLowWindow::quickTrimOnly()
{
	if (currentVideo) {
		CodecConfig codec = DefaultCodecs[VIDEO_CODEC::H264][HARDWARE_ACCELERATION::NONE]; //default parameters as it doesnt matter for this trimming
		ExportSettings exp = {
			ui->BitrateDoubleSpinBox->value(),
			FRAMERATES[0],
			true,
			false,
			false,
			false,
			TRANSFORM_CONFIG::IDENTITY
		};
		handleExportStart(ffmpeg->exportFile(
			*currentVideo,
			getTrimSettings(),
			RESOLUTIONS[RESOLUTION_IDX::RESOLUTION_AS_INPUT],
			codec,
			exp,
			false
		));
	}
}

void VideoLowWindow::codecConfigChanged(int)
{
	auto codec = DefaultCodecs[VIDEO_CODEC(ui->CodecComboBox->currentIndex())][HARDWARE_ACCELERATION(ui->HardwareAccelerationComboBox->currentIndex())];
	int count = ui->ProfileComboBox->count();
	for (int i = 0; i < count; i++) {
		ui->ProfileComboBox->removeItem(0);
	}
	auto const& profiles = codec.profiles;
	ui->label_18->setVisible(!profiles.empty());
	ui->ProfileComboBox->setVisible(!profiles.empty());
	for (auto const& profile : profiles) {
		ui->ProfileComboBox->addItem(profile);
	}
	if (!profiles.empty())
		ui->ProfileComboBox->setCurrentIndex(codec.profile);
}

void VideoLowWindow::gotCutInformation(QTime start, QTime end, bool cancelled)
{
	if (!cancelled) {
		ui->startTimeEdit->setTime(start);
		ui->EndTimeEdit->setTime(end);
		ui->trimVideoCheckBox->setChecked(true);
	}
}

void VideoLowWindow::startTimeEdited()
{
	QTime current = ui->startTimeEdit->time();
	if (currentVideo) {
		if (current > currentVideo->length)
			current = currentVideo->length;
	}
	if (current > ui->EndTimeEdit->time())
		ui->EndTimeEdit->setTime(current);
	ui->startTimeEdit->setTime(current);
}

void VideoLowWindow::endTimeEdited()
{
	QTime current = ui->EndTimeEdit->time();
	if (currentVideo) {
		if (current > currentVideo->length)
			current = currentVideo->length;
	}
	if (current < ui->startTimeEdit->time())
		ui->startTimeEdit->setTime(current);
	ui->EndTimeEdit->setTime(current);
}

void VideoLowWindow::uncheckRemoveAudio(bool isAudioOnlyChecked)
{
	if(isAudioOnlyChecked)
		ui->RemoveAudioCheckBox->setChecked(false);
}

void VideoLowWindow::uncheckAudioOnly(bool isRemoveAudioChecked)
{
	if (isRemoveAudioChecked)
		ui->AudioOnlyCheckBox->setChecked(false);
}

void VideoLowWindow::newVideoFile(Video const& vid)
{
	mediaAnalysisInProgress = false;
	ui->DropWidget->setDropsBlocked(ffmpeg->isExporting());
	ui->ErrorLabel->clear();
	ui->SettingsTab->setCurrentIndex(0);
	ui->AudioTab->setEnabled(true);
	ui->VideoTab->setEnabled(true);
	ui->SettingsTab->setTabEnabled(0, true);
	ui->SettingsTab->setTabEnabled(1, true);
	ui->VideoInfoLayout->setEnabled(true);
	ui->AudioInfoLayout->setEnabled(true);
	ui->HardwareAccelerationQuickComboBox->setEnabled(true);
	ui->FramerateQuickComboBox->setEnabled(true);
	ui->RemoveAudioCheckBox->setChecked(false);
	ui->RemoveAudioCheckBox->setEnabled(true);
	ui->AudioOnlyCheckBox->setChecked(false);
	ui->AudioOnlyCheckBox->setEnabled(true);

	if (!currentVideo) {
		currentVideo = std::make_unique<Video>(vid);
	}
	else
		*currentVideo = vid;
	bool unsupportedVideo = !vid.hasVideo;
	bool unsupportedAudio = !vid.hasAudio;
	const bool supportedMedia = !unsupportedVideo || !unsupportedAudio;
	setExportControlsEnabled(!ffmpeg->isExporting() && supportedMedia);
	ui->reviewVideoButton->setEnabled(!unsupportedVideo && !ffmpeg->isExporting());

	QTime zero(0, 0);
	ui->trimVideoCheckBox->setChecked(false);
	ui->startTimeEdit->setTime(zero);
	ui->EndTimeEdit->setTime(vid.length);
	if (vid.length.msec() == -1 || unsupportedVideo) {
		ui->videoLengthTimeEdit->setTime(zero);
	}
	else {
		ui->videoLengthTimeEdit->setTime(vid.length);
	}
	if (vid.resolution.width && vid.resolution.height && !unsupportedVideo)
		ui->videoResolutionLabel->setText(QString::number(vid.resolution.width) + "x" + QString::number(vid.resolution.height));
	else
		ui->videoResolutionLabel->setText("-");
	if (vid.framerate && !unsupportedVideo)
		ui->videoFramerateLabel->setText(QString::number(vid.framerate, 'f', 2) + " fps");
	else
		ui->videoFramerateLabel->setText("-");
	//TODO: detect vertical video
	const QString videoProfile = !vid.codec.profiles.empty()
		? vid.codec.profiles[vid.codec.profile]
		: QString("-");
	ui->videoCodecLabel->setText(vid.codec.name + " (" + videoProfile + ")");
	ui->videoBitrateLabel->setText((vid.bitrate == 0. || unsupportedVideo) ? QString("-") : QString::number(vid.bitrate, 'f', 2) + " MBit/s");

	ui->audioCodecLabel->setText(vid.codec.audioCodecName);

	if (unsupportedAudio) {
		//disable audio tab
		ui->AudioTab->setEnabled(false);
		ui->audioBitrateLabel->setText("-");
		ui->audioLengthTimeEdit->setTime(zero);
	}
	else {
		ui->audioBitrateLabel->setText(QString::number(vid.audioBitrate * 1000.0, 'f', 2) + " KBit/s");
		ui->audioLengthTimeEdit->setTime(vid.audioLength);
	}

	if (unsupportedVideo) {
		//disable video tab
		ui->VideoTab->setEnabled(false);
		ui->SettingsTab->setTabEnabled(0, false);
		ui->SettingsTab->setCurrentIndex(1);
		ui->HardwareAccelerationQuickComboBox->setEnabled(false);
		ui->FramerateQuickComboBox->setEnabled(false);
		//disable all quick export except trimming
		setQuickExportsEnabled(false);
		//disable remove audio and audio only while selecting audio only
		ui->RemoveAudioCheckBox->setChecked(false);
		ui->RemoveAudioCheckBox->setEnabled(false);
		ui->AudioOnlyCheckBox->setChecked(true);
		ui->AudioOnlyCheckBox->setEnabled(false);
	}
}


