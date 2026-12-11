#pragma once

#include <QIconEngine>
#include <QString>
#include <QIcon>

class ThemedSvgIconEngine : public QIconEngine {
public:
    explicit ThemedSvgIconEngine(QString svgPath);

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override;
    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override;
    QIconEngine *clone() const override;

private:
    QString m_svgPath;
};

namespace ThemedIcon {
inline QIcon fromResource(const QString &path) {
    return QIcon(new ThemedSvgIconEngine(path));
}
}
