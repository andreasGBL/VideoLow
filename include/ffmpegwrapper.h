#pragma once

#include <QByteArray>
#include <QObject>

struct Resolution;
struct TrimSettings;
struct CodecConfig;
struct Resolution;
struct Video;
enum TRANSFORM_CONFIG;

class QTime;
class QString;

struct ExportSettings {
	double VideoMBitRate;
	double framerate;
	bool trimOnly;
	bool vertical;
	bool audioOnly;
	bool videoOnly;
	TRANSFORM_CONFIG transformConfig ;
};

class QProcess;

class FFMPEGWrapper : public QObject
{
	Q_OBJECT

public:
	explicit FFMPEGWrapper(QObject* parent = nullptr);
	~FFMPEGWrapper() override;
	bool exportFile(Video const & video, TrimSettings const & settings, Resolution const & res, CodecConfig const & codec, ExportSettings const & exports, bool hardwareAcceleration);
	bool isExporting() const;
	void cancelExport();
	QString lastStartError() const;

signals:
	void exportFinished(bool success, bool hardwareAcceleration, const QString& outputPath, bool cancelled, const QString& cancellationError);
	void exportProgressChanged(double percent);

private:
	QProcess* process;
	bool currentHardwareAcceleration = false;
	bool cancelRequested = false;
	QString currentOutputPath;
	QString startError;
	QByteArray progressBuffer;
	qint64 currentDurationMs = 0;
	double lastProgressPercent = -1.0;

	void readProgressOutput();
	QString getExportFilePath(QString const& filePath, bool audioOnly, const QString & audioFileType);

	QString getTrimString(QTime const & start, QTime const & end, Video const & video);
	QString getMBitRateString(double MBitRate);
	QString getFramerateFilter(double Framerate, double vidFramerate);
	QString getScaleFilterString(Resolution const & res, Resolution const & vidRes, int HardwareAcceleration, bool vertical);
	QString getTransformFilterString(TRANSFORM_CONFIG const& t_config, bool vertical);

	QString getVideoCodecString(CodecConfig const & codec, bool trimOnly);
	QString getAudioCodecString(const Video& video, const TrimSettings& settings, const CodecConfig& codec, const ExportSettings& exports);
	QString getHardwareAccelerationString(int HardwareAcceleration, bool usesScaleFilter);
	QString getInputFileString(QString const & filePath);
	QString getOutputFileString(QString const & filePath);

	QString toTimeString(QTime const & t);
	QString toDigits(int number, int digits);
};

