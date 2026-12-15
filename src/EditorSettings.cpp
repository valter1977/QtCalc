#include "EditorSettings.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QFontDatabase>
#include <QPalette>
#include <QSettings>

EditorSettings EditorSettings::load() {
	EditorSettings editorSettings;
	const QFont systemFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
	const QPalette systemPalette = QApplication::palette();
	const int systemFontSize = systemFont.pointSize() > 0 ? systemFont.pointSize() : 11;

	editorSettings.fontFamily = systemFont.family();
	editorSettings.fontSize = systemFontSize;
	editorSettings.backgroundColor = systemPalette.color(QPalette::Base);
	editorSettings.textColor = systemPalette.color(QPalette::Text);
	editorSettings.currentLineBackgroundColor = systemPalette.color(QPalette::Highlight);
	editorSettings.currentLineTextColor = systemPalette.color(QPalette::HighlightedText);

	QSettings settings;
	settings.beginGroup(QStringLiteral("Editor"));
	editorSettings.useSystemFont = settings.value(QStringLiteral("useSystemFont"), true).toBool();
	editorSettings.fontFamily = settings.value(QStringLiteral("fontFamily"), editorSettings.fontFamily).toString();
	editorSettings.fontSize = settings.value(QStringLiteral("fontSize"), systemFontSize).toInt();
	editorSettings.useSystemColors = settings.value(QStringLiteral("useSystemColors"), true).toBool();
	editorSettings.backgroundColor = settings.value(QStringLiteral("backgroundColor"), editorSettings.backgroundColor).value<QColor>();
	editorSettings.textColor = settings.value(QStringLiteral("textColor"), editorSettings.textColor).value<QColor>();
	editorSettings.useSystemHighlightColors = settings.value(QStringLiteral("useSystemHighlightColors"), true).toBool();
	editorSettings.currentLineBackgroundColor = settings.value(
		QStringLiteral("currentLineBackgroundColor"), editorSettings.currentLineBackgroundColor).value<QColor>();
	editorSettings.currentLineTextColor = settings.value(
		QStringLiteral("currentLineTextColor"), editorSettings.currentLineTextColor).value<QColor>();
	settings.endGroup();

	if (!editorSettings.backgroundColor.isValid()) {
		editorSettings.backgroundColor = systemPalette.color(QPalette::Base);
	}
	if (!editorSettings.textColor.isValid()) {
		editorSettings.textColor = systemPalette.color(QPalette::Text);
	}
	if (!editorSettings.currentLineBackgroundColor.isValid()) {
		editorSettings.currentLineBackgroundColor = systemPalette.color(QPalette::Highlight);
	}
	if (!editorSettings.currentLineTextColor.isValid()) {
		editorSettings.currentLineTextColor = systemPalette.color(QPalette::HighlightedText);
	}

	return editorSettings;
}

bool EditorSettings::save(QString *errorMessage) const {
	QSettings settings;
	settings.beginGroup(QStringLiteral("Editor"));
	settings.setValue(QStringLiteral("useSystemFont"), useSystemFont);
	settings.setValue(QStringLiteral("fontFamily"), fontFamily);
	settings.setValue(QStringLiteral("fontSize"), fontSize);
	settings.setValue(QStringLiteral("useSystemColors"), useSystemColors);
	settings.setValue(QStringLiteral("backgroundColor"), backgroundColor);
	settings.setValue(QStringLiteral("textColor"), textColor);
	settings.setValue(QStringLiteral("useSystemHighlightColors"), useSystemHighlightColors);
	settings.setValue(QStringLiteral("currentLineBackgroundColor"), currentLineBackgroundColor);
	settings.setValue(QStringLiteral("currentLineTextColor"), currentLineTextColor);
	settings.endGroup();
	settings.sync();

	if (settings.status() != QSettings::NoError) {
		if (errorMessage) {
			*errorMessage = QCoreApplication::translate(
				"EditorSettings", "The editor settings could not be saved.");
		}
		qWarning() << "Failed to save editor settings" << settings.fileName();
		return false;
	}
	return true;
}
