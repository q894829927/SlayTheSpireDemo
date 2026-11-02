# Checkpoint — 平台人物 3C-A 保存恢复

日期：2026-11-02。分支：main。本批恢复前 HEAD：654f1242062f47396add40755da0cb43713e5431；恢复交付 HEAD 可用 `git log -1 -- tools/setup_metroidvania_3c_lab.py` 定位。
状态：3C实现已本地提交；本次保存失败已恢复，完整地图强制保存、重新载入和 PIE 启动通过；物理键鼠、音画和主观手感等待用户反馈。未验收、未封板。
范围：本次用户要求的人物3C、跳跃与普通近战，属于P2子集，不是完整P2。

## 已完成

- 专用合同与中文清单：docs/Metroidvania3CImplementation.md。
- 跳跃保持P1物理；左键接入0.08/0.10/0.16s普通近战，0.12s单槽点击缓冲。
- MVMeleeComponent拥有攻击计时、扫掠、同刀去重、显式SpawnId排序、隔墙/背后拒绝与缓冲。攻击期间可移动跳跃但固定攻向，与冲刺双向互斥；R/落坑/EndPlay清理。
- MVHealthComponent拥有训练对象生命；两个3HP训练靶归零约1.2s重置，不挡玩家，不包含玩家受伤/复活或敌人AI。
- MVCharacterVisualComponent自制分节持剑人形与程序动画、剑弧/火花/命中反馈；所有视觉网格无碰撞。最终表现Tick显式依赖Melee，命中先采当前姿态，剑与剑弧统一-60至-125度生效轨迹；音量0.35。没有修改World/Actor TimeDilation。
- 生成器实际创建四个原创WAV，合计59,270字节，mono/16-bit/44100Hz、峰28835、固定seed；保留生成器和源文件，没有引入外部素材包。
- 规定项目生成PASS7.76s，Saved/Logs/Metroidvania3CProjectFiles.log。
- 实现构建PASS71.08s，Saved/Logs/Metroidvania3CBuild.log；最终纯表现修正构建PASS13.76s，Saved/Logs/Metroidvania3CBuildVisual.log。
- UE Python实际保存新L_MV_3CLab、2靶+4路标、专属材质和4个SoundWave。清单Saved/Metroidvania3CLabSetup.json；日志Saved/Logs/Metroidvania3CEditorFinal.log。
- 首次通用World资产复制再Load导致UE GC Fatal，日志现保留于Saved/Logs/Metroidvania3CEditor-backup-2026.11.02-06.49.46.log；作者脚本改用LevelEditorSubsystem.new_level_from_template后已成功。P1源图没有修改，SHA与git一致。
- 聚焦SlayTheSpireDemo.Metroidvania共8/8 Success，零错误警告，1.817153s；Saved/Metroidvania3CAutomation.json。含4个既有Movement回归和4个新Melee组。
- 真实3C地图Action输入4/4通过：按住只一刀、跳攻不重置次数、前摇复位无幽灵命中、归零后真实计时恢复；Saved/Metroidvania3CPIE.json。实测中位59.9995FPS，不宣称三档真实地图性能。
- 上述状态证据早于最后纯表现调整，按ValidationExecutionPolicy复用，没有重复执行或声称新head重跑。
- 三个作者/验证Python脚本AST通过。当前原生UI预览Saved/Metroidvania3CPreview.png来自最终构建的真实PIE截图，只证明静态显示，不证明音效/手感。

## 当前编辑器与用户反馈

- 原同项目两个 Editor（28100、35668）导致材质和地图保存 Error 32。失败实例已删生成Actor但未完成重建；用户已取消保存并关闭失败窗口，保留完整实例。完整地图与临时文件先备份到 Saved/Recovery/Metroidvania3C_20261102_170829。
- 确认原完整实例无任务资产未保存修改后正常关闭，再以唯一实例49724恢复。强制保存完整地图及材质成功；磁盘重载后6个生成Actor齐全且map/material均不脏。Saved/Metroidvania3CSaveRecovery.json 和 Saved/Logs/Metroidvania3CSaveRecovery.log。
- 唯一实例49724当前加载L_MV_3CLab并运行干净PIE，MVGameMode、MVCharacter和两靶均存在，SpawnId=101/102、MaxHealth=3；没有自动输入。MCP汇总 Saved/Metroidvania3CSaveRecoveryMCP.json。
- 旧自动装配hook与一次性恢复hook均已退役为无写入提示，重启原命令行不会再次组装或自动保存。已执行的恢复脚本副本保留在上述备份目录。
- 装配脚本新增同项目唯一实例预检、dirty专属资源保护，资源保存成功后才替换场景Actor。5项只读预检通过：Saved/Metroidvania3CAuthoringPreflight.json；未重复执行作者主体。
- USER ACTION REQUIRED：用户用实际键鼠确认跳跃、移动/跳攻、单击/双击/按住左键、攻向/刀光、攻冲互斥、声音和镜头，以及R/落坑恢复。已有异步反馈请求，不要将无回复当作通过。
- 优先UE MCP/原生命令行/UE Python，不做电脑控制。用户已明确授权需要编译时代理可自动正常关闭UE，仍需保护未保存内容。

## 下一步与提交

- 保存修复批独立本地提交（作者脚本、UE重保存的完整3C地图和相关文档），不push；本批无C++变更，复用有效构建、8/8 Automation与4/4 Action PIE证据，没有声称重新运行。
- 收到用户的3C手感反馈后继续；本次保存恢复与启动检查不代替手感、动画或音效验收。
- 收到问题后只修受影响合同并执行比例适当的构建/验证；用户明确通过前不标记COMPLETE/VALIDATED/SEALED。
- 不自动展开其余P2、P3/P4、存档或包装版任务。

## 工作区保护

- Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset是任务前已有用户修改，必须排除提交；本批未编辑/保存，SHA256仍为F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81。
- P1源地图SHA256仍为3B139D02128BE4C34FBEE2436F275B4C14F84E4F9C8C83C6BE2A48A505C5231C，与828d31c的LFS对象一致。
- 本次完整3C图经UE强制保存后SHA256为6648F39DE7AB9F23D2EA616AF49F7FF480289DFB73EA4A4C2A17E330729BDD82，原始完整图备份SHA256为874BCED79699C34973EE763903ED3EC4BF74444C8057F801CCEB2CE49D274D13。没有用失败实例的半成品覆盖地图。
- 只提交本批3C地图、脚本及相关文档；排除Saved/Intermediate/生成解决方案等本地文件。
- 没有改默认地图、Build依赖、插件、全局渲染配置或Legacy资产。P1历史与卡牌历史证据保留。
