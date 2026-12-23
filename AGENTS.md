# AGENTS.md — shimuguyue.love

石木古月个人网站（[shimuguyue.love](https://shimuguyue.love)），`Vue3` 前端 / `C++` 后端 / `PostgreSQL` 数据库 / `Redis` 缓存。

当前项目的 AI Agent 行为规范及其它编程规范详见 `AGENTS/` 目录下的文档（来自于 [ShimuGuyue/agent-code-conventions](https://github.com/ShimuGuyue/agent-code-conventions.git)），以 `AGENTS/README.md` 为入口文件。若本文件（`AGENTS.md`）中有要求与规范文档不符，以本项目为准。

## 构建 / 运行

### 前端（`client/`）

```bash
cd client/
npm install
npm run dev          # 开发服务器（热重载）—— 自动代理 /api 到 localhost:8080
npm run build        # 生产构建（先 type-check，再 vite build）
npm run preview      # 预览生产构建
```

### 服务端（`server/`）

依赖由 vcpkg 清单模式管理（`server/vcpkg.json`，含 `libpqxx`、`libsodium`、`httplib`、`nlohmann-json`、`yaml-cpp`、`spdlog`、`redis-plus-plus`），CMake 配置时自动安装，需先设 `VCPKG_ROOT`。

```bash
cd server/
cmake -B build --preset default
cmake --build build
./build/server
```

### 数据库（`sql/`）

初始化脚本为 `create_*.sql`，创建仓库并赋予初始条目。初始化脚本可按任意顺序执行，约定不同脚本创建的仓库之间不得有前置依赖。

## 架构

```
前端 (Vue 3, Vite, 端口 5173)
  │  dev 时 Vite 代理 /api → localhost:8080
  │  /photo_wall → localhost:8080
  ▼
服务端 (C++23, httplib, 端口由 SERVER_PORT 决定)
  │  连接池（libcpp-pg-pool / lklibs::PgPool，DB_POOL_SIZE 条常驻连接），
  │  db::with_db() 并发获取独占连接，池满时带超时等待（取用失败由 handler
  │  统一返回 503），取用即探活、连接失效原地重建
  │  公开 GET 接口 cache-aside 缓存（redis++，REDIS_POOL_SIZE 条连接），
  │  未命中时直查数据库，200 成功响应写缓存；写接口成功后失效相关缓存
  ▼
PostgreSQL

Redis（缓存层，可随时丢弃；故障时仅记日志并降级直查数据库）
```

- **博客**：双重存储 —— PostgreSQL 行 + `FILE_PATH/blogs/<title>.md` 文件（带 YAML frontmatter：标题、分类、标签、描述、更新时间等）。数据库以 `id` 标识博客，`title` 唯一并作为 `.md` 文件名来源（仅对 `%`、`/`、`\` 与控制字符做百分号转义，其余字符原样使用），所有博客文件平铺在博客存储目录根目录下。博客字段不做特殊字符限制，frontmatter 中的字符串均以 YAML 双引号标量写入。
- **三处博客计数**：三张表各带一个计数，由服务端在博客增删改时随关联一起维护，筛选器按计数 > 0 过滤（计数为 0 的项不展示）：
    - `blog_categories.count`：属于该分类的博客数；
    - `blog_tags.count`：使用该标签的博客数；
    - `category_tag_relations.count`：同时属于该分类与该标签的博客数（新建加 1、修改撤下旧组合减 1 再为新组合加 1、删除减 1）。
    - `blog_categories.count` / `blog_tags.count` 由 `refresh_category_tag_counts()` 在关联变化后**按实际关联重算**（而非累加），只重算本次涉及的分类 / 标签，避免多次增减产生漂移。
    - 查询：`GET /api/categories` 只返回 `count > 0` 的分类，**不支持按标签反查分类**（分类的展示只取决于自身计数，与已选标签无关）；`GET /api/tags?category_ids=...` 只返回 `count > 0` 的标签，传入分类时进一步只返回这些分类下 `category_tag_relations.count > 0` 的标签。`category_ids` 可不传，参数为空串按不传处理；前后端都按 ID 升序去重后拼接，保证同一筛选对应同一缓存键。
    - 响应：分类 / 标签列表项均为 `{ id, name, count }`，前端只用服务端过滤后的结果，不重复计算。
- **分类 / 标签的增删口径**：分类与标签按名称取用——已存在则直接关联，不存在则创建，**从不删除**（原有的孤儿清理已移除）。因此 `count` 减到 0 时关联行与分类 / 标签记录都保留在库中，只是不再出现在筛选器里；重新有博客使用时计数回升、重新出现在筛选器中。
- **照片墙**：文件存于 `FILE_PATH/photo_wall/`，元数据存于数据库，文件名与对应 `id` 同名。
- **关于我**：`tools/rebuild.sh` 在每次 `npm run build` 前调用 `tools/pull-readme.sh` 从 GitHub 拉取 README 仓库到 `$FILE_PATH/README`；前端构建时由 `client/vite.config.ts` 直接读取 `README.md`（缺失则构建报错）并以构建常量注入 `About.vue`。
- **友链**：`tools/rebuild.sh` 在每次 `npm run build` 前调用 `tools/pull-friend-links.sh` 从 Github 拉取数据仓库到 `FILE_PATH/friend_links/`；前端构建时读取 `meta.yaml`（id / title / url / description）并匹配 `${id}.*` 头像，经 `virtual:friend-links` 虚拟模块注入 `Friends.vue`。头像是纯静态产物：构建期交由 Vite 资源管线按内容哈希命名并复制进产物目录 `assets/<id>-<hash>.<ext>`，dev 时由 Vite 以 `/@fs/` 读取源文件。`meta.yaml` 内部格式约定参考 [shimuguyue.love-friend_links/meta.yaml](https://github.com/ShimuGuyue/shimuguyue.love-friend_links/blob/main/meta.yaml)。
- **认证**：Bearer token，存于 `sessions` 表，过期时间由环境变量 `SESSION_TTL_MINUTES` 控制（分钟），权限 JSON 序列化存库；前端到期自动退出登录。
- **缓存**：公开 GET 接口（分类 / 标签 / 博客列表与详情 / 图片）经 Redis 缓存，统一键前缀 `api-cache:`；博客 / 图片写接口成功后在事务提交后失效相关缓存，TTL 兜底。
- **配置**：`conf/.env`（环境变量）+ `conf/cache.yml`（公开 GET 接口缓存有效期）+ `conf/page_size.yml`（分页每页条数），由 `config::init()` 统一初始化并全部存入 ConfigMap（字符串键值），缺失或非法则 `exit(1)`。

## 关键环境变量

| 变量 | 用途 | 使用者 |
|---|---|---|
| `SERVER_HOST` | 监听地址 | server |
| `SERVER_PORT` | 监听端口 | server |
| `FRONTEND_ORIGIN` | CORS 允许的前端地址 | server |
| `FILE_PATH` | 文件根目录；服务端启动时创建/检测博客、照片墙、友链与 README 目录，`$FILE_PATH/README` 由 `pull-readme.sh`、`$FILE_PATH/friend_links` 由 `pull-friend-links.sh` 拉取，前端构建时读取 | server, tools, client (vite) |
| `FRIENDS_REPO` | 友链数据仓库地址（`pull-friend-links.sh` 拉取用，必填） | tools |
| `FIXED_SALT` | Argon2id 固定盐哈希盐值（32 位 hex = 16 字节） | server |
| `PGHOST` / `PGPORT` / `PGDATABASE` / `PGUSER` / `PGPASSWORD` | 数据库连接 | server |
| `DB_POOL_SIZE` | 数据库连接池大小（正整数，必填） | server |
| `SESSION_TTL_MINUTES` | 登录会话过期时间（分钟，正整数，必填） | server |
| `REDIS_HOST` / `REDIS_PORT` | Redis 地址与端口（必填） | server |
| `REDIS_PASSWORD` | Redis 密码（可选，空字符串表示无密码） | server, tools |
| `REDIS_POOL_SIZE` | Redis 连接池大小（正整数，必填） | server |
| `BUILD_DIR` | 前端构建输出目录（默认 `dist`） | client (vite) |

## 编码约定

### C++（C++23）

基本编码规范见 `AGENTS/cpp.md`。

- **日志记录**：`http/handlers/*.cpp` 中所有的 `API` 调用逻辑中，开头首先记录“收到...请求。”，内部逻辑调用失败/成功后记录日志；缓存建立/失效记录日志；**操作名**：每个 `handle_*` 函数开头声明 `constexpr std::string_view ACTION = "<操作名>";`，入口 / 失败 / 成功三类日志分别写成 `"收到 {} 请求…"`、`"{}失败：…"`、`"{}成功…"`，并把 `ACTION` 作为第一个参数（`http::with_db()` 的入参也传 `ACTION`），不再重复书写中文操作名；给前端返回 JSON 信息时，使用 `nlohmann::json xxx; xxx[yyy] = zzz; res.set_content(xxx.dump(), application/json);` 的格式，拒绝 `res.set_content(R"({"yyy":zzz})", "application/json");` 的格式。
- **日志级别**：影响程度由高到低为 `error` → `warn` → `info` → `debug` → `trace`；判断依据是“这次操作对服务器的影响”与“是否已降级/可自愈”，而不是“这次请求成功还是失败”。
    - `error`：依赖或系统的**硬失败**，功能已不可用、需要人工介入。例如：`conf/.env` 与 `conf/*.yml` 缺失或字段非法；连接池创建失败、失效连接重建失败；Argon2id 返回系统错误码；文件读写失败；SQL 执行失败；必需的数据表缺失；数据导出打包失败。
    - `warn`：出现异常但**服务仍能继续**——可自愈、已降级，或只是资源紧张。例如：取用空闲连接超时（`db::with_db()` 取连接失败时由 `http::with_db()` 记 `warn` 并统一返回 503）、连接探活失败后原地重建、配置文件中个别行无效被忽略。判断标准：请求方可能收到失败响应，但服务整体可用且存在兜底路径。
    - `info`：**会修改数据库信息 / 文件的操作**与登录等**敏感操作**，其成功与失败都记 `info`（成功日志如 `更新用户成功：用户 {}。`）；这类接口的入口日志（“收到...请求。”）与内部全部分支——含请求体 / 字段校验失败（400）、未登录与权限不足（401 / 403）——同样用 `info`，让“谁尝试改过数据”在 `info` 级别可追溯。例如：登录与会话签发、用户与权限的增删改、博客与图片的保存 / 修改 / 删除、缓存写入与失效、数据导出、连接池创建完成、过期会话清理。
    - `debug`：**对服务器本身不产生任何影响**的操作，主要是信息读取与被拒绝的请求。例如：公开 GET 接口（分类 / 标签 / 博客列表与详情 / 图片）的入口日志与成功日志、只读接口的请求体 / 字段校验失败（400）与未登录、权限不足（401 / 403）、缓存命中与未命中。
    - `trace`：仅在排查问题时需要的极细粒度内部步骤，默认不启用（当前项目未使用）。

### 前端

- **Vue**：`<script setup lang="ts">`，`<style scoped>` 默认。
- **TypeScript**：`@vue/tsconfig` 基座，`noUncheckedIndexedAccess` 开启。路径别名 `@/` 映射到 `src/`。
- **导入**：Node 内置模块用 `node:url` 格式；ES module（`"type": "module"`）。
- **网络请求**：无 API 封装模块，直接用 `fetch()`。认证 token 从 `useAuthStore()` 取出，拼接 `Authorization: Bearer <token>` 请求头。

## 目录结构

将项目目录结构写入到文档：`doc/项目结构.md`，使用 2-4 级标题精确区分到 1-3 级目录。

## 注意事项

- 博客详情 URL 使用标题：`/blogs/:title`（标题仅用于 URL 展示，详情接口只按 `id` 获取；前端先通过博客列表把标题映射为 `id`）；博客编辑 URL 使用 `id`：`/blog-edit/:id`。
- **测试数据保留**：AI 在开发/测试过程中创建的数据库测试条目不需要删除，保留即可。
