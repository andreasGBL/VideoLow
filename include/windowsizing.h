#pragma once

#include <QSize>

class QWidget;

namespace WindowSizing {
void makeScrollable(QWidget* host, QWidget* content, const QSize& contentSize);
void fitToScreen(QWidget* window, const QSize& contentSize);
void applyDarkTitleBar(QWidget* window);
}
