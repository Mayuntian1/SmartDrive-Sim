# Git 协作标准流程（全体成员必读）

> 目标：让 6 个人在同一个私有仓库里**并行开发、互不覆盖、可追溯**。
> 仓库地址（HTTPS）：`https://github.com/wangyong-mail/SmartDrive-Sim`

---

## 第 0 步：获得仓库访问权限

1. 注册/登录 GitHub，把你的 **GitHub 用户名**发给组长（王勇）。
2. 组长在仓库 `Settings → Collaborators` 发送邀请，你在邮箱/GitHub 通知里点 **Accept**。
3. 安装 **Git for Windows**：https://git-scm.com/download/win ，安装时一路默认（已含 Git Credential Manager，会自动管理登录）。

## 第 1 步：首次身份配置（只做一次）

打开 PowerShell，执行（换成自己的姓名和邮箱）：

```powershell
git config --global user.name "任俊霖"
git config --global user.email "yourmail@example.com"
git config --global core.autocrlf true
```

## 第 2 步：克隆仓库

```powershell
git clone https://github.com/wangyong-mail/SmartDrive-Sim.git
cd SmartDrive-Sim
```

首次克隆会弹出浏览器，用 GitHub 账号登录授权；之后凭证被记住，无需重复登录。

## 第 3 步：分支模型（重要）

- `main`：**只保留随时能编译通过的稳定代码**，只有组长能合并，任何人不要直接往上 push。
- 每个人在自己的**功能分支**上开发，命名规则：

| 角色 | 分支名 |
|---|---|
| 跟驰 IDM | `feat/idm` |
| 换道 MOBIL | `feat/lane-change` |
| 道路环境 | `feat/env` |
| 渲染 | `feat/render` |
| 测试文档 | `feat/test` |

创建并切换到自己的分支：

```powershell
git checkout main
git pull origin main          # 先更新到最新
git checkout -b feat/idm      # 换成你的分支名
```

## 第 4 步：日常开发循环（每天重复）

1. 写代码，随时用下面命令查看改动：

```powershell
git status          # 看哪些文件改了
git diff            # 看具体改了什么
```

2. 暂存并提交（提交信息要写清做了什么）：

```powershell
git add src/IDM.cpp include/IDM.h    # 只加自己负责的文件
# 或一次性暂存全部改动： git add -A
git commit -m "feat(IDM): 实现IDM加速度计算"
```

3. 推送到远程（自己的分支）：

```powershell
git push -u origin feat/idm   # 首次推送加 -u；之后直接 git push
```

### 提交信息规范（Conventional Commits）

| 前缀 | 含义 | 示例 |
|---|---|---|
| `feat` | 新功能 | `feat(IDM): 实现跟驰加速度` |
| `fix` | 修 bug | `fix(MOBIL): 修复后车间距判断` |
| `docs` | 文档 | `docs: 补充环境搭建说明` |
| `test` | 测试 | `test: 增加IDM单元测试` |
| `refactor` | 重构 | `refactor: 抽取邻居查询函数` |
| `chore` | 构建/杂项 | `chore: 更新CMake` |

## 第 5 步：提交 Pull Request（PR）

1. 打开仓库网页，会出现 **Compare & pull request**，点击。
2. `base` 选 `main`，`compare` 选你的功能分支，填写本次改动说明，点 **Create pull request**。
3. 指定组长 review；组长确认能编译、逻辑无误后点 **Merge**，并删除已合并的远程分支。

## 第 6 步：同步他人最新代码（每天开工前先做）

```powershell
git checkout main
git pull origin main            # 拉取最新主干
git checkout feat/idm           # 切回自己的分支
git merge main                  # 把主干合并进自己分支
```

## 第 7 步：遇到冲突怎么办

合并时若提示 `CONFLICT`：

1. 打开冲突文件，找到标记：

```
<<<<<<< HEAD
你的代码
=======
别人的代码
>>>>>>> main
```

2. 和相关同学沟通后，手动保留正确内容，删掉 `<<<<`、`====`、`>>>>` 标记。
3. 标记解决并继续：

```powershell
git add 冲突文件
git commit            # 保存合并结果
```

## 红线（务必遵守）

- 不要直接 `git push origin main`；所有改动走功能分支 + PR。
- 不要提交构建产物（`build/`、`*.exe`、`*.obj`）和生成的 `data/*.csv`——`.gitignore` 已自动忽略，不要强行 `-f`。
- 只改自己任务书里负责的文件；要动别人的接口先在群里沟通。
- 提交前先本地编译通过，不要把编译不过的代码推上去。

## 常见问题

- **push 被拒（rejected / fetch first）**：远程有新提交，先 `git pull` 合并后再 push。
- **认证失败**：重新安装 Git for Windows 并确认已接受协作者邀请；可在 Windows「凭据管理器」里清理旧的 github 凭据后重试。
- **找不到命令 git**：重启 PowerShell，或确认安装时勾选了命令行支持。
