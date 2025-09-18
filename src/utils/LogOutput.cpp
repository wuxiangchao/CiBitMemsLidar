//
// Created by WUXIANGCHAO on 9/17/2025.
//

#include <utils/LogOutput.h>

void initLog()
{
    QFile initialLog("execution_log.txt");
    if (initialLog.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream stream(&initialLog);
        stream << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz") << " - Log Start. Pre-main." << Qt::endl;
        initialLog.close();
    }
}

// A simple logging function that ensures each message is immediately written to the file
void logToFile(const QString& message) {
    // Place the log file next to the executable
    QString logPath = "execution_log.txt";
    qDebug() << logPath;
    QFile logFile(logPath);
    // Open in append mode with a newline
    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream stream(&logFile);
        stream << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz") << " - " << message << Qt::endl;
        logFile.close(); // Ensure content is immediately written to disk
    }
}