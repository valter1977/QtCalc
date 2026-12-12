#ifndef LINENUMBEREDEDIT_H
#define LINENUMBEREDEDIT_H

#include <QPlainTextEdit>
#include <QWidget>
#include "EditorSettings.h"

class QKeyEvent;

class LineNumberedEdit : public QPlainTextEdit {
    Q_OBJECT

public:
    explicit LineNumberedEdit(QWidget *parent = nullptr);

    void applySettings();
    void setReadOnly(bool readOnly);
    void lineNumberAreaPaintEvent(QPaintEvent *event);
    int lineNumberAreaWidth();

signals:
    void returnPressed();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect &rect, int dy);

private:
    QWidget *m_lineNumberArea = nullptr;
    EditorSettings m_editorSettings;
};

class LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(LineNumberedEdit *editor) : QWidget(editor), m_editor(editor) {}

    QSize sizeHint() const override {
        return QSize(m_editor->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        m_editor->lineNumberAreaPaintEvent(event);
    }

private:
    LineNumberedEdit *m_editor;
};

#endif // LINENUMBEREDEDIT_H
