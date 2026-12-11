#ifndef EDITORSETTINGS_H
#define EDITORSETTINGS_H

#include <QColor>
#include <QString>

struct EditorSettings {
	bool useSystemFont = true;
	QString fontFamily;
	int fontSize = 11;

	bool useSystemColors = true;
	QColor backgroundColor;
	QColor textColor;

	bool useSystemHighlightColors = true;
	QColor currentLineBackgroundColor;
	QColor currentLineTextColor;

	static EditorSettings load();
	bool save(QString *errorMessage = nullptr) const;
};

#endif // EDITORSETTINGS_H
