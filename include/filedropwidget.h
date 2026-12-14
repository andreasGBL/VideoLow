#pragma once

#include <QLabel>
#include <memory>
class VideoLowWindow;

struct Video;

class QString;
class QMimeData;
class QProcess;

class FileDropWidget : public QLabel
{
	Q_OBJECT
public:
	explicit FileDropWidget(QWidget * parent = nullptr);
	~FileDropWidget() override;
	void setPreviewLabelPointer(QLabel * preview)
	{
		previewLabel = preview;
	}
	void passDropEvent(QDropEvent * event)
	{
		dropEvent(event);
	}
public slots:
	void clear();

signals:
	void newVideoFileDropped(Video const & video);
	void mediaAnalysisFailed();

protected:
	void dragEnterEvent(QDragEnterEvent * event) override;
	void dragMoveEvent(QDragMoveEvent * event) override;
	void dragLeaveEvent(QDragLeaveEvent * event) override;
	void dropEvent(QDropEvent * event) override;

	bool acceptMimeType(QMimeData const * mimeData);

private:
	bool hasDrop = false;
	QProcess* probeProcess;
	QProcess* thumbnailProcess;
	QString pendingPath;
	QString pendingProbeError;
	QString pendingThumbnailPath;
	std::unique_ptr<Video> pendingVideo;

	QString breakLines(QString str, int maxChars);
	QLabel * previewLabel;
	void probeFinished(int exitCode);
	void thumbnailFinished(int exitCode);
	void analysisFailed(const QString& message);
	void finishImport();
	void removePendingThumbnail();
	void setPreviewMessage(const QString& message, bool audioOnly = false);
	std::unique_ptr<Video> parseProbeOutput(const QString& path, const QByteArray& probe);
};

