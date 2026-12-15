#include "include/windowsizing.h"

#include <QApplication>
#include <QCursor>
#include <QScreen>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>
#include <algorithm>

#ifdef Q_OS_WIN
#include <dwmapi.h>
#include <windows.h>
#pragma comment(lib, "dwmapi")
#endif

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
	const QSize frameExtra = window->frameSize() - window->size();
	const QSize maximum(
		(std::max)(1, available.width() - frameExtra.width() - 32),
		(std::max)(1, available.height() - frameExtra.height() - 32));
	const QSize target = contentSize.boundedTo(maximum);

	window->resize(target);
	if (auto* scrollArea = window->findChild<QScrollArea*>()) {
		scrollArea->setGeometry(scrollArea->parentWidget()->contentsRect());
		scrollArea->show();
	}
	const QSize outerSize = window->frameSize();
	window->move(
		available.x() + (available.width() - outerSize.width()) / 2,
		available.y() + (available.height() - outerSize.height()) / 2);

	if (!isRefit) {
		window->setProperty("windowSizingRefit", true);
		QTimer::singleShot(0, window, [window, contentSize]() {
			fitToScreen(window, contentSize);
		});
	}
}

void applyDarkTitleBar(QWidget* window)
{
#ifdef Q_OS_WIN
	if (!window->windowHandle())
		return;

	HWND handle = reinterpret_cast<HWND>(window->windowHandle()->winId());
	const BOOL darkMode = TRUE;
	const COLORREF captionColor = RGB(17, 26, 40);
	const COLORREF textColor = RGB(235, 241, 248);

	const int useImmersiveDarkMode = 20;
	DwmSetWindowAttribute(handle, useImmersiveDarkMode, &darkMode, sizeof(darkMode));
	DwmSetWindowAttribute(handle, 35, &captionColor, sizeof(captionColor));
	DwmSetWindowAttribute(handle, 36, &textColor, sizeof(textColor));
#endif
}
}
