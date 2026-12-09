# Windows 启动时自动放行防火墙

- 状态：已实现（待手测 F1–F5）
- 背景：同网段飞Q（含便携单 exe）可互发现互传，局域快传双向不可见。便携飞Q 通常不弹 `cmd` 黑框，而是依赖系统「Windows 防火墙已阻止…允许访问」；本产品曾用 `runas cmd` 提权写规则，会闪黑框，体验差于飞Q。方案 **A** 修订：不改发现口 8850；静默写规则，**禁止**主动 UAC/`cmd` 黑框。
- 目标：有权限时静默写入本 exe 入站规则；无权限时不弹黑框，由监听端口触发系统允许对话框；失败不阻断启动，仍可手动加 IP。
- 非目标：改发现默认端口为 2425；强制管理员常驻；主动 `runas`/`cmd` 提权；替第三方杀软加白；Linux/麒麟本轮自动改 firewalld。

## 用户故事

作为现场使用者，我希望打开局域快传后，同网段同事能自动发现我（体验接近便携飞Q：无黑框），以便用它替代飞Q。

## 行为

1. Windows 启动 `boot` 时调用放行逻辑：尝试为**当前可执行文件**静默写入/校正防火墙**程序入站**规则（`profile=any`，专用+公用），名称固定 `LanDrop`。
2. 仅静默 `netsh`；失败则**不**提权、不弹 UAC、不启 `cmd`；随后 HTTP/UDP 监听由系统决定是否弹出「允许访问」。
3. 静默成功则把已放行路径记入 `settings.json`（`firewallOkExe`）。
4. 非 Windows：空操作，视为成功。
5. `--self-check` 不触发任何提权或系统防火墙对话框以外的额外弹窗。

## 验收标准

- [ ] F1：干净 Windows（规则里无 LanDrop）首次启动：**不出现** `cmd` 黑框；若系统弹出「允许访问」则勾选专用/公用并允许后，可被同网段发现
- [ ] F2：已有正确规则或用户已允许后，再次启动不再弹系统允许框；发现仍可用
- [ ] F3：用户关掉系统允许框 / 拒绝后仍能进主界面；空态/说明仍提示可手动放行或加 IP
- [ ] F4：便携 exe 换目录后再启，可再次出现系统允许框（路径变了）
- [ ] F5：`landrop --self-check` 不弹黑框/UAC 且通过

## 影响范围

- 模块：`src/firewall.h` / `src/firewall.cpp`
- `src/settings.*`、`src/mainwindow.cpp`（boot 接线）、`lan-drop.pro`
- `README.md`、`docs/design/mvp-architecture.md`、`docs/test/mvp-cases.md`
- `settings.json` 字段：`firewallOkExe`（旧字段 `firewallPromptedExe` 可读可忽略，不再写入语义）

## 待确认

- 无

## 建议下一手

本机手测 F1–F5；现场对「飞Q 通、原先发现失败」环境回归。
