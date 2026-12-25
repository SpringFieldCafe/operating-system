#include <QApplication>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QScreen>
#include <QPixmap>
#include <QStyle>
#include <QLabel>
#include <QVBoxLayout>
#include <QDebug>
int main(int argc,char **argv){
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    bool found = QSystemTrayIcon::isSystemTrayAvailable();
    qInfo()<<"Qt"<<qVersion()<<"platform"<<app.platformName()<<"tray available"<<found;
    if(!found) return 2;
    QSystemTrayIcon tray(app.style()->standardIcon(QStyle::SP_DialogApplyButton));
    tray.setToolTip("Lab 1 - Qt tray check");
    tray.show();
    QWidget win;
    win.setWindowTitle("Lab 1   /   Linux display check");
    auto *layout=new QVBoxLayout(&win);
    layout->setContentsMargins(34,26,34,26);
    auto *l=new QLabel("Qt Widgets   /   Linux");
    auto *v=new QLabel(QString("Qt %1     •     X11 / xcb     •     tint2").arg(qVersion()));
    auto *state=new QLabel("Checking tray icon...");
    layout->addWidget(l); layout->addWidget(v);layout->addSpacing(20);layout->addWidget(state);
    win.setStyleSheet("QWidget {background:#172437;color:#f1f6ff;font: 17px sans-serif;}");
    l->setStyleSheet("font:bold 25px sans-serif;");
    state->setStyleSheet("color:#6ae5c1;font:bold 18px sans-serif;");
    win.resize(445,176);win.show();
    QTimer::singleShot(1200,[&]{
        auto geo=tray.geometry();
        qInfo()<<"Tray icon:"<<geo<<"visible"<<tray.isVisible();
        if(geo.isEmpty()||!tray.isVisible()){app.exit(3);return;}
        state->setText(QString("Tray icon detected    %1 × %2 px").arg(geo.width()).arg(geo.height()));
        QTimer::singleShot(350,[&]{
            bool saved=app.primaryScreen()->grabWindow(0).save("desktop.png");
            qInfo()<<"Desktop capture"<<saved;
            app.exit(saved?0:4);
        });
    });
    return app.exec();
}
