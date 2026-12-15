#include "include/loadingspinner.h"

#include <QPainter>
#include <QTimer>

LoadingSpinner::LoadingSpinner(QWidget* parent)
	: QWidget(parent)
	, timer(new QTimer(this))
{
	setAttribute(Qt::WA_TransparentForMouseEvents);
	setFixedSize(18, 18);
	hide();
	timer->setInterval(32);
	connect(timer, &QTimer::timeout, this, [this]() {
		angle = (angle + 24) % 360;
		update();
	});
}

void LoadingSpinner::start()
{
	show();
	timer->start();
	update();
}

void LoadingSpinner::stop()
{
	timer->stop();
	hide();
}

void LoadingSpinner::paintEvent(QPaintEvent*)
{
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing);
	painter.translate(width() / 2., height() / 2.);
	painter.rotate(angle);

	QPen pen(QColor(174, 188, 255), 2.5);
	pen.setCapStyle(Qt::RoundCap);
	painter.setPen(pen);
	painter.drawArc(QRectF(-6, -6, 12, 12), 25 * 16, 270 * 16);
}
