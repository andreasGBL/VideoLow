#include "include/windowsizing.h"

#include <QApplication>
#include <QCursor>
#include <QScreen>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>
#include <algorithm>

namespace WindowSizing {
void makeScrollable(QWidget* host, QWidget* content, const QSize& contentSize)
{
	auto* scrollArea = new QScrollArea(host);
	scrollArea->setFrameShape(QFrame::NoFrame);
	scrollArea->setWidgetResizable(false);
	scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	content->setFixedSize(contentSize);
	scrollArea->setWidget(content);

	auto* layout = new QVBoxLayout(host);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);
	layout->addWidget(scrollArea);
}

void fitToScreen(QWidget* window, const QSize& contentSize)
{
	const bool isRefit = window->property("windowSizingRefit").toBool();
	QScreen* screen = isRefit && window->windowHandle()
		? window->windowHandle()->screen()
		: QApplication::screenAt(QCursor::pos());
	if (!screen)
		screen = QApplication::screenAt(QCursor::pos());
	if (!screen)
		screen = QApplication::primaryScreen();
	if (!screen)
		return;

	const QRect available = screen->availableGeometry();
	const QSize maximum(
		std::max(320, available.width() - 32),
		std::max(280, available.height() - 32));
	const QSize frameExtra = window->frameSize() - window->size();
	const QSize preferredSize = contentSize + frameExtra;
	const QSize target(
		std::min(preferredSize.width(), maximum.width()),
		std::min(preferredSize.height(), maximum.height()));

	window->resize(target);
	window->move(
		available.x() + (available.width() - target.width()) / 2,
		available.y() + (available.height() - target.height()) / 2);

	if (!isRefit) {
		window->setProperty("windowSizingRefit", true);
		QTimer::singleShot(0, window, [window, contentSize]() {
			fitToScreen(window, contentSize);
		});
	}
}
}
