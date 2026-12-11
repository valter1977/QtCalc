#include <QApplication>
#include <QIcon>
#include <QProxyStyle>
#include <QStyle>
#include "MainWindow.h"
#include "ThemedSvgIconEngine.h"

namespace {
class QtCalcStyle : public QProxyStyle {
public:
    QIcon standardIcon(QStyle::StandardPixmap icon, const QStyleOption *option = nullptr,
                       const QWidget *widget = nullptr) const override {
        switch (icon) {
        case QStyle::SP_DialogOkButton:
        case QStyle::SP_DialogApplyButton:
        case QStyle::SP_DialogYesButton:
            return ThemedIcon::fromResource(QStringLiteral(":/icons/accept.svg"));
        case QStyle::SP_DialogCancelButton:
        case QStyle::SP_DialogCloseButton:
        case QStyle::SP_DialogNoButton:
        case QStyle::SP_DialogDiscardButton:
            return ThemedIcon::fromResource(QStringLiteral(":/icons/close.svg"));
        case QStyle::SP_DialogHelpButton:
            return ThemedIcon::fromResource(QStringLiteral(":/icons/help.svg"));
        default:
            return QProxyStyle::standardIcon(icon, option, widget);
        }
    }

    int pixelMetric(QStyle::PixelMetric metric, const QStyleOption *option = nullptr,
                    const QWidget *widget = nullptr) const override {
        const int baseMetric = QProxyStyle::pixelMetric(metric, option, widget);
        if (metric == QStyle::PM_ButtonMargin) {
            return baseMetric + 4;
        }
        return baseMetric;
    }

    int styleHint(QStyle::StyleHint hint, const QStyleOption *option = nullptr,
                  const QWidget *widget = nullptr,
                  QStyleHintReturn *returnData = nullptr) const override {
        if (hint == QStyle::SH_DialogButtonBox_ButtonsHaveIcons) {
            return 1;
        }
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
};
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle(new QtCalcStyle);
    app.setWindowIcon(ThemedIcon::fromResource(QStringLiteral(":/icons/calculator.svg")));

    QCoreApplication::setOrganizationName(QStringLiteral("QtCalc"));
    QCoreApplication::setApplicationName(QStringLiteral("QtCalc"));

    MainWindow window;
    window.show();

    return app.exec();
}
