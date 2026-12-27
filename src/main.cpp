#include <QApplication>
#include <QIcon>
#include <QMessageBox>
#include <QProxyStyle>
#include <QSettings>
#include <QStyle>
#include <QTranslator>
#include "AppMetadata.h"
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

    QIcon appIcon;
    appIcon.addFile(QStringLiteral(":/icons/QtCalc_16.png"));
    appIcon.addFile(QStringLiteral(":/icons/QtCalc_32.png"));
    appIcon.addFile(QStringLiteral(":/icons/QtCalc_48.png"));
    appIcon.addFile(QStringLiteral(":/icons/QtCalc.png"));
    app.setWindowIcon(appIcon);

    QCoreApplication::setOrganizationName(QString::fromUtf8(AppMetadata::organizationName));
    QCoreApplication::setApplicationName(QString::fromUtf8(AppMetadata::name));
    QGuiApplication::setDesktopFileName(QString::fromUtf8(AppMetadata::name));
    QCoreApplication::setApplicationVersion(QString::fromUtf8(AppMetadata::version));

    QSettings settings;
    const QString language = settings.value(QStringLiteral("language"), QStringLiteral("en")).toString();
    app.setProperty("language", language);
    QTranslator translator;
    if (language == QStringLiteral("et")) {
        if (!translator.load(QStringLiteral(":/i18n/qtcalc_et.qm"))) {
            QMessageBox::critical(nullptr, QStringLiteral("QtCalc"),
                QStringLiteral("The Estonian translation catalog could not be loaded."));
            return 1;
        }
        app.installTranslator(&translator);
    }

    MainWindow window;
    window.show();

    return app.exec();
}
