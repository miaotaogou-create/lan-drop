#ifndef FIREWALL_H
#define FIREWALL_H

#include <QString>

// Windows：为本 exe 写防火墙程序入站规则（专用+公用）；其它平台空操作。
namespace Firewall {

QString ruleName();

// 给 netsh program= 用的带引号路径（自检用）
QString quoteNetshProgram(const QString &exePath);

struct State {
    QString okExe;       // 上次成功放行的 exe（原生分隔符）
    QString promptedExe; // 已对其弹过 UAC 的 exe（无论成败）
};

// allowElevate：静默失败后是否提权一次。成功返回 true，并可能改写 state。
bool ensureAppInbound(State *state, bool allowElevate, QString *detail = 0);

}

#endif
