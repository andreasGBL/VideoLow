#include "include/filedropwidget.h"
#include "include/videolowpaths.h"
#include "include/loadingspinner.h"

#include <include/structs.h>

#include <QFrame>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QDir>
#include <QMessageBox>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFont>
#include <QProcess>
#include <QStyle>
#include <QUuid>
#include <QStringList>
#include <QUrl>

#include <algorithm>
#include <iostream>

namespace {
double positiveJsonDouble(const QJsonValue& value)
{
	bool ok = false;
	const double result = value.isString()
		? value.toString().toDouble(&ok)
		: value.toDouble(-1.);
	if (!value.isString())
		ok = result >= 0.;
	return ok && result > 0. ? result : 0.;
}

double positiveJsonDouble(const QJsonObject& object, const QString& key)
{
	return positiveJsonDouble(object.value(key));
}

double frameRateFromJson(const QJsonObject& stream)
{
	for (const QString& key : { QString("avg_frame_rate"), QString("r_frame_rate") }) {
		const QString rate = stream.value(key).toString();
		const QStringList parts = rate.split('/');
		if (parts.size() != 2)
			continue;
		bool numeratorOk = false;
		bool denominatorOk = false;
		const double numerator = parts[0].toDouble(&numeratorOk);
		const double denominator = parts[1].toDouble(&denominatorOk);
		if (numeratorOk && denominatorOk && numerator > 0. && denominator > 0.)
			return numerator / denominator;
	}
	return 0.;
}

double frameRateFromString(const QString& rate)
{
	const QStringList parts = rate.split('/');
	if (parts.size() != 2)
		return 0.;
	bool numeratorOk = false;
	bool denominatorOk = false;
	const double numerator = parts[0].toDouble(&numeratorOk);
	const double denominator = parts[1].toDouble(&denominatorOk);
	return numeratorOk && denominatorOk && numerator > 0. && denominator > 0.
		? numerator / denominator
		: 0.;
}

double durationFromJson(const QJsonObject& stream)
{
	double duration = positiveJsonDouble(stream, "duration");
	if (duration > 0.)
		return duration;

	const double durationTs = positiveJsonDouble(stream, "duration_ts");
	const double timeBaseRate = frameRateFromString(stream.value("time_base").toString());
	if (durationTs > 0. && timeBaseRate > 0.)
		return durationTs * timeBaseRate;

	const QString tagsDuration = stream.value("tags").toObject().value("DURATION").toString();
	const QStringList fields = tagsDuration.split(':');
	if (fields.size() == 3) {
		bool hoursOk = false;
		bool minutesOk = false;
		bool secondsOk = false;
		const double hours = fields[0].toDouble(&hoursOk);
		const double minutes = fields[1].toDouble(&minutesOk);
		const double seconds = fields[2].toDouble(&secondsOk);
		if (hoursOk && minutesOk && secondsOk)
			return hours * 3600. + minutes * 60. + seconds;
	}
	return 0.;
}

QTime timeFromSeconds(double seconds)
{
	if (seconds <= 0.)
		return QTime();
	const double maximumMilliseconds = 24. * 60. * 60. * 1000. - 1.;
	return QTime::fromMSecsSinceStartOfDay(
		static_cast<int>(std::min(seconds * 1000., maximumMilliseconds)));
}

QJsonObject preferredStream(const QJsonArray& streams, const QString& type)
{
	QJsonObject fallback;
	for (const QJsonValue& value : streams) {
		const QJsonObject stream = value.toObject();
		if (stream.value("codec_type").toString() != type)
			continue;
		const QJsonObject disposition = stream.value("disposition").toObject();
		if (type == "video" && disposition.value("attached_pic").toInt() == 1)
			continue;
		if (fallback.isEmpty())
			fallback = stream;
		if (disposition.value("default").toInt() == 1)
			return stream;
	}
	return fallback;
}

bool isStillImageFormat(const QString& formatName)
{
	static const QStringList formats = {
		"alias_pix", "bmp_pipe", "brender_pix", "cri_pipe", "dds_pipe",
		"dpx_pipe", "exr_pipe", "fits", "gem_pipe", "hdr_pipe", "ico",
		"image2", "image2pipe", "jpeg_pipe", "jpegls_pipe", "jpegxl_pipe",
		"pam_pipe", "pbm_pipe", "pcx_pipe", "pfm_pipe", "pgm_pipe",
		"pgmyuv_pipe", "pgx_pipe", "phm_pipe", "photocd_pipe", "pictor_pipe",
		"png_pipe", "ppm_pipe", "psd_pipe", "qdraw_pipe", "qoi_pipe", "sgi_pipe",
		"sunrast_pipe", "svg_pipe", "tiff_pipe", "vbn_pipe", "xbm_pipe",
		"xpm_pipe", "xwd_pipe"
	};
	const QStringList reportedFormats = formatName.split(',', Qt::SkipEmptyParts);
	for (const QString& reportedFormat : reportedFormats) {
		if (formats.contains(reportedFormat))
			return true;
	}
	return false;
}
}

FileDropWidget::FileDropWidget(QWidget * parent)
	: QLabel(parent)
	, probeProcess(new QProcess(this))
	, thumbnailProcess(new QProcess(this))
{
	setMinimumSize(200, 200);
	setFrameStyle(QFrame::Sunken | QFrame::StyledPanel);
	setAlignment(Qt::AlignCenter);
	setAcceptDrops(true);
	setProperty("dropsBlocked", false);
	clear();
	thumbnailSpinner = new LoadingSpinner(this);
	probeProcess->setProcessChannelMode(QProcess::SeparateChannels);
	thumbnailProcess->setProcessChannelMode(QProcess::MergedChannels);
	connect(probeProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
		this, [this](int exitCode, QProcess::ExitStatus) { probeFinished(exitCode); });
	connect(probeProcess, &QProcess::errorOccurred, this,
		[this](QProcess::ProcessError error) {
			if (error == QProcess::FailedToStart)
				analysisFailed(tr("FFprobe could not be started."));
		});
	connect(thumbnailProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
		this, [this](int exitCode, QProcess::ExitStatus) { thumbnailFinished(exitCode); });
	connect(thumbnailProcess, &QProcess::errorOccurred, this,
		[this](QProcess::ProcessError error) {
			if (error == QProcess::FailedToStart)
				thumbnailFinished(-1);
		});
}

FileDropWidget::~FileDropWidget()
{
	if (probeProcess->state() != QProcess::NotRunning)
		probeProcess->kill();
	if (thumbnailProcess->state() != QProcess::NotRunning)
		thumbnailProcess->kill();
	removePendingThumbnail();
}

void FileDropWidget::setDropsBlocked(bool blocked)
{
	dropsBlocked = blocked;
	setProperty("dropsBlocked", blocked);
	style()->unpolish(this);
	style()->polish(this);
	update();
}

void FileDropWidget::setPreviewLabelPointer(QLabel* preview)
{
	previewLabel = preview;
	thumbnailSpinner->setParent(previewLabel);
}

void FileDropWidget::clear()
{
	if (!hasDrop)
		setText(tr("<drop content>"));
	setBackgroundRole(QPalette::Window);
}

void FileDropWidget::dragEnterEvent(QDragEnterEvent * event)
{
	if (dropsBlocked || probeProcess->state() != QProcess::NotRunning ||
		thumbnailProcess->state() != QProcess::NotRunning) {
		event->ignore();
		return;
	}
	if (acceptMimeType(event->mimeData())) {
		event->acceptProposedAction();
		if (!hasDrop)
			setText(tr("<drop content>"));
		setBackgroundRole(QPalette::Highlight);
	}
}

void FileDropWidget::dragMoveEvent(QDragMoveEvent * event)
{
	if (dropsBlocked || probeProcess->state() != QProcess::NotRunning ||
		thumbnailProcess->state() != QProcess::NotRunning) {
		event->ignore();
		return;
	}
	if (acceptMimeType(event->mimeData()))
		event->acceptProposedAction();
}

void FileDropWidget::dragLeaveEvent(QDragLeaveEvent * event)
{
	clear();
	event->accept();
}

void FileDropWidget::dropEvent(QDropEvent * event)
{
	setBackgroundRole(QPalette::Window);
	const QMimeData * mimeData = event->mimeData();
	if (dropsBlocked) {
		QMessageBox::information(this, tr("Export in progress"),
			tr("Wait for the current export to finish before loading another file."));
		event->ignore();
		return;
	}
	if (acceptMimeType(mimeData)) {
		QString path = mimeData->urls().first().toLocalFile();
		bool unsupported_chars = false;
		QString unsupported("");
		for (QChar ch : path) {
			if (ch.unicode() > 127) {
				unsupported_chars = true;
				unsupported += ch;
			}
		}
		if (unsupported_chars) {
			std::cout << "Unsupported Characters in File name.\n";
			QMessageBox::critical(nullptr, "Error", "Unsupported Characters in File name:\n(\"" + unsupported + "\")\n");
			return;
		}
		if (probeProcess->state() != QProcess::NotRunning ||
			thumbnailProcess->state() != QProcess::NotRunning) {
			QMessageBox::information(this, tr("Analyzing Media"),
				tr("Please wait for the current file to finish loading."));
			return;
		}
		std::cout << "New File: " << path.toStdString() << std::endl;
		setText(tr(breakLines(path, 40).toStdString().c_str()));
		setDropsBlocked(true);
		pendingPath = path;
		pendingProbeError.clear();
		removePendingThumbnail();
		setPreviewMessage(tr("Analyzing media..."));
		previewLabel->setPixmap(QPixmap());
		emit mediaAnalysisStarted();

		probeProcess->start(VideoLowPaths::ffprobeExecutable(),
			QStringList() << "-hide_banner" << "-show_streams" << "-show_format"
				<< "-of" << "json" << "-v" << "error" << "-i" << path);
	}
}

void FileDropWidget::probeFinished(int exitCode)
{
	if (pendingPath.isEmpty())
		return;
	if (exitCode != 0) {
		analysisFailed(tr("FFprobe failed to analyze the selected file."));
		return;
	}

	const QByteArray probe = probeProcess->readAllStandardOutput();
	pendingVideo = parseProbeOutput(pendingPath, probe);
	if (!pendingVideo) {
		const QString details = QString::fromUtf8(probeProcess->readAllStandardError()).trimmed();
		analysisFailed(!pendingProbeError.isEmpty()
			? pendingProbeError
			: details.isEmpty() ? tr("FFprobe returned invalid metadata.") : details);
		return;
	}
	if (!pendingVideo->hasVideo) {
		thumbnailSpinner->stop();
		previewLabel->setPixmap(QPixmap());
		setPreviewMessage(tr("Audio only mode"), true);
		finishImport();
		return;
	}

	setPreviewMessage(tr("Loading thumbnail..."));
	thumbnailSpinner->move(
		(std::max)(0, previewLabel->width() / 2 - 105),
		(std::max)(0, previewLabel->height() / 2 - thumbnailSpinner->height() / 2));
	thumbnailSpinner->start();
	int milliseconds = pendingVideo->length.msecsSinceStartOfDay() / 2;
	QTime thumbnailTime = QTime::fromMSecsSinceStartOfDay(std::min(milliseconds, 3000));
	pendingThumbnailPath = QDir(VideoLowPaths::temporaryDirectory()).filePath(
		"thumb-" + QUuid::createUuid().toString(QUuid::Id128) + ".jpg");
	thumbnailProcess->start(
		VideoLowPaths::ffmpegExecutable(),
		QStringList() << "-y" << "-i" << pendingPath << "-ss" << thumbnailTime.toString("hh:mm:ss.zzz")
			<< "-vf" << "scale=1000:1000:force_original_aspect_ratio=decrease"
			<< "-vframes" << "1" << pendingThumbnailPath);
}

void FileDropWidget::thumbnailFinished(int exitCode)
{
	if (!pendingVideo)
		return;
	thumbnailSpinner->stop();
	QPixmap thumbnail;
	if (exitCode == 0 && QFileInfo(pendingThumbnailPath).isFile())
		thumbnail.load(pendingThumbnailPath);
	if (!thumbnail.isNull()) {
		previewLabel->setStyleSheet(QString());
		QPixmap scaled = thumbnail.scaled(
			previewLabel->width(), previewLabel->height(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
		previewLabel->setText("");
		previewLabel->setPixmap(scaled);
	}
	else {
		previewLabel->setPixmap(QPixmap());
		setPreviewMessage(tr("Preview could not be generated."));
	}
	removePendingThumbnail();
	finishImport();
}

void FileDropWidget::analysisFailed(const QString& message)
{
	pendingPath.clear();
	pendingProbeError.clear();
	pendingVideo.reset();
	removePendingThumbnail();
	setDropsBlocked(false);
	thumbnailSpinner->stop();
	previewLabel->setPixmap(QPixmap());
	setPreviewMessage(tr("Unable to load media."));
	emit mediaAnalysisFailed();
	QMessageBox::critical(this, tr("Media Analysis Error"), message);
}

void FileDropWidget::finishImport()
{
	if (!pendingVideo)
		return;
	emit newVideoFileDropped(*pendingVideo);
	pendingPath.clear();
	pendingVideo.reset();
	removePendingThumbnail();
	thumbnailSpinner->stop();
	hasDrop = true;
	setDropsBlocked(false);
}

void FileDropWidget::removePendingThumbnail()
{
	if (pendingThumbnailPath.isEmpty())
		return;
	QFile::remove(pendingThumbnailPath);
	pendingThumbnailPath.clear();
}

void FileDropWidget::setPreviewMessage(const QString& message, bool audioOnly)
{
	QFont font = previewLabel->font();
	font.setPointSize(audioOnly ? 20 : 12);
	font.setBold(audioOnly);
	previewLabel->setFont(font);
	previewLabel->setAlignment(Qt::AlignCenter);
	previewLabel->setStyleSheet(audioOnly
		? "QLabel { color: palette(highlight); }"
		: QString());
	previewLabel->setText(message);
}

std::unique_ptr<Video> FileDropWidget::parseProbeOutput(const QString& path, const QByteArray& probe)
{
	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(probe, &parseError);
	if (parseError.error != QJsonParseError::NoError || !document.isObject())
		return nullptr;

	const QJsonObject root = document.object();
	const QJsonArray streams = root.value("streams").toArray();
	const QJsonObject videoStream = preferredStream(streams, "video");
	const QJsonObject audioStream = preferredStream(streams, "audio");
	const QJsonObject format = root.value("format").toObject();
	if (isStillImageFormat(format.value("format_name").toString())) {
		pendingProbeError = tr("Still images are not supported.");
		return nullptr;
	}
	Resolution resolution = { 0, 0 };
	double framerate = 0.;
	QTime videoLength;
	QTime audioLength(0, 0);
	double bitrate = 0.;
	double audioBitrate = 0.;
	CodecConfig codec;
	const bool hasVideo = !videoStream.isEmpty();
	const bool hasAudio = !audioStream.isEmpty();
	const double formatDuration = positiveJsonDouble(format, "duration");
	double formatBitrate = positiveJsonDouble(format, "bit_rate");

	if (hasVideo) {
		const QString codecName = videoStream.value("codec_name").toString();
		codec.videoCodec = VIDEO_CODEC::UNSUPPORTED_VIDEO;
		codec.name = codecName.isEmpty()
			? VIDEO_CODEC_STRINGS[VIDEO_CODEC::UNSUPPORTED_VIDEO]
			: codecName.toUpper();
		for (int i = 0; i < VIDEO_CODEC::UNSUPPORTED_VIDEO; ++i) {
			if (codecName.compare(VIDEO_CODEC_STRINGS[i], Qt::CaseInsensitive) == 0)
				codec = DefaultCodecs[static_cast<VIDEO_CODEC>(i)][HARDWARE_ACCELERATION::NONE];
		}

		resolution.width = videoStream.value("width").toInt();
		resolution.height = videoStream.value("height").toInt();
		const QString profile = videoStream.value("profile").toString();
		codec.profiles = { profile.isEmpty() ? "-" : profile };
		codec.profile = 0;
		framerate = frameRateFromJson(videoStream);
		videoLength = timeFromSeconds(durationFromJson(videoStream));
		if (!videoLength.isValid() && formatDuration > 0.)
			videoLength = timeFromSeconds(formatDuration);
		bitrate = positiveJsonDouble(videoStream, "bit_rate") / 1000000.;
	}
	else {
		codec.videoCodec = VIDEO_CODEC::UNSUPPORTED_VIDEO;
		codec.name = "Unsupported";
		codec.profiles = { "-" };
		codec.profile = 0;
	}

	if (hasAudio) {
		const QString codecName = audioStream.value("codec_name").toString();
		codec.audioCodec = AUDIO_CODEC::UNSUPPORTED_AUDIO;
		for (int i = 0; i < AUDIO_CODEC::UNSUPPORTED_AUDIO; ++i) {
			if (codecName.compare(AUDIO_CODEC_STRINGS[i], Qt::CaseInsensitive) == 0)
				codec.audioCodec = static_cast<AUDIO_CODEC>(i);
		}
		codec.audioCodecName = AUDIO_CODEC_STRINGS[codec.audioCodec];
		if (codec.audioCodec == AUDIO_CODEC::UNSUPPORTED_AUDIO && !codecName.isEmpty())
			codec.audioCodecName = codecName.toUpper();
		codec.audioBitrateIdx = 0;
		audioLength = timeFromSeconds(durationFromJson(audioStream));
		if (!audioLength.isValid() && formatDuration > 0.)
			audioLength = timeFromSeconds(formatDuration);
		audioBitrate = positiveJsonDouble(audioStream, "bit_rate") / 1000000.;
	}
	else {
		codec.audioCodec = AUDIO_CODEC::UNSUPPORTED_AUDIO;
		codec.audioCodecName = AUDIO_CODEC_STRINGS[AUDIO_CODEC::UNSUPPORTED_AUDIO];
		codec.audioBitrateIdx = 0;
	}

	if (formatBitrate <= 0. && formatDuration > 0.) {
		const qint64 fileSize = QFileInfo(path).size();
		if (fileSize > 0)
			formatBitrate = static_cast<double>(fileSize) * 8.0 / formatDuration;
	}
	const bool hasVideoBitrate = bitrate > 0.;
	const bool hasAudioBitrate = audioBitrate > 0.;
	if (hasVideo && !hasAudio && !hasVideoBitrate && formatBitrate > 0.)
		bitrate = formatBitrate / 1000000.0;
	if (hasAudio && !hasVideo && !hasAudioBitrate && formatBitrate > 0.)
		audioBitrate = formatBitrate / 1000000.0;
	if (hasVideo && hasAudio && formatBitrate > 0.) {
		if (!hasVideoBitrate && hasAudioBitrate)
			bitrate = std::max(0., formatBitrate - audioBitrate * 1000000.0) / 1000000.0;
		else if (hasVideoBitrate && !hasAudioBitrate)
			audioBitrate = std::max(0., formatBitrate - bitrate * 1000000.0) / 1000000.0;
	}
	if (!hasVideo && audioLength.isValid())
		videoLength = audioLength;

	return std::make_unique<Video>(Video {
		path, videoLength, resolution, framerate, codec, bitrate, audioBitrate, audioLength,
		hasVideo, hasAudio
	});
}

bool FileDropWidget::acceptMimeType(QMimeData const * mimeData)
{
	if (!mimeData->hasUrls() || mimeData->urls().isEmpty())
		return false;
	const QUrl url = mimeData->urls().first();
	if (!url.isLocalFile())
		return false;

	const QFileInfo info(url.toLocalFile());
	return info.exists() && info.isFile();
}

QString FileDropWidget::breakLines(QString str, int maxChars)
{
	if (maxChars < 0)
		return str;
	if (str.length() <= maxChars) {
		return str;
	}
	else {
		int length = str.length();
		QString newS = str;
		for (int i = maxChars; i < length; i += maxChars) {
			newS = newS.insert(i, "\n");
		}
		return newS;
	}
}
