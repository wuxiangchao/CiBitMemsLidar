//
// Created by WUXIANGCHAO on 9/17/2025.
//

#ifndef CIBITMEMSLIDAR_LOGOUTPUT_H
#define CIBITMEMSLIDAR_LOGOUTPUT_H

#include <QQmlContext>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QQmlError>

void initLog();

void logToFile(const QString& message);

#endif //CIBITMEMSLIDAR_LOGOUTPUT_H