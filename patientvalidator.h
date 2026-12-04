#ifndef PATIENTVALIDATOR_H
#define PATIENTVALIDATOR_H

#include <QDate>
#include <QString>

// 患者信息的基本格式校验。
// 每个函数返回 true 表示通过；不通过时把原因写进 error，界面直接拿来做提示。
namespace PatientValidator {

// 姓名：非空、2~20 个字符、不能出现数字
bool isValidName(const QString &name, QString *error);

// 身份证：18 位，前 17 位数字，最后一位数字或 X（大小写都收）；
// 同时校验第 7~14 位是合法的出生日期，且不晚于今天。
bool isValidIdCard(const QString &idCard, QString *error);

// 手机号：允许为空；填了就必须是 1 开头的 11 位数字
bool isValidMobile(const QString &mobile, QString *error);

// 出生日期：1900-01-01 到今天之间
bool isValidBirthDate(const QDate &dob, QString *error);

// 身高/体重：0 视为未填，不算错；否则必须在 (0, max] 之间
bool isValidHeight(double height, QString *error);
bool isValidWeight(double weight, QString *error);

} // namespace PatientValidator

#endif // PATIENTVALIDATOR_H
