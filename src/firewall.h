#ifndef FIREWALL_H
#define FIREWALL_H

#include <QString>

// Windows：尽量静默为本 exe 写防火墙程序入站规则（专用+公用）；其它平台空操作。
// 无管理员权限时不提权、不弹 cmd；改由随后监听端口触发系统「允许访问」对话框（与便携飞Q 同类体验）。
namespace Firewall {

QString ruleName();

// 给 netsh program= 用的带引号路径（自检用）
QString quoteNetshProgram(const QString &exePath);

struct State {
    QString okExe; // 上次成功放行的 exe（原生分隔符）
};

// 仅静默写入。成功返回 true，并可能改写 state；失败不弹 UAC/黑框。
bool ensureAppInbound(State *state, QString *detail = 0);

}

#endif
