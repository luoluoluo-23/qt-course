#pragma once
#include "style.h"
#include "controller.h"
#include "records.h"
#include "stats.h"
using namespace UiKit;

class Dashboard : public QWidget {
    Controller *control;
    QComboBox *site = selector();
    QTabWidget *tabs = new QTabWidget;
    Records *records[4];
    Stats *stats;
    QLabel *numbers[4], *summary = label("", "section"), *title = label("", "headline"),
                        *detail = label(""), *hint = label("", "hint"),
                        *status = label("正在等待柜机接入", "notice"), *recent = label("", "hint");
    QPushButton *cells[24], *open = button("远程开门", "primary");
    int chosen = 2;
    void launch() {
        QString path = QCoreApplication::applicationDirPath() + "/LockerSimulator.exe";
        if (!QProcess::startDetached(path, QStringList{}))
            QMessageBox::warning(this, "启动失败", "请先构建全部子工程，确保模拟器在管理端同一目录。");
    }
    void remote() {
        const int i = site->currentIndex(), k = chosen;
        bool ok = false;
        QString reason = QInputDialog::getText(this, "管理员开门",
                                               "请填写 " + boxId(i, k) + " 开门原因（将写入操作审计）",
                                               QLineEdit::Normal, "", &ok)
                             .trimmed();
        if (!ok)
            return;
        if (reason.isEmpty()) {
            QMessageBox::warning(this, "无法开门", "开门原因不能为空");
            return;
        }
        if (QMessageBox::question(this, "确认远程开门",
                                  station(i) + "  " + boxId(i, k) + "\n" + reason.left(100) +
                                      "\n确认向该柜机下发开门命令？",
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
        QString why = control->remote(i, k, reason);
        status->setText(why.isEmpty() ? "命令已发送，等待门磁上报" : why);
    }
    void home() {
        auto page = new QWidget;
        tabs->addTab(page, "柜机监控");
        auto col = new QVBoxLayout(page);
        col->setContentsMargins(0, 10, 0, 0);
        col->setSpacing(12);
        auto totals = row(col);
        int n = 0;
        for (QString name : {"在线柜机", "空闲格口 · 在线", "在柜包裹", "未恢复告警"}) {
            auto panel = card(totals, 1);
            auto line = row(panel);
            line->addWidget(label(name, "hint"));
            line->addStretch();
            line->addWidget(numbers[n++] = label("", "number"));
        }
        auto middle = row(col);
        col->setStretchFactor(middle, 1);
        auto left = card(middle, 7);
        auto right = card(middle, 3);
        auto head = row(left);
        head->addWidget(summary);
        head->addStretch();
        head->addWidget(site);
        auto grid = new QGridLayout;
        grid->setSpacing(9);
        left->addLayout(grid, 1);
        for (int k = 0; k < 24; k++) {
            auto b = cells[k] = button("");
            b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            b->setMinimumSize(72, 52);
            connect(b, &QPushButton::clicked, this, [this, k] {
                chosen = k;
                refresh();
            });
            grid->addWidget(b, k / 6, k % 6);
        }
        left->addWidget(
            label("S  小格  × 12       M  中格  × 8       L  大格  × 4      ·      选择格口查看实时详情",
                  "hint"));
        right->addWidget(title);
        right->addWidget(hint);
        right->addWidget(detail);
        right->addWidget(open);
        right->addSpacing(6);
        right->addWidget(label("最近事件", "section"));
        right->addWidget(recent);
        right->addStretch();
        detail->setWordWrap(true);
        detail->setTextInteractionFlags(Qt::TextSelectableByMouse);
        recent->setWordWrap(true);
        connect(site, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
        connect(open, &QPushButton::clicked, this, &Dashboard::remote);
    }
    void refresh() {
        int tab = tabs->currentIndex();
        if (tab > 0 && tab < 5) {
            records[tab - 1]->refresh();
            return;
        }
        if (tab == 5) {
            stats->refresh();
            return;
        }
        int i = site->currentIndex(), online = 0, free = 0, occupied = 0;
        for (const auto &s : control->sites) {
            if (s.ready)
                online++;
            for (int k = 0; k < 24; k++) {
                if (!s.tracking[k].isEmpty())
                    occupied++;
                else if (s.ready && s.active != k && s.items[k] == '0')
                    free++;
            }
        }
        numbers[0]->setText(QString::number(online) + " / 3");
        numbers[1]->setNum(free);
        numbers[2]->setNum(occupied);
        numbers[3]->setNum(control->store.one("SELECT count(*) FROM alarm WHERE cleared IS NULL").toInt());
        auto &s = control->sites[i];
        QString conn = s.ready ? "●  在线" : control->hub.online(i) ? "○  同步中" : "○  离线";
        summary->setText(QString(QChar('A' + i)) + " 柜    " + conn + "    ·    24 格");
        for (int k = 0; k < 24; ++k) {
            bool opened = s.active == k, empty = s.tracking[k].isEmpty(), warn = opened ? s.jam : s.late[k];
            QString state = opened      ? (s.jam ? "卡门" : "门开")
                            : empty     ? "空闲"
                            : s.late[k] ? "滞留"
                                        : "待取";
            QString bg = !s.ready ? "#edf1f4"
                         : warn   ? "#fcebd8"
                         : opened ? "#116966"
                         : empty  ? "#f5f7f9"
                                  : "#dceeed";
            QString fg = !s.ready ? "#72848f"
                         : warn   ? "#884707"
                         : opened ? "white"
                         : empty  ? "#526775"
                                  : "#155d5a";
            QString border = k == chosen ? "2px solid #106966" : "1px solid #e1e9ec";
            cells[k]->setText(boxId(i, k) + "    " + QString("SML").mid(sizeOfSlot(k), 1) + "\n" + state);
            cells[k]->setStyleSheet(QString("QPushButton{padding:2px;background:%1;color:%2;border:%3;font-"
                                            "weight:600;}QPushButton:hover{border:2px solid #3c9490;}")
                                        .arg(bg, fg, border));
            if (k == chosen) {
                title->setText(boxId(i, k) + "    ·    " + state);
                hint->setText(s.ready ? "最近状态上报  " + s.lastReport : "当前不可控，显示上次已知信息");
                QString desc = sizeText(sizeOfSlot(k)) + "格     " + (opened ? "门已开" : "门已关") +
                               "     " + (s.items[k] == '1' ? "有件" : "无件");
                if (s.lastReport.isEmpty())
                    desc = sizeText(sizeOfSlot(k)) + "格    ·    尚无传感器上报";
                detail->setText(
                    desc + "\n\n" +
                    (empty ? "暂无在柜订单" : "单号  " + s.tracking[k] + "\n入柜  " + s.stored[k]));
                open->setEnabled(s.ready && s.active < 0);
            }
        }
        QStringList items;
        auto q = control->store.query(
            "SELECT time,box,action FROM audit WHERE site=? ORDER BY rowid DESC LIMIT 3", {i});
        while (q.next()) {
            int k = q.value(1).toInt();
            items << q.value(0).toString().right(8) + "   " + (k < 0 ? "整柜" : boxId(i, k)) + "   " +
                         q.value(2).toString().left(10);
        }
        recent->setText(items.isEmpty() ? "等待设备事件" : items.join("\n\n"));
    }

  public:
    explicit Dashboard(Controller *c) : control(c) {
        setObjectName("root");
        setWindowTitle("智能快递柜状态监控与管理系统");
        resize(1160, 745);
        auto root = new QVBoxLayout(this);
        root->setContentsMargins(20, 16, 20, 14);
        root->setSpacing(8);
        auto top = new QFrame;
        top->setObjectName("top");
        root->addWidget(top);
        auto line = new QHBoxLayout(top);
        line->setContentsMargins(20, 10, 14, 10);
        line->addWidget(label("校园快递柜     /     运维工作台", "brand"));
        line->addStretch();
        auto start = button("启动模拟器");
        line->addWidget(start);
        connect(start, &QPushButton::clicked, this, &Dashboard::launch);
        root->addWidget(tabs, 1);
        home();
        int n = 0;
        for (QString name : {"包裹记录", "告警处理", "操作审计", "通信日志"}) {
            records[n] = new Records(c, n);
            tabs->addTab(records[n++], name);
        }
        stats = new Stats(c);
        tabs->addTab(stats, "业务统计");
        auto foot = row(root);
        foot->addWidget(status, 1);
        foot->addWidget(label("管理员   ·   本机 TCP  " + QString::number(serverPort()), "hint"));
        connect(tabs, &QTabWidget::currentChanged, this, [this] { refresh(); });
        connect(c, &Controller::changed, this, [this] { refresh(); });
        connect(c, &Controller::feedback, status, &QLabel::setText);
        connect(&c->hub, &Hub::trace, records[3], &Records::trace);
        connect(&c->hub, &Hub::status, this,
                [this](int i, bool on) { status->setText(station(i) + (on ? " 已连接" : " 已离线")); });
        refresh();
    }
    void startSimulator() { launch(); }
};
