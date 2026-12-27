#include "stats.h"
using namespace UiKit;
Stats::Stats(Controller *c) : control(c) {
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 22, 24, 20);
    auto title = row(layout);
    title->addWidget(label("格口利用率与近七日业务量", "section"));
    title->addStretch();
    auto save = button("导出统计 CSV");
    title->addWidget(save);
    connect(save, &QPushButton::clicked, this, &Stats::exportData);
    layout->addStretch();
    layout->addWidget(label(
        "利用率按未取订单数 ÷ 24 计算，离线站点沿用账面数据。投取件按本机日期统计，包含初始化演示订单。",
        "hint"));
}
void Stats::refresh() {
    auto &db = control->store;
    for (int i = 0; i < 3; ++i)
        used[i] = db.one("SELECT count(*) FROM parcel WHERE taken IS NULL AND site=?", {i}).toInt();
    for (int j = 0; j < 7; ++j) {
        days[j] = QDate::currentDate().addDays(j - 6).toString(Qt::ISODate);
        delivered[j] = db.one("SELECT count(*) FROM parcel WHERE substr(stored,1,10)=?", {days[j]}).toInt();
        picked[j] = db.one("SELECT count(*) FROM parcel WHERE substr(taken,1,10)=?", {days[j]}).toInt();
    }
    update();
}
void Stats::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(Qt::white);
    p.drawRoundedRect(rect().adjusted(0, 8, 0, 0), 12, 12);
    QColor green("#116966"), blue("#527990"), ink("#1b384c"), light("#e6eef2");
    int span = (width() - 48) / 3;
    for (int i = 0; i < 3; ++i) {
        int x = 24 + i * span;
        p.setPen(ink);
        p.drawText(x, 103,
                   station(i) +
                       QString("     %1 / 24     %2%").arg(used[i]).arg(100. * used[i] / 24, 0, 'f', 1));
        p.fillRect(x, 119, span - 28, 10, light);
        p.fillRect(x, 119, (span - 28) * used[i] / 24, 10, green);
    }
    p.setPen(green);
    p.drawText(24, 177, "■  投件");
    p.setPen(blue);
    p.drawText(110, 177, "■  取件");
    int base = height() - 82, peak = 1, step = (width() - 56) / 7;
    for (int j = 0; j < 7; ++j)
        peak = qMax(peak, qMax(delivered[j], picked[j]));
    p.fillRect(25, base, width() - 50, 1, light);
    for (int j = 0; j < 7; ++j) {
        int x = 28 + step * j + step / 2;
        for (int t = 0; t < 2; ++t) {
            int val = t ? picked[j] : delivered[j], h = qMax(0, base - 215) * val / peak,
                left = x + (t ? 3 : -30);
            p.fillRect(left, base - h, 27, h, t ? blue : green);
            p.setPen(ink);
            p.drawText(QRect(left - 10, base - h - 25, 47, 22), Qt::AlignCenter, QString::number(val));
        }
        p.drawText(QRect(x - 45, base + 8, 90, 22), Qt::AlignCenter, days[j].right(5));
    }
}
void Stats::exportData() {
    QString path = QFileDialog::getSaveFileName(this, "导出统计", "locker-statistics.csv", "CSV (*.csv)");
    if (path.isEmpty())
        return;
    QString text = "日期,投件,取件\r\n";
    for (int j = 0; j < 7; ++j)
        text += QString("%1,%2,%3\r\n").arg(days[j]).arg(delivered[j]).arg(picked[j]);
    text += "\r\n站点,在柜,利用率\r\n";
    for (int i = 0; i < 3; ++i)
        text += QString("%1,%2,%3%\r\n").arg(station(i)).arg(used[i]).arg(100. * used[i] / 24, 0, 'f', 1);
    QSaveFile out(path);
    QByteArray bytes = QByteArray::fromHex("efbbbf") + text.toUtf8();
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit())
        QMessageBox::warning(this, "导出失败", out.errorString());
    else
        QMessageBox::information(this, "导出完成", "已保存七日业务量和各站点利用率");
}
