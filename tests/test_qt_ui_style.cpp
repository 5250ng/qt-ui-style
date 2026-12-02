#include <QtUiStyle/BaseFramelessDialog.h>
#include <QtUiStyle/BaseFramelessWindow.h>
#include <QtUiStyle/StyleManager.h>
#include <QtUiStyle/StyledMessageBox.h>
#include <QtUiStyle/TitleBar.h>

#include <QApplication>
#include <QImage>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QStatusBar>
#include <QTest>
#include <QTimer>
#include <QVBoxLayout>

using namespace qt_ui_style;

class QtUiStyleTest : public QObject {
    Q_OBJECT

  private slots:
    void init() { StyleManager::instance().resetTitleBarStyle(); }

    void windowTitleStaysSynchronized() {
        BaseFramelessWindow window;
        window.setWindowTitle(QStringLiteral("Synchronized title"));
        auto *label = window.titleBar()->findChild<QLabel *>(
            QStringLiteral("qtUiStyleTitleLabel"));
        QVERIFY(label);
        QCOMPARE(label->text(), QStringLiteral("Synchronized title"));
    }

    void contentLayoutAcceptsWidgets() {
        BaseFramelessDialog dialog;
        auto *label = new QLabel(QStringLiteral("content"), &dialog);
        dialog.contentLayout()->addWidget(label);
        QCOMPARE(dialog.contentLayout()->indexOf(label), 0);
    }

    void dialogTitleHasUsableGeometryWithHiddenControls() {
        BaseFramelessDialog dialog;
        dialog.setWindowTitle(QStringLiteral("Dialog title"));
        dialog.resize(400, 200);
        dialog.show();
        QApplication::processEvents();

        auto *label = dialog.titleBar()->findChild<QLabel *>(
            QStringLiteral("qtUiStyleTitleLabel"));
        QVERIFY(label);
        QCOMPARE(label->text(), QStringLiteral("Dialog title"));
#ifdef Q_OS_MACOS
        QVERIFY(!dialog.windowFlags().testFlag(Qt::FramelessWindowHint));
        QVERIFY(dialog.titleBar()->isHidden());
        QCOMPARE(dialog.windowTitle(), QStringLiteral("Dialog title"));
        QCOMPARE(dialog.layout()->contentsMargins(), QMargins());
        dialog.setResizable(false);
        QApplication::processEvents();
        QCOMPARE(dialog.minimumSize(), dialog.maximumSize());
#else
        QVERIFY(dialog.windowFlags().testFlag(Qt::FramelessWindowHint));
        QVERIFY(label->width() > 0);
        auto *closeButton = dialog.titleBar()->findChild<QPushButton *>(
            QStringLiteral("qtUiStyleCloseButton"));
        QVERIFY(closeButton);
        QVERIFY(label->geometry().right() < closeButton->geometry().left());
#endif
    }

    void resizeCursorWorksOverStatusBar() {
        BaseFramelessWindow window;
        window.resize(500, 300);
        QStatusBar *statusBar = window.statusBar();
        statusBar->setSizeGripEnabled(false);
        window.show();
        QApplication::processEvents();

        QTest::mouseMove(statusBar, QPoint(statusBar->width() / 2,
                                           statusBar->height() - 1));
        QCOMPARE(statusBar->cursor().shape(), Qt::SizeVerCursor);
    }

    void sharedStyleUpdatesExistingTitleBars() {
        BaseFramelessWindow window;
        TitleBarStyle style;
        style.background = QColor(QStringLiteral("#112233"));
        style.foreground = QColor(QStringLiteral("#ddeeff"));

        QSignalSpy spy(&StyleManager::instance(), &StyleManager::titleBarStyleChanged);
        StyleManager::instance().setTitleBarStyle(style);

        QCOMPARE(spy.count(), 1);
        QCOMPARE(window.titleBar()->palette().color(QPalette::Window), style.background);
        QCOMPARE(window.titleBar()->palette().color(QPalette::ButtonText), style.foreground);
    }

    void restoreIconKeepsRearOutlineOutsideFrontWindow_data() {
        QTest::addColumn<qreal>("scale");
        QTest::newRow("standard") << qreal(1.0);
        QTest::newRow("fractional") << qreal(1.5);
        QTest::newRow("double") << qreal(2.0);
    }

    void restoreIconKeepsRearOutlineOutsideFrontWindow() {
        QFETCH(qreal, scale);
        TitleBar bar;
        bar.setMaximized(true);
        auto *button = bar.findChild<QPushButton *>(QStringLiteral("qtUiStyleMaximizeButton"));
        QVERIFY(button);
        QCOMPARE(button->accessibleName(), QStringLiteral("Restore"));

        const QPixmap pixmap = button->icon().pixmap(button->iconSize(), scale);
        QCOMPARE(pixmap.size(), button->iconSize() * scale);
        QCOMPARE(pixmap.devicePixelRatio(), scale);
        const QImage image = pixmap.toImage();
        // The rear left edge stops before the foreground window's interior.
        QCOMPARE(image.pixelColor(int(3 * scale), int(5 * scale)).alpha(), 0);
        QVERIFY(image.pixelColor(int(8.5 * scale), int(4.5 * scale)).alpha() > 0);
    }

    void dialogCloseButtonRejects() {
        BaseFramelessDialog dialog;
        QSignalSpy rejectedSpy(&dialog, &QDialog::rejected);
        auto *closeButton = dialog.titleBar()->findChild<QPushButton *>(
            QStringLiteral("qtUiStyleCloseButton"));
        QVERIFY(closeButton);
        closeButton->click();
        QCOMPARE(rejectedSpy.count(), 1);
    }

    void closedQuestionReturnsCancel() {
        QTimer::singleShot(0, []() {
            if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
                dialog->reject();
            }
        });
        QCOMPARE(StyledMessageBox::question(nullptr, QStringLiteral("Question"),
                                            QStringLiteral("Continue?")),
                 StyledMessageBox::Cancel);
    }
};

QTEST_MAIN(QtUiStyleTest)
#include "test_qt_ui_style.moc"
