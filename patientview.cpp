#include "patientview.h"
#include "ui_patientview.h"

#include "idatabase.h"

#include <QHeaderView>
#include <QSqlError>
#include <QMessageBox>
#include <QPushButton>
#include <QStyledItemDelegate>

// 数据库里 SEX 存的是 0/1，表格里显示成 男/女
class SexDelegate : public QStyledItemDelegate
{
public:
    explicit SexDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    QString displayText(const QVariant &value, const QLocale &locale) const override
    {
        Q_UNUSED(locale)
        if (value.isNull())
            return QString();
        return value.toInt() == 0 ? QStringLiteral("男") : QStringLiteral("女");
    }
};

PatientView::PatientView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PatientView)
{
    ui->setupUi(this);

    // 患者表的模型放在 IDatabase 单例里，这个页面只是把它接到 tableView 上
    IDatabase &iDatabase = IDatabase::getInstance();
    if (iDatabase.initPatientModel()) {
        // 每次进来都清掉上一次的查找条件，否则列表会停在上次的筛选结果上
        iDatabase.searchPatient(QString());
        ui->tableView->setModel(iDatabase.patientTabModel);
        ui->tableView->setSelectionModel(iDatabase.thePatientSelection);
        ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);   //一次选中一行
        ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);  //只能选一行
        ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);    //不允许在表格里直接改
        ui->tableView->setAlternatingRowColors(true);                         //隔行变色
        ui->tableView->setItemDelegateForColumn(iDatabase.patientTabModel->fieldIndex("SEX"),
                                                new SexDelegate(ui->tableView)); //性别显示成男/女

        // 表头：最后一列填满剩余宽度、文字居中；行高稍微放大一点
        QHeaderView *header = ui->tableView->horizontalHeader();
        header->setDefaultAlignment(Qt::AlignCenter);
        header->setStretchLastSection(true);
        ui->tableView->verticalHeader()->setDefaultSectionSize(28);
        ui->tableView->setWordWrap(false);
        // 列宽固定下来，避免出现横向滚动条（编号是 UUID，给窄一点让它省略显示）
        const int widths[] = { 110, 155, 60, 46, 92, 46, 46, 108, 145 }; // 编号 身份证 姓名 性别 生日 身高 体重 手机 创建时间
        for (int c = 0; c < 9; ++c)
            ui->tableView->setColumnWidth(c, widths[c]);
        // AGE 在实验里没有维护（一直是空/0），列太挤就先不显示
        ui->tableView->setColumnHidden(iDatabase.patientTabModel->fieldIndex("AGE"), true);
    }

    connect(ui->btnSearch, &QPushButton::clicked, this, &PatientView::onSearchClicked);
    connect(ui->btnAdd, &QPushButton::clicked, this, &PatientView::onAddClicked);
    connect(ui->btnDelete, &QPushButton::clicked, this, &PatientView::onDeleteClicked);
    connect(ui->btnModify, &QPushButton::clicked, this, &PatientView::onModifyClicked);
}

PatientView::~PatientView()
{
    delete ui;
}

void PatientView::onSearchClicked()
{
    // 输入框提示的是「姓名 / 编号 / 身份证 / 手机号」，所以这四列都要参与模糊匹配，
    // 不然只按姓名查，编号和身份证会查不出东西。
    const QString key = ui->editSearch->text().trimmed();
    QString filter;
    if (!key.isEmpty()) {
        // 关键字里的单引号要转义，否则会把拼出来的 SQL 弄坏
        QString escaped = key;
        escaped.replace(QLatin1Char('\''), QLatin1String("''"));
        filter = QStringLiteral("ID like '%%1%' or ID_CARD like '%%1%'"
                                " or NAME like '%%1%' or MOBILEPHONE like '%%1%'")
                     .arg(escaped);
    }

    if (!IDatabase::getInstance().searchPatient(filter)) {
        QMessageBox::warning(this, QStringLiteral("查找"),
                             QStringLiteral("查询失败：") +
                                 IDatabase::getInstance().patientTabModel->lastError().text());
        return;
    }

    //查询没有结果时把状态说清楚，而不是留一张空表
    if (IDatabase::getInstance().patientTabModel->rowCount() == 0)
        QMessageBox::information(this, QStringLiteral("查找"),
                                 QStringLiteral("没有找到匹配的记录。"));
}

void PatientView::onAddClicked()
{
    // 先在模型末尾插入一条空记录（ID 和创建时间由 IDatabase 自动填），
    // 再把这一行的行号传给编辑页
    int row = IDatabase::getInstance().addNewPatient();
    emit goPatientEditView(row);
}

void PatientView::onDeleteClicked()
{
    // 没选中行就删，模型里 row 是 -1，什么都不会发生，这里先说清楚
    if (!IDatabase::getInstance().thePatientSelection->currentIndex().isValid()) {
        QMessageBox::information(this, QStringLiteral("删除"),
                                 QStringLiteral("请先在表格里选中要删除的一行。"));
        return;
    }

    const int row = IDatabase::getInstance().thePatientSelection->currentIndex().row();
    const QString name = IDatabase::getInstance()
                             .patientTabModel->record(row)
                             .value("NAME")
                             .toString();
    if (QMessageBox::question(this, QStringLiteral("删除"),
                              QStringLiteral("确定删除「%1」这条记录吗？").arg(name))
        != QMessageBox::Yes)
        return;

    if (!IDatabase::getInstance().deleteCurrentPatient())
        QMessageBox::warning(this, QStringLiteral("删除"),
                             QStringLiteral("删除失败：") +
                                 IDatabase::getInstance().patientTabModel->lastError().text());
}

void PatientView::onModifyClicked()
{
    // 修改当前选中的那一行
    QModelIndex curIndex = IDatabase::getInstance().thePatientSelection->currentIndex();
    if (!curIndex.isValid()) {
        QMessageBox::information(this, QStringLiteral("修改"),
                                 QStringLiteral("请先在表格里选中要修改的一行。"));
        return;
    }
    emit goPatientEditView(curIndex.row());
}
