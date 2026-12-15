#pragma once

#include <QWidget>

class QTimer;

class LoadingSpinner : public QWidget
{
	Q_OBJECT

public:
	explicit LoadingSpinner(QWidget* parent = nullptr);
	void start();
	void stop();

protected:
	void paintEvent(QPaintEvent* event) override;

private:
	QTimer* timer;
	int angle = 0;
};
