#include "firewall.h"

#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QStringList>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

QString Firewall::ruleName()
{
    return QStringLiteral("LanDrop");
}

QString Firewall::quoteNetshProgram(const QString &exePath)
{
    const QString native = QDir::toNativeSeparators(exePath.trimmed());
    QString out = QLatin1Char('"');
    for (int i = 0; i < native.size(); ++i) {
        const QChar c = native.at(i);
        if (c == QLatin1Char('"'))
            out += QLatin1Char('"'); // netsh：路径内引号加倍
        out += c;
    }
    out += QLatin1Char('"');
    return out;
}

#ifdef Q_OS_WIN

static QString currentExeNative()
{
    return QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
}

static bool sameExePath(const QString &a, const QString &b)
{
    return QDir::toNativeSeparators(a).compare(QDir::toNativeSeparators(b), Qt::CaseInsensitive) == 0;
}

static int runNetsh(const QStringList &args, QByteArray *stdoutBytes, QByteArray *stderrBytes)
{
    QProcess p;
    p.setProcessChannelMode(QProcess::SeparateChannels);
    p.start(QStringLiteral("netsh"), args);
    if (!p.waitForStarted(5000))
        return -1;
    if (!p.waitForFinished(20000)) {
        p.kill();
        p.waitForFinished(3000);
        return -1;
    }
    if (stdoutBytes)
        *stdoutBytes = p.readAllStandardOutput();
    if (stderrBytes)
        *stderrBytes = p.readAllStandardError();
    return p.exitCode();
}

static bool rulePointsToExe(const QString &exe)
{
    QByteArray out;
    const int code = runNetsh(QStringList()
                                  << QStringLiteral("advfirewall")
                                  << QStringLiteral("firewall")
                                  << QStringLiteral("show")
                                  << QStringLiteral("rule")
                                  << QStringLiteral("name=%1").arg(Firewall::ruleName())
                                  << QStringLiteral("verbose"),
                              &out, 0);
    if (code != 0)
        return false;
    const QString text = QString::fromLocal8Bit(out);
    // verbose 输出含 "Program:" / 本地化「程序:」行
    const QString want = QDir::toNativeSeparators(exe).toLower();
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines.at(i).trimmed();
        if (line.endsWith(QLatin1Char('\r')))
            line.chop(1);
        const int colon = line.indexOf(QLatin1Char(':'));
        if (colon < 0)
            continue;
        const QString key = line.left(colon).trimmed().toLower();
        if (key != QLatin1String("program") && key != QString::fromUtf8(u8"程序"))
            continue;
        QString val = line.mid(colon + 1).trimmed();
        val = QDir::toNativeSeparators(val).toLower();
        if (val.startsWith(QLatin1Char('"')) && val.endsWith(QLatin1Char('"')) && val.size() >= 2)
            val = val.mid(1, val.size() - 2);
        if (val == want)
            return true;
    }
    return false;
}

static bool applyRuleSilent(const QString &exe)
{
    // 先删同名规则（不存在时非 0，忽略），再按程序放行入站
    runNetsh(QStringList()
                 << QStringLiteral("advfirewall")
                 << QStringLiteral("firewall")
                 << QStringLiteral("delete")
                 << QStringLiteral("rule")
                 << QStringLiteral("name=%1").arg(Firewall::ruleName()),
             0, 0);
    const QString prog = Firewall::quoteNetshProgram(exe);
    const int code = runNetsh(QStringList()
                                  << QStringLiteral("advfirewall")
                                  << QStringLiteral("firewall")
                                  << QStringLiteral("add")
                                  << QStringLiteral("rule")
                                  << QStringLiteral("name=%1").arg(Firewall::ruleName())
                                  << QStringLiteral("dir=in")
                                  << QStringLiteral("action=allow")
                                  << QStringLiteral("program=%1").arg(prog)
                                  << QStringLiteral("enable=yes")
                                  << QStringLiteral("profile=any"),
                              0, 0);
    return code == 0 && rulePointsToExe(exe);
}

bool Firewall::ensureAppInbound(State *state, QString *detail)
{
    const QString exe = currentExeNative();
    if (exe.isEmpty()) {
        if (detail)
            *detail = QString::fromUtf8(u8"无法解析本程序路径");
        return false;
    }

    if (state && sameExePath(state->okExe, exe) && rulePointsToExe(exe)) {
        if (detail)
            *detail = QString::fromUtf8(u8"防火墙规则已存在");
        return true;
    }

    if (rulePointsToExe(exe)) {
        if (state)
            state->okExe = exe;
        if (detail)
            *detail = QString::fromUtf8(u8"防火墙规则已存在");
        return true;
    }

    if (applyRuleSilent(exe)) {
        if (state)
            state->okExe = exe;
        if (detail)
            *detail = QString::fromUtf8(u8"已静默写入防火墙规则");
        return true;
    }

    // 无管理员权限时不提权：随后 TCP/UDP 监听由系统弹出「允许访问」（便携飞Q 同类）
    if (detail)
        *detail = QString::fromUtf8(u8"无管理员权限，等待系统防火墙提示");
    return false;
}

#else

bool Firewall::ensureAppInbound(State *state, QString *detail)
{
    Q_UNUSED(state);
    if (detail)
        *detail = QString::fromUtf8(u8"非 Windows，跳过");
    return true;
}

#endif
