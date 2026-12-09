# Windows 启动时自动放行防火墙

- 状态：已实现（待手测 F1–F5）
- 背景：同网段飞Q 可互发现互传，局域快传双向不可见。飞Q 安装器常为本程序写过入站规则；便携版局域快传通常没有，公用网络/杀软易拦 UDP 8850 与 TCP 8848。已确认方案 **A**：不改发现端口为 2425，学飞Q 做「自动放行本程序」。
- 目标：Windows 启动时确保本 exe 入站放行（覆盖当前传输口与发现口）；无权限时最多弹一次 UAC；失败不阻断启动，仍可手动加 IP。
- 非目标：改发现协议或默认端口为 2425；强制管理员常驻；替第三方杀软加白；Linux/麒麟本轮自动改 firewalld。

## 用户故事

作为现场使用者，我希望打开局域快传后，同网段同事能自动发现我（不必先懂防火墙），以便用它替代飞Q。

## 行为

1. Windows 启动 `boot` 时调用放行逻辑：为**当前可执行文件**写入/校正防火墙**程序入站**规则（`profile=any`，专用+公用），名称固定 `LanDrop`。
2. 先静默 `netsh`；失败且本机该 exe 路径尚未弹过 UAC 时，再 `runas` 提权执行一次；用户拒绝后同一路径不再反复弹，直到 exe 换路径。
3. 成功则把已放行路径记入 `settings.json`（`firewallOkExe`）；弹过 UAC 记 `firewallPromptedExe`。
4. 非 Windows：空操作，视为成功。
5. `--self-check` 不弹 UAC。

## 验收标准

- [ ] F1：干净 Windows（规则里无 LanDrop）首次启动，同意 UAC 后，防火墙入站出现程序规则且指向当前 exe
- [ ] F2：再次启动不再弹 UAC；规则仍在
- [ ] F3：拒绝 UAC 后仍能进主界面；同路径再启不再弹；空态/说明仍提示可手动放行或加 IP
- [ ] F4：便携 exe 换目录后再启，可再请求一次放行（路径变了）
- [ ] F5：`landrop --self-check` 不弹 UAC 且通过

## 影响范围

- 新模块：`src/firewall.h` / `src/firewall.cpp`
- `src/settings.*`、`src/mainwindow.cpp`（boot 接线）、`lan-drop.pro`
- `README.md`、`docs/design/mvp-architecture.md`、`docs/test/mvp-cases.md`
- `settings.json` 增字段：`firewallOkExe`、`firewallPromptedExe`

## 待确认

- 无（方案 A 已由用户确认）

## 建议下一手

实现后本机手测 F1–F5；现场再对「飞Q 通、原先发现失败」的环境回归发现。
