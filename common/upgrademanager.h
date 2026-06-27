#ifndef TYPEGAME_UPGRADEMANAGER_H
#define TYPEGAME_UPGRADEMANAGER_H

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace common {

enum class UpgradeState : quint8 {
    Idle,
    Downloading,
    Verifying,
    Updating,
    Rollback
};

struct UpgradeStatus {
    UpgradeState eState{UpgradeState::Idle};
    QString strCurrentVersion;
    QString strTargetVersion;
    QString strPackagePath;
    QString strSha256;
    quint32 uCrc32{0};
    QString strMessage;
    bool bBusy{false};
    bool bLastOperationOk{true};
};

class UpgradeManager {
public:
    UpgradeManager()
        : m_strUpdateDir(QCoreApplication::applicationDirPath() + QStringLiteral("/updates"))
    {
        loadCurrentVersion();
    }

    bool startUpgrade(const QString& strPackagePath)
    {
        if (m_eState != UpgradeState::Idle) {
            m_strMessage = QStringLiteral("升级流程正在执行");
            return false;
        }

        QFileInfo info(strPackagePath);
        if (!info.exists() || !info.isFile()) {
            m_bLastOperationOk = false;
            m_strMessage = QStringLiteral("升级包不存在");
            return false;
        }

        m_strPackagePath = info.absoluteFilePath();
        m_strTargetVersion = detectPackageVersion(m_strPackagePath);
        m_strSha256.clear();
        m_uCrc32 = 0;
        m_iStateTicks = 0;
        m_bRollbackRequiresBackup = false;
        m_bLastOperationOk = true;
        m_eState = UpgradeState::Downloading;
        m_strMessage = QStringLiteral("本地升级包已载入，模拟下载中");
        return true;
    }

    bool requestRollback()
    {
        if (m_eState != UpgradeState::Idle) {
            m_strMessage = QStringLiteral("升级流程执行中，暂不能手动回滚");
            return false;
        }

        m_iStateTicks = 0;
        m_bRollbackRequiresBackup = true;
        m_strRollbackReason = QStringLiteral("手动回滚");
        m_eState = UpgradeState::Rollback;
        m_strMessage = QStringLiteral("准备回滚到上一版本");
        return true;
    }

    void tick()
    {
        if (m_eState == UpgradeState::Idle) {
            return;
        }

        ++m_iStateTicks;
        if (m_iStateTicks < 1) {
            return;
        }
        m_iStateTicks = 0;

        QString strError;
        switch (m_eState) {
        case UpgradeState::Downloading:
            if (!checkVersion(&strError)) {
                enterRollback(QStringLiteral("版本检测失败：%1").arg(strError), false);
                return;
            }
            m_eState = UpgradeState::Verifying;
            m_strMessage = QStringLiteral("版本检测通过，开始校验升级包");
            break;

        case UpgradeState::Verifying:
            if (!verifyPackage(&strError)) {
                enterRollback(QStringLiteral("升级包校验失败：%1").arg(strError), false);
                return;
            }
            m_eState = UpgradeState::Updating;
            m_strMessage = QStringLiteral("校验通过，开始执行升级");
            break;

        case UpgradeState::Updating:
            if (!applyPackage(&strError)) {
                enterRollback(QStringLiteral("升级执行失败：%1").arg(strError), true);
                return;
            }
            m_bLastOperationOk = true;
            m_eState = UpgradeState::Idle;
            m_strMessage = QStringLiteral("升级完成，当前版本 %1").arg(m_strCurrentVersion);
            break;

        case UpgradeState::Rollback:
            if (rollbackPackage(&strError)) {
                m_bLastOperationOk = true;
                m_strMessage = strError;
            } else {
                m_bLastOperationOk = false;
                m_strMessage = QStringLiteral("回滚失败：%1").arg(strError);
            }
            m_eState = UpgradeState::Idle;
            break;

        case UpgradeState::Idle:
            break;
        }
    }

    UpgradeState state() const
    {
        return m_eState;
    }

    UpgradeStatus status() const
    {
        UpgradeStatus status;
        status.eState = m_eState;
        status.strCurrentVersion = m_strCurrentVersion;
        status.strTargetVersion = m_strTargetVersion;
        status.strPackagePath = m_strPackagePath;
        status.strSha256 = m_strSha256;
        status.uCrc32 = m_uCrc32;
        status.strMessage = m_strMessage;
        status.bBusy = m_eState != UpgradeState::Idle;
        status.bLastOperationOk = m_bLastOperationOk;
        return status;
    }

    static QString stateName(UpgradeState eState)
    {
        switch (eState) {
        case UpgradeState::Idle: return QStringLiteral("idle");
        case UpgradeState::Downloading: return QStringLiteral("downloading");
        case UpgradeState::Verifying: return QStringLiteral("verifying");
        case UpgradeState::Updating: return QStringLiteral("updating");
        case UpgradeState::Rollback: return QStringLiteral("rollback");
        }
        return QStringLiteral("unknown");
    }

private:
    void enterRollback(const QString& strReason, bool bRequiresBackup)
    {
        m_strRollbackReason = strReason;
        m_bRollbackRequiresBackup = bRequiresBackup;
        m_bLastOperationOk = false;
        m_eState = UpgradeState::Rollback;
        m_strMessage = strReason;
    }

    QString versionFilePath() const
    {
        return QDir(m_strUpdateDir).filePath(QStringLiteral("current_version.txt"));
    }

    QString previousVersionFilePath() const
    {
        return QDir(m_strUpdateDir).filePath(QStringLiteral("previous_version.txt"));
    }

    QString activePackagePath() const
    {
        return QDir(m_strUpdateDir).filePath(QStringLiteral("active_package.pkg"));
    }

    QString backupPackagePath() const
    {
        return QDir(m_strUpdateDir).filePath(QStringLiteral("active_package.bak"));
    }

    void ensureUpdateDir()
    {
        QDir dir(m_strUpdateDir);
        if (!dir.exists()) {
            dir.mkpath(QStringLiteral("."));
        }
    }

    void loadCurrentVersion()
    {
        QFile file(versionFilePath());
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString strVersion = QString::fromUtf8(file.readAll()).trimmed();
            if (!strVersion.isEmpty()) {
                m_strCurrentVersion = strVersion;
                return;
            }
        }
        m_strCurrentVersion = QStringLiteral("1.0.0");
    }

    void saveTextFile(const QString& strPath, const QString& strValue)
    {
        ensureUpdateDir();
        QFile file(strPath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            file.write(strValue.toUtf8());
        }
    }

    void saveCurrentVersion()
    {
        saveTextFile(versionFilePath(), m_strCurrentVersion);
    }

    static QString readPackageHeaderVersion(const QString& strPackagePath)
    {
        QFile file(strPackagePath);
        if (!file.open(QIODevice::ReadOnly)) {
            return {};
        }

        const QString strHeader = QString::fromUtf8(file.read(4096));
        const QStringList lines = strHeader.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString& strRawLine : lines) {
            const QString strLine = strRawLine.trimmed();
            if (strLine.startsWith(QStringLiteral("version="), Qt::CaseInsensitive)) {
                return strLine.section(QLatin1Char('='), 1).trimmed();
            }
            if (strLine.startsWith(QStringLiteral("Version:"), Qt::CaseInsensitive)) {
                return strLine.section(QLatin1Char(':'), 1).trimmed();
            }
        }
        return {};
    }

    static QString detectPackageVersion(const QString& strPackagePath)
    {
        const QString strHeaderVersion = readPackageHeaderVersion(strPackagePath);
        if (!strHeaderVersion.isEmpty()) {
            return strHeaderVersion;
        }

        const QString strFileName = QFileInfo(strPackagePath).completeBaseName();
        const QRegularExpression re(QStringLiteral("v(\\d+\\.\\d+(?:\\.\\d+)?)"),
                                    QRegularExpression::CaseInsensitiveOption);
        const QRegularExpressionMatch match = re.match(strFileName);
        if (match.hasMatch()) {
            return match.captured(1);
        }

        return QStringLiteral("local-%1").arg(QFileInfo(strPackagePath).lastModified().toString(QStringLiteral("yyyyMMddhhmmss")));
    }

    static bool parseVersion(const QString& strVersion, int (&arrVersion)[3])
    {
        const QStringList parts = strVersion.split(QLatin1Char('.'));
        if (parts.size() < 2 || parts.size() > 3) {
            return false;
        }

        arrVersion[0] = 0;
        arrVersion[1] = 0;
        arrVersion[2] = 0;
        for (int i = 0; i < parts.size(); ++i) {
            bool bOk = false;
            arrVersion[i] = parts.at(i).toInt(&bOk);
            if (!bOk || arrVersion[i] < 0) {
                return false;
            }
        }
        return true;
    }

    bool checkVersion(QString* pError) const
    {
        int arrCurrent[3];
        int arrTarget[3];
        const bool bCurrentSemantic = parseVersion(m_strCurrentVersion, arrCurrent);
        const bool bTargetSemantic = parseVersion(m_strTargetVersion, arrTarget);
        if (!bCurrentSemantic || !bTargetSemantic) {
            return true;
        }

        for (int i = 0; i < 3; ++i) {
            if (arrTarget[i] > arrCurrent[i]) {
                return true;
            }
            if (arrTarget[i] < arrCurrent[i]) {
                if (pError != nullptr) {
                    *pError = QStringLiteral("目标版本低于当前版本");
                }
                return false;
            }
        }

        if (pError != nullptr) {
            *pError = QStringLiteral("目标版本与当前版本相同");
        }
        return false;
    }

    static quint32 updateCrc32(quint32 uCrc, const QByteArray& data)
    {
        for (char ch : data) {
            uCrc ^= static_cast<quint8>(ch);
            for (int i = 0; i < 8; ++i) {
                const bool bCarry = (uCrc & 1U) != 0U;
                uCrc >>= 1U;
                if (bCarry) {
                    uCrc ^= 0xEDB88320U;
                }
            }
        }
        return uCrc;
    }

    QString expectedSha256() const
    {
        QFile file(m_strPackagePath + QStringLiteral(".sha256"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return {};
        }
        return QString::fromLatin1(file.readAll()).simplified()
            .split(QLatin1Char(' '), Qt::SkipEmptyParts)
            .value(0)
            .toLower();
    }

    bool verifyPackage(QString* pError)
    {
        QFile file(m_strPackagePath);
        if (!file.open(QIODevice::ReadOnly)) {
            if (pError != nullptr) {
                *pError = QStringLiteral("无法读取升级包");
            }
            return false;
        }

        QCryptographicHash hash(QCryptographicHash::Sha256);
        quint32 uCrc = 0xFFFFFFFFU;
        qint64 iTotalBytes = 0;
        while (!file.atEnd()) {
            const QByteArray data = file.read(64 * 1024);
            hash.addData(data);
            uCrc = updateCrc32(uCrc, data);
            iTotalBytes += data.size();
        }

        if (iTotalBytes <= 0) {
            if (pError != nullptr) {
                *pError = QStringLiteral("升级包为空");
            }
            return false;
        }

        m_strSha256 = QString::fromLatin1(hash.result().toHex()).toLower();
        m_uCrc32 = uCrc ^ 0xFFFFFFFFU;

        const QString strExpected = expectedSha256();
        if (!strExpected.isEmpty() && strExpected != m_strSha256) {
            if (pError != nullptr) {
                *pError = QStringLiteral("SHA256 不匹配");
            }
            return false;
        }

        return true;
    }

    bool applyPackage(QString* pError)
    {
        ensureUpdateDir();
        const QString strActive = activePackagePath();
        const QString strBackup = backupPackagePath();
        m_strPreviousVersion = m_strCurrentVersion;
        saveTextFile(previousVersionFilePath(), m_strPreviousVersion);

        if (QFile::exists(strBackup) && !QFile::remove(strBackup)) {
            if (pError != nullptr) {
                *pError = QStringLiteral("旧备份清理失败");
            }
            return false;
        }

        if (QFile::exists(strActive) && !QFile::copy(strActive, strBackup)) {
            if (pError != nullptr) {
                *pError = QStringLiteral("当前版本备份失败");
            }
            return false;
        }

        if (QFile::exists(strActive) && !QFile::remove(strActive)) {
            if (pError != nullptr) {
                *pError = QStringLiteral("当前版本替换失败");
            }
            return false;
        }

        if (!QFile::copy(m_strPackagePath, strActive)) {
            if (QFile::exists(strBackup)) {
                QFile::copy(strBackup, strActive);
            }
            if (pError != nullptr) {
                *pError = QStringLiteral("升级包部署失败");
            }
            return false;
        }

        m_strCurrentVersion = m_strTargetVersion;
        saveCurrentVersion();
        return true;
    }

    bool rollbackPackage(QString* pMessage)
    {
        ensureUpdateDir();
        const QString strActive = activePackagePath();
        const QString strBackup = backupPackagePath();

        if (!QFile::exists(strBackup)) {
            if (!m_bRollbackRequiresBackup) {
                if (pMessage != nullptr) {
                    *pMessage = QStringLiteral("回滚完成：未替换当前版本，保持 %1").arg(m_strCurrentVersion);
                }
                return true;
            }
            if (pMessage != nullptr) {
                *pMessage = QStringLiteral("无可用备份");
            }
            return false;
        }

        if (QFile::exists(strActive) && !QFile::remove(strActive)) {
            if (pMessage != nullptr) {
                *pMessage = QStringLiteral("当前版本清理失败");
            }
            return false;
        }

        if (!QFile::copy(strBackup, strActive)) {
            if (pMessage != nullptr) {
                *pMessage = QStringLiteral("备份恢复失败");
            }
            return false;
        }

        QFile versionFile(previousVersionFilePath());
        if (versionFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString strPrevious = QString::fromUtf8(versionFile.readAll()).trimmed();
            if (!strPrevious.isEmpty()) {
                m_strCurrentVersion = strPrevious;
                saveCurrentVersion();
            }
        }

        if (pMessage != nullptr) {
            *pMessage = QStringLiteral("回滚完成：当前版本 %1").arg(m_strCurrentVersion);
        }
        return true;
    }

    QString m_strUpdateDir;
    QString m_strCurrentVersion;
    QString m_strPreviousVersion;
    QString m_strTargetVersion;
    QString m_strPackagePath;
    QString m_strSha256;
    QString m_strMessage{QStringLiteral("OTA idle")};
    QString m_strRollbackReason;
    quint32 m_uCrc32{0};
    int m_iStateTicks{0};
    bool m_bRollbackRequiresBackup{false};
    bool m_bLastOperationOk{true};
    UpgradeState m_eState{UpgradeState::Idle};
};

} // namespace common

#endif // TYPEGAME_UPGRADEMANAGER_H
