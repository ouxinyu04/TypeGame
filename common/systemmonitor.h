#ifndef TYPEGAME_SYSTEMMONITOR_H
#define TYPEGAME_SYSTEMMONITOR_H

#include <QFile>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QtGlobal>

namespace common {

struct SystemMonitorSample {
    bool bSupported{false};
    bool bCpuValid{false};
    bool bMemoryValid{false};
    bool bLoadValid{false};
    double dCpuUsagePercent{0.0};
    quint64 ullMemTotalKb{0};
    quint64 ullMemAvailableKb{0};
    quint64 ullMemUsedKb{0};
    double dLoad1{0.0};
    double dLoad5{0.0};
    double dLoad15{0.0};
    QString strError;
};

class SystemMonitor {
public:
    explicit SystemMonitor(const QString& strProcRoot = QStringLiteral("/proc"))
        : m_strProcRoot(strProcRoot)
    {
    }

    void setProcRoot(const QString& strProcRoot)
    {
        m_strProcRoot = strProcRoot;
        m_prevCpu = CpuTimes{};
    }

    SystemMonitorSample sample()
    {
        SystemMonitorSample result;
        const bool bCpuOk = readCpuUsage(result);
        const bool bMemoryOk = readMemory(result);
        const bool bLoadOk = readLoad(result);
        result.bSupported = bCpuOk || bMemoryOk || bLoadOk;
        if (!result.bSupported && result.strError.isEmpty()) {
            result.strError = QStringLiteral("Linux /proc 不可用");
        }
        return result;
    }

    static QString formatSample(const SystemMonitorSample& sample)
    {
        if (!sample.bSupported) {
            return QStringLiteral("SYS: /proc 不可用");
        }

        const QString strCpu = sample.bCpuValid
            ? QStringLiteral("%1%").arg(sample.dCpuUsagePercent, 0, 'f', 1)
            : QStringLiteral("--");

        QString strMemory = QStringLiteral("MEM: --");
        if (sample.bMemoryValid && sample.ullMemTotalKb > 0) {
            const double dUsedMb = static_cast<double>(sample.ullMemUsedKb) / 1024.0;
            const double dTotalMb = static_cast<double>(sample.ullMemTotalKb) / 1024.0;
            strMemory = QStringLiteral("MEM: %1/%2 MB")
                .arg(dUsedMb, 0, 'f', 0)
                .arg(dTotalMb, 0, 'f', 0);
        }

        QString strLoad = QStringLiteral("LOAD: --");
        if (sample.bLoadValid) {
            strLoad = QStringLiteral("LOAD: %1/%2/%3")
                .arg(sample.dLoad1, 0, 'f', 2)
                .arg(sample.dLoad5, 0, 'f', 2)
                .arg(sample.dLoad15, 0, 'f', 2);
        }

        return QStringLiteral("CPU: %1 | %2 | %3").arg(strCpu, strMemory, strLoad);
    }

private:
    struct CpuTimes {
        quint64 ullIdle{0};
        quint64 ullTotal{0};
        bool bValid{false};
    };

    static void appendError(SystemMonitorSample& sample, const QString& strMessage)
    {
        if (!sample.strError.isEmpty()) {
            sample.strError += QStringLiteral("; ");
        }
        sample.strError += strMessage;
    }

    bool readCpuUsage(SystemMonitorSample& sample)
    {
        QFile file(m_strProcRoot + QStringLiteral("/stat"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            appendError(sample, QStringLiteral("读取 /proc/stat 失败"));
            return false;
        }

        const QString strLine = QString::fromLatin1(file.readLine()).simplified();
        const QStringList parts = strLine.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (parts.size() < 5 || parts.first() != QStringLiteral("cpu")) {
            appendError(sample, QStringLiteral("/proc/stat 格式异常"));
            return false;
        }

        quint64 ullTotal = 0;
        quint64 ullIdle = 0;
        for (int i = 1; i < parts.size(); ++i) {
            bool bOk = false;
            const quint64 ullValue = parts.at(i).toULongLong(&bOk);
            if (!bOk) {
                appendError(sample, QStringLiteral("/proc/stat 数值异常"));
                return false;
            }
            ullTotal += ullValue;
            if (i == 4 || i == 5) {
                ullIdle += ullValue;
            }
        }

        if (m_prevCpu.bValid && ullTotal > m_prevCpu.ullTotal && ullIdle >= m_prevCpu.ullIdle) {
            const quint64 ullTotalDelta = ullTotal - m_prevCpu.ullTotal;
            const quint64 ullIdleDelta = ullIdle - m_prevCpu.ullIdle;
            if (ullTotalDelta > 0 && ullTotalDelta >= ullIdleDelta) {
                const double dBusy = static_cast<double>(ullTotalDelta - ullIdleDelta);
                const double dUsage = dBusy * 100.0 / static_cast<double>(ullTotalDelta);
                sample.dCpuUsagePercent = qBound(0.0, dUsage, 100.0);
                sample.bCpuValid = true;
            }
        }

        m_prevCpu.ullIdle = ullIdle;
        m_prevCpu.ullTotal = ullTotal;
        m_prevCpu.bValid = true;
        return true;
    }

    static quint64 parseMemValueKb(const QString& strLine)
    {
        const QStringList parts = strLine.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (parts.size() < 2) {
            return 0;
        }
        bool bOk = false;
        const quint64 ullValue = parts.at(1).toULongLong(&bOk);
        return bOk ? ullValue : 0;
    }

    bool readMemory(SystemMonitorSample& sample) const
    {
        QFile file(m_strProcRoot + QStringLiteral("/meminfo"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            appendError(sample, QStringLiteral("读取 /proc/meminfo 失败"));
            return false;
        }

        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString strLine = in.readLine();
            if (strLine.startsWith(QStringLiteral("MemTotal:"))) {
                sample.ullMemTotalKb = parseMemValueKb(strLine);
            } else if (strLine.startsWith(QStringLiteral("MemAvailable:"))) {
                sample.ullMemAvailableKb = parseMemValueKb(strLine);
            } else if (strLine.startsWith(QStringLiteral("MemFree:")) && sample.ullMemAvailableKb == 0) {
                sample.ullMemAvailableKb = parseMemValueKb(strLine);
            }
        }

        if (sample.ullMemTotalKb == 0 || sample.ullMemAvailableKb == 0) {
            appendError(sample, QStringLiteral("/proc/meminfo 格式异常"));
            return false;
        }

        sample.ullMemUsedKb = sample.ullMemTotalKb > sample.ullMemAvailableKb
            ? sample.ullMemTotalKb - sample.ullMemAvailableKb
            : 0;
        sample.bMemoryValid = true;
        return true;
    }

    bool readLoad(SystemMonitorSample& sample) const
    {
        QFile file(m_strProcRoot + QStringLiteral("/loadavg"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            appendError(sample, QStringLiteral("读取 /proc/loadavg 失败"));
            return false;
        }

        const QStringList parts = QString::fromLatin1(file.readLine()).simplified()
            .split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (parts.size() < 3) {
            appendError(sample, QStringLiteral("/proc/loadavg 格式异常"));
            return false;
        }

        bool bOk1 = false;
        bool bOk5 = false;
        bool bOk15 = false;
        sample.dLoad1 = parts.at(0).toDouble(&bOk1);
        sample.dLoad5 = parts.at(1).toDouble(&bOk5);
        sample.dLoad15 = parts.at(2).toDouble(&bOk15);
        sample.bLoadValid = bOk1 && bOk5 && bOk15;
        if (!sample.bLoadValid) {
            appendError(sample, QStringLiteral("/proc/loadavg 数值异常"));
        }
        return sample.bLoadValid;
    }

    QString m_strProcRoot;
    CpuTimes m_prevCpu;
};

} // namespace common

#endif // TYPEGAME_SYSTEMMONITOR_H
