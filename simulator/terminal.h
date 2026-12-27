#pragma once
#include "style.h"
#include "cabinet.h"
using namespace UiKit;
class Terminal : public QWidget {
    Cabinet *cabs[3];
    QComboBox *site = selector(), *size = new QComboBox;
    QLineEdit *pin = new QLineEdit, *tracking = new QLineEdit;
    QLabel *status = label("", "notice"), *detail = label("", "headline"), *state = label("", "hint"),
           *count = label("", "number"), *notice = label("", "notice"), *linkLabel = label("", "hint");
    QPushButton *verify = button("验证并开门", "primary"), *deposit = button("快递员登录并投件", "primary"),
                *moveButton = button("取出包裹", "primary"), *closeButton = button("关闭柜门"),
                *toggle = button("模拟掉线"), *instant = button("立即模拟超时"),
                *bad = button("发送非法报文");
    QCheckBox *jam = new QCheckBox("下次关门模拟卡门"), *drop = new QCheckBox("丢弃下一次开门命令"),
              *pause = new QCheckBox("暂停心跳");
    QTabWidget *tabs = new QTabWidget;
    Cabinet *current() const { return cabs[site->currentIndex()]; }
    void updateTime() {
        auto c = current();
        count->setText(c->active < 0 ? "门已关闭"
                       : c->jam      ? "卡门告警"
                                     : QString::number(c->remaining()) + " 秒后自动关门");
    }
    void refresh() {
        auto c = current();
        bool opened = c->active >= 0 && c->active < 24 && c->items.size() == 24;
        bool enabled = c->ready && !opened;
        verify->setEnabled(enabled);
        deposit->setEnabled(enabled);
        linkLabel->setText(c->ready ? "●  已同步" : c->peer.enabled ? "○  等待连接或同步" : "○  已断开");
        status->setText(c->info);
        notice->setText(c->notice.isEmpty() ? "模拟通知区  ·  投件关门后显示取件码" : c->notice);
        updateTime();
        detail->setText(opened ? boxId(c->peer.id, c->active) + "   ·   " +
                                     sizeText(sizeOfSlot(c->active)) + "格"
                               : "暂无打开的柜门");
        bool item = opened && c->items[c->active] == '1';
        state->setText(opened ? (item ? "有件传感器  ·  已检测到包裹" : "有件传感器  ·  未检测到包裹")
                              : "办理取件或投件后，在此模拟真实柜门");
        bool putting = c->mode == "deposit";
        moveButton->setText(putting ? "放入包裹" : "取出包裹");
        moveButton->setEnabled(opened && !c->jam && (putting ? !item : item));
        closeButton->setText(c->jam ? "排障并关门" : "关闭柜门");
        closeButton->setEnabled(opened);
        instant->setEnabled(opened && !c->jam);
        toggle->setText(c->peer.enabled ? "模拟掉线" : "恢复连接");
        bad->setEnabled(c->peer.online);
        jam->setChecked(c->blockNext);
        drop->setChecked(c->dropNext);
        pause->setChecked(!c->peer.heartbeat);
    }
    QVBoxLayout *page(QString name) {
        auto w = new QWidget;
        tabs->addTab(w, name);
        auto col = new QVBoxLayout(w);
        col->setContentsMargins(0, 12, 0, 0);
        return col;
    }

  public:
    Terminal() {
        setObjectName("root");
        setWindowTitle("校园快递柜  |  柜机模拟器");
        resize(730, 690);
        auto root = new QVBoxLayout(this);
        root->setContentsMargins(20, 18, 20, 18);
        root->setSpacing(12);
        auto bar = row(root);
        bar->addWidget(label("柜机模拟器", "headline"));
        bar->addStretch();
        bar->addWidget(linkLabel);
        bar->addWidget(site);
        auto ops = card(root);
        ops->addWidget(tabs);
        auto pickup = page("收件人取件");
        pickup->addWidget(label("请输入当前柜机的 6 位取件码", "hint"));
        pin->setObjectName("pin");
        pin->setPlaceholderText("000000");
        pin->setMaxLength(6);
        pin->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{6}"), pin));
        auto input = row(pickup);
        input->addWidget(pin, 1);
        input->addWidget(verify);
        auto courier = page("快递员投件");
        courier->addWidget(label("按包裹大小自动分配最小合适格口。每次投件需要快递员验证。", "hint"));
        auto send = row(courier);
        tracking->setPlaceholderText("输入运单号，如 SF10086");
        tracking->setMaxLength(30);
        size->addItems({"小件", "中件", "大件"});
        send->addWidget(tracking, 1);
        send->addWidget(size);
        send->addWidget(deposit);
        auto debug = page("故障模拟");
        auto checks = row(debug);
        checks->addWidget(jam);
        checks->addWidget(drop);
        checks->addWidget(pause);
        checks->addStretch();
        auto actions = row(debug);
        actions->addWidget(toggle);
        actions->addWidget(instant);
        actions->addWidget(bad);
        actions->addStretch();
        ops->addWidget(status);
        status->setWordWrap(true);
        auto physical = card(root);
        auto top = row(physical);
        top->addWidget(detail);
        top->addStretch();
        top->addWidget(count);
        physical->addWidget(state);
        auto moveRow = row(physical);
        moveRow->addWidget(moveButton);
        moveRow->addWidget(closeButton);
        auto inbox = card(root);
        auto inboxTop = row(inbox);
        inboxTop->addWidget(label("模拟通知", "section"));
        inboxTop->addStretch();
        auto clear = button("清除显示");
        inboxTop->addWidget(clear);
        notice->setWordWrap(true);
        inbox->addWidget(notice);
        root->addStretch();
        root->addWidget(label("演示数据  ·  东门驿站 A03 初始取件码 582314  ·  本机独立 TCP 连接", "hint"));
        for (int i = 0; i < 3; ++i) {
            cabs[i] = new Cabinet(i, dataRoot(), this);
            connect(cabs[i], &Cabinet::changed, this, [this, i] {
                if (site->currentIndex() == i)
                    refresh();
            });
        }
        connect(site, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
            pin->clear();
            refresh();
        });
        connect(pin, &QLineEdit::returnPressed, verify, &QPushButton::click);
        connect(verify, &QPushButton::clicked, this, [this] {
            if (pin->text().size() != 6) {
                status->setText("请输入 6 位数字");
                return;
            }
            current()->submit("pickup", {{"code", pin->text()}});
            pin->clear();
        });
        connect(deposit, &QPushButton::clicked, this, [this] {
            if (tracking->text().trimmed().isEmpty()) {
                status->setText("请填写运单号");
                return;
            }
            if (login(this, false))
                current()->submit("deposit",
                                  {{"tracking", tracking->text()}, {"size", size->currentIndex()}});
        });
        connect(moveButton, &QPushButton::clicked, this, [this] { current()->moveItem(); });
        connect(closeButton, &QPushButton::clicked, this, [this] { current()->closeDoor(); });
        connect(clear, &QPushButton::clicked, this, [this] {
            current()->notice.clear();
            refresh();
        });
        connect(jam, &QCheckBox::clicked, this, [this](bool checked) { current()->blockNext = checked; });
        connect(drop, &QCheckBox::clicked, this, [this](bool checked) { current()->dropNext = checked; });
        connect(pause, &QCheckBox::clicked, this,
                [this](bool checked) { current()->peer.heartbeat = !checked; });
        connect(toggle, &QPushButton::clicked, this, [this] {
            current()->peer.enable(!current()->peer.enabled);
            refresh();
        });
        connect(instant, &QPushButton::clicked, this, [this] { current()->closeDoor(true); });
        connect(bad, &QPushButton::clicked, this, [this] {
            current()->peer.socket.write("{bad payload}\n");
            status->setText("已发送非法 JSON，请在管理端通信日志查看拒绝记录");
        });
        auto tick = new QTimer(this);
        connect(tick, &QTimer::timeout, this, &Terminal::updateTime);
        tick->start(250);
        refresh();
    }
};
