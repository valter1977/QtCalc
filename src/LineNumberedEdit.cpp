#include "LineNumberedEdit.h"
#include <QApplication>
#include <QPainter>
#include <QPalette>
#include <QTextBlock>
#include <QFontDatabase>
#include <QKeyEvent>
#include <QFile>
#include <QTextStream>
#include <QHash>
#include <QStringConverter>

static QHash<QChar, QChar> loadCharacterSequences() {
    QHash<QChar, QChar> map;
    QString content;

    QFile file(QStringLiteral(":/CharacterSequences.txt"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        content = in.readAll();
    }

    QStringList lines = content.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        QString trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith('#')) {
            continue;
        }
        int commentIdx = trimmed.indexOf('#');
        if (commentIdx != -1) {
            trimmed = trimmed.left(commentIdx).trimmed();
        }
        if (trimmed.isEmpty()) continue;

        int len = trimmed.length();
        for (int i = 0; i < len; ++i) {
            QChar current = trimmed.at(i);
            QChar next = trimmed.at((i + 1) % len);
            map.insert(current, next);
        }
    }

    return map;
}

LineNumberedEdit::LineNumberedEdit(QWidget *parent) : QPlainTextEdit(parent) {
    m_lineNumberArea = new LineNumberArea(this);

    setLineWrapMode(QPlainTextEdit::NoWrap);
    applySettings();

    connect(this, &LineNumberedEdit::blockCountChanged, this, &LineNumberedEdit::updateLineNumberAreaWidth);
    connect(this, &LineNumberedEdit::updateRequest, this, &LineNumberedEdit::updateLineNumberArea);
    connect(this, &LineNumberedEdit::cursorPositionChanged, this, &LineNumberedEdit::highlightCurrentLine);
    connect(document(), &QTextDocument::contentsChanged, this, &LineNumberedEdit::highlightCurrentLine);

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

void LineNumberedEdit::setReadOnly(bool readOnly) {
    QPlainTextEdit::setReadOnly(readOnly);
    if (readOnly) {
        setExtraSelections({});
    } else {
        highlightCurrentLine();
    }
}

void LineNumberedEdit::applySettings() {
    m_editorSettings = EditorSettings::load();

    QFont editorFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    if (!m_editorSettings.useSystemFont) {
        editorFont.setFamily(m_editorSettings.fontFamily);
        editorFont.setPointSize(qBound(6, m_editorSettings.fontSize, 48));
    }
    setFont(editorFont);

    if (m_editorSettings.useSystemColors) {
        setPalette(QPalette());
    } else {
        QPalette editorPalette = QApplication::palette(this);
        editorPalette.setColor(QPalette::Base, m_editorSettings.backgroundColor);
        editorPalette.setColor(QPalette::AlternateBase, m_editorSettings.backgroundColor);
        editorPalette.setColor(QPalette::Text, m_editorSettings.textColor);
        editorPalette.setColor(QPalette::PlaceholderText, m_editorSettings.textColor);
        setPalette(editorPalette);
    }

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
    viewport()->update();
    m_lineNumberArea->update();
}

int LineNumberedEdit::lineNumberAreaWidth() {
    int digits = 1;
    int maxBlock = qMax(1, blockCount());
    while (maxBlock >= 10) {
        maxBlock /= 10;
        digits++;
    }

    int space = 10 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
    return space;
}

void LineNumberedEdit::updateLineNumberAreaWidth(int /* newBlockCount */) {
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void LineNumberedEdit::updateLineNumberArea(const QRect &rect, int dy) {
    if (dy) {
        m_lineNumberArea->scroll(0, dy);
    } else {
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());
    }

    if (rect.contains(viewport()->rect())) {
        updateLineNumberAreaWidth(0);
    }
}

void LineNumberedEdit::resizeEvent(QResizeEvent *e) {
    QPlainTextEdit::resizeEvent(e);

    QRect cr = contentsRect();
    m_lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void LineNumberedEdit::keyPressEvent(QKeyEvent *event) {
    if (!isReadOnly() && event->text() == QStringLiteral(":") &&
        !(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))) {
        QTextCursor cursor = textCursor();
        cursor.removeSelectedText();

        while (cursor.position() > 0) {
            QTextCursor previous(cursor);
            previous.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
            const QString character = previous.selectedText();
            if (character != QStringLiteral(" ") && character != QStringLiteral("\t")) {
                break;
            }
            cursor.deletePreviousChar();
        }

        while (cursor.position() < document()->characterCount() - 1) {
            QTextCursor next(cursor);
            next.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
            const QString character = next.selectedText();
            if (character != QStringLiteral(" ") && character != QStringLiteral("\t")) {
                break;
            }
            cursor.deleteChar();
        }

        cursor.insertText(QStringLiteral(" := "));
        setTextCursor(cursor);
        ensureCursorVisible();
        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (event->modifiers().testFlag(Qt::ShiftModifier)) {
            QTextCursor cursor = textCursor();
            cursor.insertBlock();
            setTextCursor(cursor);
            ensureCursorVisible();
            return;
        } else if (!(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))) {
            emit returnPressed();
            return;
        }
    } else if (event->key() == Qt::Key_G && (event->modifiers() & Qt::ControlModifier)) {
        if (!isReadOnly()) {
            static QHash<QChar, QChar> s_charMap = loadCharacterSequences();
            QTextCursor cursor = textCursor();
            int pos = cursor.position();
            if (pos > 0) {
                QTextCursor tempCursor(cursor);
                tempCursor.setPosition(pos);
                tempCursor.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
                QString prevCharStr = tempCursor.selectedText();
                if (!prevCharStr.isEmpty()) {
                    QChar ch = prevCharStr.at(0);
                    if (s_charMap.contains(ch)) {
                        QChar nextCh = s_charMap.value(ch);
                        tempCursor.insertText(QString(nextCh));
                        setTextCursor(tempCursor);
                        ensureCursorVisible();
                        event->accept();
                        return;
                    }
                }
            }
        }
        QPlainTextEdit::keyPressEvent(event);
        return;
    }
    QPlainTextEdit::keyPressEvent(event);
}

void LineNumberedEdit::highlightCurrentLine() {
    QList<QTextEdit::ExtraSelection> extraSelections;

    if (!isReadOnly() && !document()->isEmpty()) {
        QTextEdit::ExtraSelection selection;
        if (m_editorSettings.useSystemHighlightColors) {
            const QColor baseColor = palette().color(QPalette::Base);
            QColor lineColor = palette().color(QPalette::Highlight);
            if (baseColor.lightness() < 128) {
                lineColor.setAlpha(60);
            } else {
                lineColor = lineColor.lighter(180);
            }
            selection.format.setBackground(lineColor);
        } else {
            selection.format.setBackground(m_editorSettings.currentLineBackgroundColor);
            selection.format.setForeground(m_editorSettings.currentLineTextColor);
        }
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extraSelections.append(selection);
    }

    setExtraSelections(extraSelections);
}

void LineNumberedEdit::lineNumberAreaPaintEvent(QPaintEvent *event) {
    QPainter painter(m_lineNumberArea);
    QColor bgColor = palette().color(QPalette::AlternateBase);
    painter.fillRect(event->rect(), bgColor);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    QColor textColor = palette().color(QPalette::PlaceholderText);
    if (!textColor.isValid()) {
        textColor = palette().color(QPalette::Text);
        textColor.setAlpha(128);
    }
    painter.setPen(textColor);
    painter.setFont(font());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            QString number = QString::number(blockNumber + 1);
            painter.drawText(0, top, m_lineNumberArea->width() - 5, fontMetrics().height(),
                             Qt::AlignRight, number);
        }

        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        blockNumber++;
    }
}
