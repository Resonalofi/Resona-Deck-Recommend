# Resona-Deck-Recommend

组卡 HTTP 服务的纯 C++20 实现。
[`sekai-deck-recommend-cpp`](https://github.com/Resonalofi/sekai-deck-recommend-cpp)
库。

接口：

```text
GET  /healthz
POST /deck/recommend
POST /{jp|cn|tw}/cache/reload
Header: X-Resona-Secret
```

`GET /healthz` 不需要 secret，返回 `ok`。

组卡请求支持这些可选参数：

| 参数 | 用途 |
| --- | --- |
| `event_me_unit` | 模拟指定团体的回忆活动。全属性基础加成 25%，该团体原始角色基础加成 75%；不能与 `event_id`、`event_attr`、`event_unit` 或 WL 参数同时使用，也不适用于挑战 Live。 |
| `bonus_card_unit` / `bonus_card_attr` | 开启 `bonus_cards.force` 时限制模拟补入的当期卡团体和属性，已有卡牌仍保留在候选池中。 |
| `multi_unit_bonus_evaluation` | 多组合家具效果计算方式：`by_deck` 按队伍判断（默认）、`force_on` 始终启用、`force_off` 关闭。 |
| `member` | 挑战 Live 的卡位数量，取值 2–5。省略时按上传角色等级自动计算；显式传入优先，例如 `"member": 5` 可模拟五卡挑战。 |
| `require_cards[].skill_form` | 必选卡的技能形式：`"before_training"` 花前、`"after_training"` 花后，省略或 `null` 自动选择。仅适用于双技能卡；选择花前保留特训综合力，花后要求已特训。 |
| `keep_after_training_state` | 是否沿用上传卡面的 Bfes 技能形式，默认 `false`；自动打歌使用 `true`。单卡 `skill_form` 优先。 |
| `best_skill_as_leader` | 是否允许选择最优技能卡作队长，默认 `true`；固定实际编队算分时传 `false`，并把实际队长放在 `require_cards` 第一项。 |

专精和技能等级模拟应用于主队；WL 支援保留卡牌实际专精与技能等级。

挑战组卡默认由引擎根据上传角色等级计算卡位：1／13／18／22 级分别解锁 2／3／4／5 张。调用方只需指定角色，也可用 `member` 覆盖。启用日服主数据覆盖时，称号 `honors` 仍从本服读取；挑战卡位不依赖额外主数据表。

返回的每套卡组带全 PERFECT 的分数区间：`score_min`～`score_max`（与 `score` 同义）、`live_score_min`～`live_score_max`。下限按最不利的技能顺序，上限按最有利的顺序，有谱面数据时再加上帧级微操；`score_max_source` / `live_score_max_source` 为 `skill_order`、`micro`，只有一个值时为 `null`。

`musicmeta` 填 `music_metas.json` 本身或它所在的目录，本地路径和 http(s) URL 都可以，`musicmeta_fallback` 按同样规则依次尝试。同一目录下有 Asset-Updater 生成的 `rules.pb` 和 `charts/{歌曲}_{难度}.pb` 时按谱面算微操上限，没有时上限只按技能顺序算。本地 `music_metas.json` 更新后自动重新加载。

## 本地构建

依赖 CMake 3.20+、C++20 编译器和 OpenSSL 3（仅 Linux）。

```bash
git clone https://github.com/Resonalofi/Resona-Deck-Recommend.git
cd Resona-Deck-Recommend
git submodule update --init
git -C sekai-deck-recommend-cpp submodule update --init 3rdparty/json
```

Linux：

```bash
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel
./build/release/resona-deck-recommend \
  --config ./config.toml \
  --data ./sekai-deck-recommend-cpp/data
```

Windows（Developer PowerShell）：

```powershell
cmake -S . -B build/native
cmake --build build/native --config Release --parallel
.\build\native\Release\resona-deck-recommend.exe `
  --config .\config.toml `
  --data .\sekai-deck-recommend-cpp\data
```

从 `config.example.toml` 创建本机配置。

Core 更新后，把 submodule 指到新 commit 再提交：

```bash
git -C sekai-deck-recommend-cpp fetch
git -C sekai-deck-recommend-cpp checkout <commit>
git add sekai-deck-recommend-cpp
git commit -m "Bump sekai-deck-recommend-cpp"
```

## Docker

直接编即可：

```bash
docker buildx build --load -t resona-deck-recommend:local .
```

容器内必须监听 `0.0.0.0`；对外暴露范围由宿主的 publish 地址控制。先复制
`config.docker.example.toml` 并设置 secret、主数据源，再运行：

```bash
docker run --rm --name resona-deck-recommend \
  -p 0.0.0.0:23457:23457 \
  --mount type=bind,src="$PWD/config.docker.toml",dst=/etc/resona-deck-recommend/config.toml,readonly \
  --mount type=volume,src=resona-deck-data,dst=/var/lib/resona-deck-recommend \
  ghcr.io/resonalofi/resona-deck-recommend:latest
```

回源下载会写入
`/var/lib/resona-deck-recommend`，因此该目录应使用持久卷。

```bash
docker compose up -d
```

## CI/CD


- `ci.yml`：在 Linux x86_64、Windows x86_64 和 macOS arm64 runner 上编译原生程序，并上传三个独立构建产物。
- `release.yml`：推送 `v*` tag 后编译三个平台包，生成 SHA256，创建 GitHub Release。手动触发只编包，不发 Release。
- `docker.yml`：在 amd64 / arm64 原生机上构建镜像，合并成多架构 manifest 推到 `ghcr.io`。`main` 上再 `docker compose pull && up --no-build`，并请求 `http://127.0.0.1:23457/healthz`。
- Dependabot 每周检查 GitHub Actions 和 Docker 基础镜像。

`main` 自动部署需要 GitHub Environment `production` 和这些 secrets：`DEPLOY_HOST`、`DEPLOY_USER`、`DEPLOY_SSH_KEY`，可选 `DEPLOY_PORT`、`DEPLOY_DIR`（默认 `/opt/Resona-Deck-Recommend`）、`CONFIG_TOML`
