#include "ThemedSvgIconEngine.h"
#include <QSvgRenderer>
#include <QPainter>
#include <QApplication>
#include <QPalette>
#include <QPixmap>
#include <QFile>

ThemedSvgIconEngine::ThemedSvgIconEngine(QString svgPath)
    : m_svgPath(std::move(svgPath)) {}

QIconEngine *ThemedSvgIconEngine::clone() const {
    return new ThemedSvgIconEngine(m_svgPath);
}

QPixmap ThemedSvgIconEngine::pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) {
    QSize actualSize = size;
    if (actualSize.isEmpty()) {
        actualSize = QSize(32, 32);
    }
    QPixmap pm(actualSize);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    paint(&p, QRect(QPoint(0, 0), actualSize), mode, state);
    return pm;
}

void ThemedSvgIconEngine::paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) {
    if (rect.isEmpty() || !painter || !painter->isActive())
        return;

    // Determine target color from current palette
    QPalette palette = QApplication::palette();
    QColor color;

    if (state & QIcon::State::On) {
        color = palette.color(QPalette::Active, QPalette::Highlight);
    } else {
        switch (mode) {
        case QIcon::Disabled:
            color = palette.color(QPalette::Disabled, QPalette::ButtonText);
            if (!color.isValid())
                color = palette.color(QPalette::Disabled, QPalette::WindowText);
            break;
        case QIcon::Active:
            color = palette.color(QPalette::Active, QPalette::ButtonText);
            if (!color.isValid())
                color = palette.color(QPalette::Active, QPalette::WindowText);
            break;
        case QIcon::Normal:
        default:
            color = palette.color(QPalette::ButtonText);
            if (!color.isValid())
                color = palette.color(QPalette::WindowText);
            break;
        }
    }

    if (!color.isValid()) {
        color = Qt::black;
    }

    // Adjust opacity for disabled state
    if (mode == QIcon::Disabled) {
        color.setAlpha(128);
    }

    // Render SVG at target size
    QSize targetSize = rect.size();
    if (targetSize.isEmpty()) {
        targetSize = QSize(32, 32);
    }

    QFile file(m_svgPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Failed to open SVG resource:" << m_svgPath;
        return;
    }
    const QByteArray svgData = file.readAll();

    QSvgRenderer renderer(svgData);
    if (!renderer.isValid())
        return;

    QPixmap sourcePixmap(targetSize);
    sourcePixmap.fill(Qt::transparent);
    QPainter svgPainter(&sourcePixmap);
    renderer.render(&svgPainter);
    svgPainter.end();

    // Tint the rendered SVG with the target color
    QPixmap tinted(targetSize);
    tinted.fill(Qt::transparent);
    QPainter tintPainter(&tinted);
    tintPainter.drawPixmap(0, 0, sourcePixmap);
    tintPainter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    tintPainter.fillRect(tinted.rect(), color);
    tintPainter.end();

    // Draw the tinted pixmap onto the target painter
    painter->drawPixmap(rect.topLeft(), tinted);
}
