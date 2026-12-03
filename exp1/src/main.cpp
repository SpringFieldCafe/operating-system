#include "coast.h"
#include <QApplication>
#include <QButtonGroup>
#include <QCloseEvent>
#include <QFile>
#include <QFontDatabase>
#include <QMenu>
#include <QPushButton>
#include <QShortcut>
#include <QSocketNotifier>
#include <QSystemTrayIcon>
#include <algorithm>
#include <cerrno>
#include <iostream>
#include <system_error>
#include <sys/timerfd.h>
#include <unistd.h>

namespace {
constexpr int top = 60, bottom = top + Motion::height;
constexpr int windowHeight = bottom + 96;
constexpr auto ink = "#133745";
constexpr auto muted = "#53727c";

QFont uiFont(int size, bool bold = false, bool digits = false) {
    auto f = QApplication::font();
    if (digits) f.setFamily("DejaVu Sans");
    f.setPixelSize(size);
    f.setBold(bold);
    return f;
}

void label(QPainter &p, int x, int y, const QString &s, int size,
           QColor color, bool bold = false, bool digits = false) {
    p.setFont(uiFont(size, bold, digits));
    p.setPen(color);
    p.drawText(x, y, s);
}

QString durationText(Motion::I64 ns) {
    const auto tenths = ns / 100'000'000;
    return QString("%1:%2.%3").arg(tenths / 600, 2, 10, QChar('0'))
        .arg(tenths / 10 % 60, 2, 10, QChar('0')).arg(tenths % 10);
}

class Drive : public QWidget {
    Coast coast;
    Motion m;
    QSystemTrayIcon tray{Coast::icon(), this};
    QMenu menu;
    QPushButton *details;
    QFile log;
    int fd = -1;
    Motion::I64 lastSample = 0, lastTrayCheck = 0, hiddenAt = 0;
    bool trayReady = false, exiting = false;
    QString warning;

    void record(const char *event) {
        const auto r = tray.geometry();
        const QByteArray line = QByteArray(event) + ',' + QByteArray::number(m.elapsed) + ','
            + QByteArray::number(m.kmh()) + ',' + QByteArray::number(m.distance) + ','
            + QByteArray::number(m.laps()) + ',' + QByteArray::number(m.x(), 'f', 3) + ','
            + QByteArray::number(m.y(), 'f', 3) + ',' + QByteArray::number(m.ticks) + ','
            + QByteArray::number(m.callbacks) + ',' + QByteArray::number(m.paints) + ','
            + QByteArray::number(m.maxBatch) + ',' + QByteArray::number(m.hidden) + ','
            + QByteArray::number(m.background) + ',' + QByteArray::number(r.center().x()) + ','
            + QByteArray::number(r.center().y()) + '\n';
        if (log.write(line) != line.size() || !log.flush()) {
            qCritical("CSV write failed");
            QApplication::exit(2);
        }
    }

    void onTick() {
        std::uint64_t count;
        const ssize_t n = ::read(fd, &count, sizeof count);
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) return;
        if (n != sizeof count) {
            qCritical("timerfd read failed");
            QApplication::exit(3);
            return;
        }
        const auto previousLap = m.laps();
        m.advance(Motion::now());
        m.ticks += count;
        ++m.callbacks;
        m.maxBatch = std::max(m.maxBatch, count);
        if (previousLap != m.laps()) record("lap");
        if (m.elapsed - lastSample >= Motion::second / 10) {
            record("sample");
            lastSample = m.elapsed;
        }
        if (!m.hidden) {
            if (!isMinimized()) update();
            return;
        }
        if (m.elapsed - lastTrayCheck >= Motion::second / 5) {
            lastTrayCheck = m.elapsed;
            if (QSystemTrayIcon::isSystemTrayAvailable() && !tray.geometry().isEmpty()) {
                if (!trayReady) { trayReady = true; record("tray_ready"); }
                tray.setToolTip(QString("海岸公路 · %1 圈").arg(m.laps()));
            } else if (trayReady || m.elapsed - hiddenAt > Motion::second * 3) {
                warning = "托盘断开";
                restore();
            }
        }
    }

    void closeEvent(QCloseEvent *e) override {
        if (exiting) { e->accept(); return; }
        e->ignore();
        if (m.hidden) return;
        if (!QSystemTrayIcon::isSystemTrayAvailable()) {
            warning = "无托盘 · Ctrl+Q 退出";
            update();
            return;
        }
        warning.clear();
        m.advance(Motion::now());
        lastTrayCheck = hiddenAt = m.elapsed;
        m.hidden = true;
        trayReady = false;
        tray.show();
        hide();
        record("hide");
    }

    void restore() {
        if (!m.hidden) return;
        m.advance(Motion::now());
        m.hidden = false;
        tray.hide();
        showNormal();
        raise();
        activateWindow();
        record("restore");
    }

    void finish() {
        if (exiting) return;
        exiting = true;
        m.advance(Motion::now());
        record("exit");
        tray.hide();
        QApplication::quit();
    }

    void stats(QPainter &p) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(10, 45, 58, 242));
        p.drawRoundedRect(QRectF(840,top+14,256,137), 14, 14);
        int y = top+52;
        auto row = [&](const QString &title, const QString &value) {
            label(p, 862, y, title, 15, "#c3dfe2");
            p.setFont(uiFont(15, true, true));
            p.setPen(Qt::white);
            p.drawText(QRect(938, y-18, 136, 23), Qt::AlignRight|Qt::AlignVCenter, value);
            y += 34;
        };
        row("用时", durationText(m.elapsed));
        row("后台", durationText(m.background));
        row("圈数", QString::number(m.laps()));
    }

    void paintEvent(QPaintEvent *) override {
        ++m.paints;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#fffdf7"));
        p.drawPixmap(24, 11, 38, 38, windowIcon().pixmap(76, 76));
        label(p, 74, 38, "海岸公路", 22, ink, true);
        if (!warning.isEmpty()) label(p, 742, 36, warning, 14, "#aa3b24");
        p.save();
        p.translate(0,top);
        p.setClipRect(0,0,Motion::width,Motion::height);
        coast.draw(p, m);
        p.restore();
        if (details->isChecked()) stats(p);

        label(p, 28, bottom+55, "车速", 16, muted, true);
        auto metric = [&](int x, const QString &caption, const QString &value) {
            p.setPen(QColor("#dce4df"));
            p.drawLine(x-36, bottom+26, x-36, bottom+70);
            label(p, x, bottom+54, caption, 15, muted);
            label(p, x+80, bottom+56, value, 23, ink, true, true);
        };
        metric(571, "位置", QString("(%1, %2)").arg(qRound(m.x())).arg(qRound(m.y())));
        metric(883, "定时次数", QString::number(m.ticks));
    }

    QPushButton *button(const QString &name, int x, int y, int w, int h) {
        auto *b = new QPushButton(name, this);
        b->setGeometry(x,y,w,h);
        b->setCursor(Qt::PointingHandCursor);
        b->setFont(uiFont(15, true));
        return b;
    }

    void setupControls() {
        setStyleSheet(R"(
          QPushButton { border: 1px solid #d7e3df; border-radius: 9px; color: #214854; background: #f3f6f2; }
          QPushButton:hover { background:#dceee7; border-color:#84b7ae; }
          QPushButton:checked { background:#00766e; border-color:#00766e; color:white; }
          QPushButton:focus { border: 2px solid #68b6a8; }
          QPushButton#hide { border:none; background:transparent; color:#385765; }
          QPushButton#hide:hover { background:#ffe3d9; color:#b63924; }
        )");
        details = button("数据  ▾", 960, 12, 92, 36);
        details->setCheckable(true);
        connect(details, &QPushButton::toggled, this, [this](bool on) {
            details->setText(on ? "收起  ▴" : "数据  ▾");
            m.advance(Motion::now());
            record(on ? "details_on" : "details_off");
            update();
        });
        auto *hideButton = button("×", 1062, 11, 42, 38);
        hideButton->setObjectName("hide");
        hideButton->setAccessibleName("关闭到托盘");
        hideButton->setToolTip("转入托盘");
        hideButton->setFont(uiFont(26));
        connect(hideButton, &QPushButton::clicked, this, &QWidget::close);
        auto *group = new QButtonGroup(this);
        const QStringList gears{"0.5×", "1×", "1.5×", "2×"};
        for (int i=0; i<4; ++i) {
            auto *b = button(gears[i], 90+i*105, bottom+24, 96, 48);
            b->setFont(uiFont(16,true,true));
            group->addButton(b, i);
            b->setCheckable(true);
            b->setChecked(i==m.gear);
            b->setShortcut(QKeySequence(QString::number(i+1)));
        }
        connect(group, &QButtonGroup::idClicked, this, [this](int gear) {
            m.advance(Motion::now());
            m.gear = gear;
            record("speed");
            update();
        });
        new QShortcut(QKeySequence("Ctrl+Q"), this, [this]{ finish(); });
        new QShortcut(QKeySequence("D"), this, [this]{ details->click(); });

        menu.setStyleSheet(R"(
          QMenu { background:#fffdf7; color:#163a48; border:1px solid #b8cdc6; padding:5px; }
          QMenu::item { padding:8px 42px; border-radius:5px; }
          QMenu::item:selected { background:#00766e; color:white; }
        )");
        menu.addAction("恢复", this, [this]{ restore(); });
        menu.addAction("退出", this, [this]{ finish(); });
        connect(&menu, &QMenu::aboutToShow, this, [this]{
            m.advance(Motion::now());
            record("menu");
        });
        tray.setContextMenu(&menu);
        connect(&tray, &QSystemTrayIcon::activated, this, [this](auto reason){
            if (reason == QSystemTrayIcon::DoubleClick) restore();
        });
    }

public:
    explicit Drive(const QString &path) : log(path) {
        setWindowTitle("Coast Drive");
        setWindowIcon(Coast::icon());
        setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        setFixedSize(Motion::width, windowHeight);
        move(0, 0);
        setupControls();
        if (!log.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            throw std::runtime_error("Cannot create a new run CSV");
        log.write("event,elapsed_ns,kmh,distance_nm,laps,x,y,expirations,callbacks,paints,"
                  "max_batch,hidden,background_ns,tray_x,tray_y\n");
        fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
        if (fd < 0) throw std::system_error(errno, std::generic_category(), "timerfd_create");
        auto *notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
        connect(notifier, &QSocketNotifier::activated, this, [this]{ onTick(); });
        m.started = Motion::now();
        const itimerspec spec{{0,Motion::period}, {0,Motion::period}};
        if (timerfd_settime(fd, 0, &spec, nullptr) < 0)
            throw std::system_error(errno, std::generic_category(), "timerfd_settime");
        record("start");
    }
    ~Drive() override {
        if (fd >= 0) ::close(fd);
    }
};
}

int main(int argc, char **argv) {
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    if (argc != 2) { std::cerr << "Usage: coast NEW.csv\n"; return 1; }
    for (auto file : {"msyh.ttc","msyhbd.ttc"})
        QFontDatabase::addApplicationFont(QString("/mnt/c/Windows/Fonts/") + file);
    QFont ui;
    ui.setFamilies({"Microsoft YaHei", "Noto Sans CJK SC", "WenQuanYi Zen Hei", "DejaVu Sans"});
    ui.setPixelSize(16);
    app.setFont(ui);
    try {
        Drive drive(QString::fromLocal8Bit(argv[1]));
        drive.show();
        return app.exec();
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
