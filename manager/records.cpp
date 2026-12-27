#include "records.h"
using namespace UiKit;
Records::Records(Controller *c, int type) : control(c), kind(type) {
    auto shell = new QVBoxLayout(this);
    shell->setContentsMargins(0, 8, 0, 0);
    auto col = card(shell);
    const QList<QStringList> columns = {{"运单号", "柜机", "格口", "状态", "投件时间", "取件时间"},
                                        {"产生时间", "柜机", "格口", "告警类型", "处置状态", "恢复时间"},
                                        {"时间", "柜机", "格口", "操作者", "操作", "详情 / 请求编号"},
                                        {"时间", "柜机", "方向", "报文摘要"}};
    model.setHorizontalHeaderLabels(columns[kind]);
    filter.setSourceModel(&model);
    filter.setFilterKeyColumn(-1);
    filter.setFilterCaseSensitivity(Qt::CaseInsensitive);
    auto line = row(col);
    auto search = new QLineEdit;
    search->setPlaceholderText(kind == 0 ? "按运单号、柜机、日期或状态筛选" : "输入关键字筛选当前列表");
    line->addWidget(search, 1);
    connect(search, &QLineEdit::textChanged, &filter, &QSortFilterProxyModel::setFilterFixedString);
    showPulse->setParent(this);
    showPulse->hide();
    detail->setParent(this);
    detail->hide();
    if (kind == 1) {
        auto ack = button("确认所选告警", "primary");
        line->addWidget(ack);
        connect(ack, &QPushButton::clicked, this, [this] {
            int r = table->currentIndex().row();
            if (r < 0) {
                QMessageBox::information(this, "提示", "请先选中未确认的告警");
                return;
            }
            int id = filter.index(r, 0).data(Qt::UserRole).toInt();
            auto &db = control->store;
            auto q = db.query(
                "SELECT site,box,kind FROM alarm WHERE rowid=? AND ack IS NULL AND cleared IS NULL", {id});
            if (!q.next()) {
                QMessageBox::information(this, "提示", "该告警已确认或已恢复");
                return;
            }
            int i = q.value(0).toInt(), k = q.value(1).toInt();
            QString reason = q.value(2).toString();
            q.finish();
            db.query("UPDATE alarm SET ack=? WHERE rowid=?", {nowText(), id});
            db.audit(i, k, "管理员", "确认告警", reason);
            refresh();
        });
    }
    if (kind == 3) {
        line->addWidget(showPulse);
        showPulse->show();
        auto clear = button("清空视图");
        line->addWidget(clear);
        connect(clear, &QPushButton::clicked, this, [this] {
            model.removeRows(0, model.rowCount());
            detail->clear();
        });
    }
    auto csv = button("导出 CSV");
    line->addWidget(csv);
    connect(csv, &QPushButton::clicked, this, &Records::exportCsv);
    table->setModel(&filter);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(40);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setSortingEnabled(true);
    table->sortByColumn(-1, Qt::AscendingOrder);
    for (int j = 0; j < model.columnCount(); j++)
        table->setColumnWidth(j, QList<int>{185, 125, 80, 125, 185, 200}.value(j));
    col->addWidget(table, 1);
    if (kind == 3 || kind == 2) {
        detail->setReadOnly(true);
        detail->setMaximumHeight(135);
        detail->setPlaceholderText("选中一行查看完整内容");
        col->addWidget(detail);
        detail->show();
        connect(table->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
                [this](QModelIndex index) {
                    QString s = filter.index(index.row(), model.columnCount() - 1).data().toString();
                    auto doc = QJsonDocument::fromJson(s.toUtf8());
                    detail->setPlainText(doc.isNull() ? s : QString::fromUtf8(doc.toJson()));
                });
    }
    if (kind == 0)
        col->addWidget(label(
            "DEMO- 开头为初始化演示数据。DEMO-H 表示前六天的已取历史，其他记录来自实际模拟操作。", "hint"));
    if (kind == 1)
        col->addWidget(label("确认表示已读。设备恢复或包裹被取走后，相关告警才会解除。", "hint"));
    if (kind == 3)
        col->addWidget(
            label("保留最近 500 条脱敏报文，勾选后显示新收到的心跳。双向通信均按管理端视角记录。", "hint"));
}
void Records::add(QStringList cells, int key) {
    QList<QStandardItem *> items;
    for (auto text : cells) {
        auto item = new QStandardItem(text);
        item->setData(key, Qt::UserRole);
        items << item;
    }
    if (kind == 3)
        model.insertRow(0, items);
    else
        model.appendRow(items);
}
void Records::refresh() {
    if (kind == 3)
        return;
    int pos = table->verticalScrollBar()->value();
    int old = table->currentIndex().data(Qt::UserRole).toInt();
    model.removeRows(0, model.rowCount());
    detail->clear();
    const QStringList sql = {
        "SELECT rowid,site,box,tracking,stored,taken FROM parcel ORDER BY rowid DESC",
        "SELECT rowid,site,box,time,kind,ack,cleared FROM alarm ORDER BY cleared IS NOT NULL,rowid DESC",
        "SELECT rowid,site,box,time,actor,action,detail FROM audit ORDER BY rowid DESC LIMIT 2000"};
    auto q = control->store.query(sql[kind]);
    while (q.next()) {
        int key = q.value(0).toInt(), i = q.value(1).toInt(), k = q.value(2).toInt();
        auto str = [&](int j) { return q.value(j).toString(); };
        QString box = k < 0 ? "整柜" : boxId(i, k);
        if (kind == 0)
            add({str(3), station(i), box,
                 !str(5).isEmpty()           ? "已取件"
                 : control->sites[i].late[k] ? "滞留"
                                             : "待取件",
                 str(4), str(5)},
                key);
        if (kind == 1)
            add({str(3), station(i), box, str(4),
                 !str(6).isEmpty()  ? "已恢复"
                 : str(5).isEmpty() ? "待确认"
                                    : "已确认",
                 str(6)},
                key);
        if (kind == 2)
            add({str(3), station(i), box, str(4), str(5), str(6)}, key);
    }
    if (old)
        for (int r = 0; r < filter.rowCount(); ++r)
            if (filter.index(r, 0).data(Qt::UserRole).toInt() == old) {
                table->selectRow(r);
                break;
            }
    table->verticalScrollBar()->setValue(pos);
}
void Records::trace(int i, QString dir, QString msg) {
    if (!showPulse->isChecked() &&
        (msg.contains("\"type\":\"heartbeat\"") || msg.contains("\"type\":\"pong\"")))
        return;
    add({nowText(), station(i), dir, msg});
    if (model.rowCount() > 500)
        model.removeRow(500);
}
void Records::exportCsv() {
    QString path = QFileDialog::getSaveFileName(
        this, "导出当前筛选结果",
        "locker-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss") + ".csv", "CSV (*.csv)");
    if (path.isEmpty())
        return;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "导出失败", file.errorString());
        return;
    }
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out.setGenerateByteOrderMark(true);
    for (int r = -1; r < filter.rowCount(); ++r) {
        QStringList cells;
        for (int j = 0; j < filter.columnCount(); ++j) {
            QString s =
                (r < 0 ? filter.headerData(j, Qt::Horizontal) : filter.index(r, j).data()).toString();
            if (s.contains(QRegularExpression("^\\s*[=+@-]")))
                s.prepend('\'');
            cells << "\"" + s.replace("\"", "\"\"") + "\"";
        }
        out << cells.join(',') << "\r\n";
    }
    out.flush();
    if (out.status() != QTextStream::Ok || !file.commit())
        QMessageBox::warning(this, "导出失败", file.errorString());
    else
        QMessageBox::information(this, "已导出", QString("已导出 %1 条记录").arg(filter.rowCount()));
}
