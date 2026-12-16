#include "include/videolowstyle.h"

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

void VideoLowStyle::apply(QApplication& application)
{
	application.setStyle(QStyleFactory::create("Fusion"));

	QPalette palette;
	palette.setColor(QPalette::Window, QColor(17, 22, 31));
	palette.setColor(QPalette::WindowText, QColor(235, 241, 248));
	palette.setColor(QPalette::Base, QColor(13, 18, 26));
	palette.setColor(QPalette::AlternateBase, QColor(25, 32, 43));
	palette.setColor(QPalette::ToolTipBase, QColor(24, 31, 42));
	palette.setColor(QPalette::ToolTipText, QColor(235, 241, 248));
	palette.setColor(QPalette::Text, QColor(235, 241, 248));
	palette.setColor(QPalette::Button, QColor(30, 38, 51));
	palette.setColor(QPalette::ButtonText, QColor(235, 241, 248));
	palette.setColor(QPalette::BrightText, QColor(255, 255, 255));
	palette.setColor(QPalette::Highlight, QColor(95, 124, 255));
	palette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
	palette.setColor(QPalette::Link, QColor(116, 216, 255));
	palette.setColor(QPalette::Disabled, QPalette::Text, QColor(119, 128, 143));
	palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(119, 128, 143));
	application.setPalette(palette);

	application.setStyleSheet(R"QSS(
		QMainWindow, VideoCutWindow, QDialog {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
				stop:0 #0d1420, stop:0.55 #111a28, stop:1 #17172b);
			border-radius: 14px;
		}
		QWidget#centralwidget {
			background: transparent;
			border-radius: 14px;
		}
		QScrollArea {
			background: transparent;
			border: 0;
		}
		QScrollArea > QWidget > QWidget {
			background: transparent;
		}
		QLabel {
			color: #edf3fa;
			background: transparent;
		}
		QMenuBar {
			background: rgba(255, 255, 255, 12);
			border-bottom: 1px solid rgba(255, 255, 255, 22);
			padding: 1px 6px;
		}
		QMenuBar::item {
			padding: 2px 10px;
			border-radius: 7px;
		}
		QMenuBar::item:selected {
			background: rgba(95, 124, 255, 70);
		}
		QToolTip {
			color: #edf3fa;
			background: rgba(20, 27, 39, 245);
			border: 1px solid rgba(153, 173, 216, 70);
			border-radius: 8px;
		}
		QMenu {
			color: #dce5f0;
			background: rgba(18, 24, 34, 252);
			border: 1px solid rgba(153, 173, 216, 45);
			border-radius: 8px;
			padding: 3px;
		}
		QMenu::item {
			padding: 4px 18px 4px 8px;
			border-radius: 5px;
		}
		QMenu::item:selected {
			background: rgba(95, 124, 255, 70);
		}
		QStatusBar {
			background: rgba(9, 13, 20, 155);
			border-top: 1px solid rgba(255, 255, 255, 18);
		}
		QTabWidget::pane {
			background: rgba(255, 255, 255, 10);
			border: 1px solid rgba(255, 255, 255, 28);
			border-radius: 16px;
			padding: 8px;
			top: -1px;
		}
		QTabBar::tab {
			color: #aab6c6;
			background: rgba(255, 255, 255, 8);
			border: 1px solid transparent;
			border-bottom: 0;
			border-top-left-radius: 12px;
			border-top-right-radius: 12px;
			min-height: 18px;
			max-height: 20px;
			padding: 3px 14px;
			margin-right: 3px;
		}
		QTabBar::tab:selected {
			color: #ffffff;
			background: rgba(95, 124, 255, 58);
			border-color: rgba(139, 160, 255, 90);
		}
		QTabBar::tab:disabled {
			color: #626d7d;
			background: rgba(255, 255, 255, 4);
		}
		QPushButton {
			color: #f6f8fb;
			background: rgba(255, 255, 255, 13);
			border: 1px solid rgba(170, 188, 220, 45);
			border-radius: 12px;
			padding: 4px 10px;
			min-height: 18px;
			font-weight: 600;
		}
		QPushButton#H264_2, QPushButton#H264_4,
		QPushButton#H264_8, QPushButton#H264_16,
		QPushButton#HEVC_2, QPushButton#HEVC_4,
		QPushButton#HEVC_8, QPushButton#HEVC_16 {
			min-height: 14px;
			max-height: 24px;
			padding: 2px 8px;
			font-size: 10pt;
		}
		QPushButton:hover {
			background: rgba(95, 124, 255, 50);
			border-color: rgba(139, 160, 255, 140);
		}
		QPushButton:pressed {
			background: rgba(95, 124, 255, 90);
		}
		QPushButton:disabled {
			color: #657080;
			background: rgba(255, 255, 255, 5);
			border-color: rgba(255, 255, 255, 9);
		}
		QPushButton#ExportButton {
			color: #ffffff;
			background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
				stop:0 rgba(82, 112, 255, 235),
				stop:1 rgba(150, 92, 255, 235));
			border: 1px solid rgba(194, 202, 255, 100);
			min-height: 18px;
			max-height: 28px;
			padding: 3px 12px;
			font-weight: 700;
		}
		QPushButton#ExportButton:hover {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
				stop:0 #6f8aff, stop:1 #ad6dff);
		}
		QPushButton#ExportButton[cancelMode="true"] {
			color: #ffffff;
			background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
				stop:0 #c92f49, stop:1 #e25b3d);
			border-color: rgba(255, 180, 160, 150);
		}
		QPushButton#ExportButton[cancelMode="true"]:hover {
			background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
				stop:0 #df3854, stop:1 #f0764e);
		}
		QPushButton#ExportButton:disabled {
			color: #737d8d;
			background: rgba(255, 255, 255, 7);
			border-color: rgba(255, 255, 255, 12);
		}
		QComboBox, QSpinBox, QDoubleSpinBox, QTimeEdit, QLineEdit {
			color: #edf3fa;
			background: rgba(8, 13, 21, 145);
			border: 1px solid rgba(170, 188, 220, 42);
			border-radius: 10px;
			padding: 3px 8px;
			min-height: 16px;
			selection-background-color: #5f7cff;
		}
		QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus,
		QTimeEdit:focus, QLineEdit:focus {
			border-color: rgba(119, 148, 255, 210);
			background: rgba(16, 23, 35, 190);
		}
		QComboBox {
			padding: 3px 32px 3px 10px;
			background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
				stop:0 rgba(31, 40, 55, 235),
				stop:1 rgba(16, 23, 34, 235));
		}
		QComboBox:hover {
			border-color: rgba(139, 160, 255, 130);
			background: rgba(36, 46, 63, 245);
		}
		QComboBox:disabled {
			color: #687384;
			background: rgba(255, 255, 255, 5);
			border-color: rgba(255, 255, 255, 10);
		}
		QComboBox::drop-down {
			subcontrol-origin: padding;
			subcontrol-position: top right;
			width: 28px;
			border: none;
			border-left: 1px solid rgba(170, 188, 220, 24);
			border-top-right-radius: 9px;
			border-bottom-right-radius: 9px;
			background: rgba(255, 255, 255, 5);
		}
		QComboBox::down-arrow {
			width: 10px;
			height: 10px;
			image: url(:/icons/down.svg);
		}
		QComboBox::down-arrow:on {
			image: url(:/icons/down.svg);
		}
		QComboBox:on {
			border-color: #8098ff;
			background: rgba(30, 39, 57, 250);
		}
		QComboBox QAbstractItemView {
			color: #edf3fa;
			background: rgba(16, 22, 33, 252);
			border: 1px solid rgba(126, 151, 255, 95);
			border-radius: 10px;
			padding: 5px;
			outline: 0;
		}
		QComboBox QAbstractItemView::item {
			min-height: 24px;
			padding: 5px 10px;
			border-radius: 7px;
		}
		QComboBox QAbstractItemView::item:hover {
			background: rgba(95, 124, 255, 55);
		}
		QComboBox QAbstractItemView::item:selected {
			color: #ffffff;
			background: rgba(95, 124, 255, 145);
		}
		QSpinBox::up-button, QDoubleSpinBox::up-button, QTimeEdit::up-button,
		QSpinBox::down-button, QDoubleSpinBox::down-button, QTimeEdit::down-button {
			width: 22px;
			border: none;
			background: rgba(255, 255, 255, 5);
		}
		QSpinBox::up-button, QDoubleSpinBox::up-button, QTimeEdit::up-button {
			border-top-right-radius: 9px;
			border-bottom: 1px solid rgba(170, 188, 220, 18);
		}
		QSpinBox::down-button, QDoubleSpinBox::down-button, QTimeEdit::down-button {
			border-bottom-right-radius: 9px;
		}
		QSpinBox::up-arrow, QDoubleSpinBox::up-arrow, QTimeEdit::up-arrow {
			width: 10px;
			height: 10px;
			image: url(:/icons/up.svg);
		}
		QSpinBox::down-arrow, QDoubleSpinBox::down-arrow, QTimeEdit::down-arrow {
			width: 10px;
			height: 10px;
			image: url(:/icons/down.svg);
		}
		QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,
		QTimeEdit::up-button:hover, QSpinBox::down-button:hover,
		QDoubleSpinBox::down-button:hover, QTimeEdit::down-button:hover {
			background: rgba(95, 124, 255, 55);
		}
		QSpinBox::up-button:pressed, QDoubleSpinBox::up-button:pressed,
		QTimeEdit::up-button:pressed, QSpinBox::down-button:pressed,
		QDoubleSpinBox::down-button:pressed, QTimeEdit::down-button:pressed {
			background: rgba(95, 124, 255, 100);
		}
		QCheckBox {
			color: #dce5f0;
			spacing: 7px;
		}
		QCheckBox::indicator {
			width: 16px;
			height: 16px;
			border-radius: 5px;
			border: 1px solid rgba(173, 190, 220, 90);
			background: rgba(8, 13, 21, 160);
		}
		QCheckBox::indicator:checked {
			border-color: #8098ff;
			background: #5f7cff;
		}
		QSlider::groove:horizontal {
			height: 6px;
			border-radius: 3px;
			background: rgba(255, 255, 255, 18);
		}
		QSlider::sub-page:horizontal {
			border-radius: 3px;
			background: #5f7cff;
		}
		QSlider::handle:horizontal {
			width: 16px;
			height: 16px;
			margin: -6px 0;
			border-radius: 8px;
			background: #dfe6ff;
			border: 2px solid #5f7cff;
		}
		VideoCutWindow QSlider#VideoSlider {
			min-height: 18px;
			max-height: 18px;
		}
		VideoCutWindow QSlider#VideoSlider::groove:horizontal {
			height: 4px;
			border-radius: 2px;
		}
		VideoCutWindow QSlider#VideoSlider::handle:horizontal {
			width: 12px;
			height: 12px;
			margin: -4px 0;
			border-radius: 6px;
			border-width: 1px;
		}
		VideoCutWindow QSlider#VolumeSlider {
			min-height: 18px;
			max-height: 18px;
		}
		VideoCutWindow QPushButton#PlayPauseButton {
			min-width: 30px;
			max-width: 30px;
			min-height: 30px;
			max-height: 30px;
			padding: 2px;
		}
		VideoCutWindow QWidget#verticalLayoutWidget {
			background: transparent;
		}
		VideoCutWindow QPushButton#StartButton,
		VideoCutWindow QPushButton#EndButton {
			min-width: 30px;
			max-width: 30px;
			min-height: 30px;
			max-height: 30px;
			padding: 2px;
		}
		VideoCutWindow QTimeEdit#StartTimeEdit,
		VideoCutWindow QTimeEdit#EndTimeEdit {
			min-width: 96px;
		}
		VideoCutWindow QPushButton#confirmButton {
			min-width: 30px;
			max-width: 30px;
			min-height: 30px;
			max-height: 30px;
			padding: 2px;
			background: rgba(46, 204, 113, 38);
			border-color: rgba(87, 224, 146, 120);
		}
		VideoCutWindow QPushButton#confirmButton:hover {
			background: rgba(46, 204, 113, 82);
		}
		VideoCutWindow QPushButton#cancelButton {
			min-width: 30px;
			max-width: 30px;
			min-height: 30px;
			max-height: 30px;
			padding: 2px;
			background: rgba(255, 82, 104, 32);
			border-color: rgba(255, 118, 137, 105);
		}
		VideoCutWindow QPushButton#cancelButton:hover {
			background: rgba(255, 82, 104, 75);
		}
		QFrame#line, QFrame#line_2, QFrame#line_3,
		QFrame#line_4, QFrame#line_5 {
			color: rgba(255, 255, 255, 24);
		}
		FilePreviewWidget#PreviewLabel {
			background: rgba(4, 8, 14, 155);
			border: 1px solid rgba(151, 177, 220, 38);
			border-radius: 18px;
		}
		FileDropWidget#DropWidget {
			color: #9ba9bb;
			background: rgba(255, 255, 255, 9);
			border: 1px dashed rgba(151, 177, 220, 75);
			border-radius: 18px;
			padding: 18px;
		}
		FileDropWidget#DropWidget[dropsBlocked="false"]:hover {
			color: #edf3fa;
			background: rgba(95, 124, 255, 22);
			border-color: rgba(126, 151, 255, 155);
		}
		FileDropWidget#DropWidget[dropsBlocked="true"] {
			color: #8c96a6;
			background: rgba(255, 255, 255, 7);
			border-color: rgba(151, 177, 220, 30);
		}
		QLabel#ErrorLabel {
			color: #ff9eae;
			font-weight: 600;
		}
		QTextBrowser {
			color: #dce5f0;
			background: rgba(7, 11, 18, 110);
			border: 1px solid rgba(255, 255, 255, 20);
			border-radius: 14px;
			padding: 10px;
		}
		VideoPlayerWidget#PlayerWidget {
			background: #03060b;
			border: 1px solid rgba(151, 177, 220, 35);
			border-radius: 14px;
		}
	)QSS");
}
