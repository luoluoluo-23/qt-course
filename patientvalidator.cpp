#include "patientvalidator.h"

#include <QDate>

namespace PatientValidator {

bool isValidName(const QString &name, QString *error)
{
    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()) {
        if (error) *error = QStringLiteral("姓名不能为空。");
        return false;
    }
    if (trimmed.size() < 2 || trimmed.size() > 20) {
        if (error) *error = QStringLiteral("姓名的长度应该是 2~20 个字符。");
        return false;
    }
    for (const QChar ch : trimmed) {
        if (ch.isDigit()) {
            if (error) *error = QStringLiteral("姓名里不能出数字。");
            return false;
        }
    }
    return true;
}

bool isValidIdCard(const QString &idCard, QString *error)
{
    const QString id = idCard.trimmed();
    if (id.isEmpty()) {
        if (error) *error = QStringLiteral("身份证号不能为空。");
        return false;
    }
    if (id.size() != 18) {
        if (error) *error = QStringLiteral("身份证号必须是 18 位（现在填了 %1 位）。").arg(id.size());
        return false;
    }

    // 前 17 位只能是数字
    for (int i = 0; i < 17; ++i) {
        if (!id.at(i).isDigit()) {
            if (error) *error = QStringLiteral("身份证号的前 17 位必须是数字。");
            return false;
        }
    }

    // 第 18 位是校验位：数字或者 X
    const QChar last = id.at(17);
    if (!last.isDigit() && last != QLatin1Char('X') && last != QLatin1Char('x')) {
        if (error) *error = QStringLiteral("身份证号的最后一位只能是数字或 X。");
        return false;
    }

    // 第 7~14 位是出生日期 yyyymmdd
    const int year = id.mid(6, 4).toInt();
    const int month = id.mid(10, 2).toInt();
    const int day = id.mid(12, 2).toInt();
    const QDate birth(year, month, day);
    if (!birth.isValid()) {
        if (error) *error = QStringLiteral("身份证号里的出生日期不合法。");
        return false;
    }
    if (birth > QDate::currentDate()) {
        if (error) *error = QStringLiteral("身份证号里的出生日期晚于今天。");
        return false;
    }
    if (birth.year() < 1900) {
        if (error) *error = QStringLiteral("身份证号里的出生年份不合理。");
        return false;
    }
    return true;
}

bool isValidMobile(const QString &mobile, QString *error)
{
    const QString m = mobile.trimmed();
    if (m.isEmpty())
        return true; // 手机号允许不填
    if (m.size() != 11) {
        if (error) *error = QStringLiteral("手机号必须是 11 位（现在填了 %1 位）。").arg(m.size());
        return false;
    }
    if (!m.startsWith(QLatin1Char('1'))) {
        if (error) *error = QStringLiteral("手机号必须以 1 开头。");
        return false;
    }
    for (const QChar ch : m) {
        if (!ch.isDigit()) {
            if (error) *error = QStringLiteral("手机号只能是数字。");
            return false;
        }
    }
    return true;
}

bool isValidBirthDate(const QDate &dob, QString *error)
{
    if (!dob.isValid()) {
        if (error) *error = QStringLiteral("出生日期不合法。");
        return false;
    }
    if (dob > QDate::currentDate()) {
        if (error) *error = QStringLiteral("出生日期不能晚于今天。");
        return false;
    }
    if (dob.year() < 1900) {
        if (error) *error = QStringLiteral("出生日期不能早于 1900 年。");
        return false;
    }
    return true;
}

bool isValidHeight(double height, QString *error)
{
    if (height == 0.0)
        return true; // 没填
    if (height < 30.0 || height > 250.0) {
        if (error) *error = QStringLiteral("身高应该在 30~250 厘米之间。");
        return false;
    }
    return true;
}

bool isValidWeight(double weight, QString *error)
{
    if (weight == 0.0)
        return true;
    if (weight < 1.0 || weight > 300.0) {
        if (error) *error = QStringLiteral("体重应该在 1~300 公斤之间。");
        return false;
    }
    return true;
}

} // namespace PatientValidator
