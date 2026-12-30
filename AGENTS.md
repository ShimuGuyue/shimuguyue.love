# AGENTS.md — shimuguyue.love

石木古月个人网站（[shimuguyue.love](https://shimuguyue.love)），`Vue3` 前端 / `C++` 后端 / `PostgreSQL` 数据库 / `Redis` 缓存。

当前项目的 AI Agent 基本行为规范及编程规范详见 `AGENTS/` 目录下的文档（来自于 [ShimuGuyue/agent-code-conventions](https://github.com/ShimuGuyue/agent-code-conventions.git)），以 `AGENTS/README.md` 为入口文件。若本文件（`AGENTS.md`）中有要求与规范文档不符，以本项目为准。

## 编码规范

### 前端

本规范适用于 `client/` 目录下的前端代码，技术栈为 Vue 3 + TypeScript + Vite + Pinia + Vue Router。

#### 基本规范

+   使用 Composition API 与 `<script setup lang="ts">`，不使用 Options API。
+   缩进使用 2 个空格，禁止制表符；文件使用 UTF-8（无 BOM）编码和 LF 换行，行尾不留空格，文件末尾保留一个换行。
+   TypeScript 与 CSS 中的字符串使用单引号，Vue 模板与 HTML 属性使用双引号。
+   TypeScript 语句末尾不写分号；多行对象、数组的最后一项保留尾随逗号。
+   模板中事件绑定使用 `@`，动态属性使用 `:`，不使用 `v-on:`、`v-bind:` 全称。
+   每条 CSS 声明独占一行，缩进 2 个空格。

#### 命名约定

+   组件文件与组件名使用多单词 PascalCase，页面组件以 `View.vue` 结尾，例如 `NavBar.vue`、`HomeView.vue`；根组件固定命名为 `App.vue`；模板中的组件标签使用 PascalCase。
+   目录、样式文件和静态资源文件使用小写字母与连字符；路由、store 与工具模块文件使用 camelCase，例如 `theme.ts`。
+   入口、配置与类型声明文件保持工具约定的名称，例如 `main.ts`、`index.ts`、`index.html`、`vite.config.ts`、`tsconfig.*.json`、`env.d.ts`。
+   变量、函数使用 camelCase；布尔值使用 `is`、`has`、`can` 等前缀；常量可使用 `UPPER_SNAKE_CASE`；类型、接口、枚举与类型别名使用 PascalCase。
+   Pinia store 命名为 `useXxxStore`，文件名与 store 名称对应，例如 `useThemeStore` 对应 `theme.ts`。
+   路由 `name` 使用唯一的小写英文名称；`path` 使用小写英文，多个单词使用连字符分隔。
+   CSS 类名使用小写字母、数字与连字符，可使用 BEM 风格的 `__` 和 `--` 表示元素与修饰符，例如 `header__nav-link`。
+   CSS 自定义属性使用小写字母、数字与连字符命名，可使用语义前缀，例如 `--color-nav-bg`、`--navbar-height`。
+   专有名词保持原有大小写，例如 `GitHub`、`Vue Router`。

#### 目录与文件

+   `src/views/`：页面组件。
+   `src/components/`：可复用组件。
+   `src/router/`：路由配置，集中在 `index.ts`。
+   `src/stores/`：Pinia store。
+   `src/styles/`：全局样式与主题变量，按主题或模块拆分并由 `main.ts` 引入。
+   `src/assets/`：参与构建的静态资源。
+   `public/`：需要固定访问路径、不参与构建处理的静态文件。
+   可复用的组合式逻辑放在 `src/composables/`，文件名与导出函数均使用 `useXxx` 形式。

#### Vue 组件

+   单文件组件按 `<script setup lang="ts">`、`<template>`、`<style scoped>` 的顺序书写，没有内容的块可以省略。
+   模板中避免复杂表达式，复杂计算放入 `computed` 或函数。
+   不要在同一元素上同时使用 `v-if` 与 `v-for`；列表渲染必须提供稳定的 `:key`，优先使用业务唯一标识。
+   子组件通过 `props`、`emits` 通信，优先使用类型声明：
    ```vue
    const props = defineProps<{ title: string }>()
    const emit = defineEmits<{ change: [value: string] }>()
    ```
+   不要直接修改 `props`；不要用 `div`、`span` 等非交互元素模拟按钮或链接。
+   图标按钮、无文字链接必须提供 `aria-label`；使用 `target="_blank"` 的外链必须加上 `rel="noopener noreferrer"`。
+   组件中避免直接操作 DOM；主题切换等全局 DOM 操作集中封装在 store 或工具函数中。
+   页面组件只负责页面布局与数据组合，可复用 UI 抽到 `src/components/`，跨页面状态抽到 Pinia store，可复用逻辑抽到 composable。

#### TypeScript

+   禁止使用 `any`；无法确定类型时使用 `unknown` 并通过类型收窄处理，确需例外时说明原因。
+   不使用非空断言 `!` 或类型断言 `as` 掩盖空值与类型问题；优先使用显式判断、可选链和类型守卫。
+   类型、接口、枚举与类型别名使用 PascalCase；有限取值优先使用字面量联合类型。

#### 状态、路由与主题

+   全局状态使用 Pinia；store 使用 setup store 写法（`defineStore(..., () => {...})`），组件中通过 `storeToRefs` 解构状态以保持响应式，action 可以直接解构。
+   跨组件共享的状态统一放入 Pinia store，不使用全局变量或事件总线传递状态。
+   路由集中配置在 `src/router/index.ts`，页面组件使用 `() => import('@/views/XxxView.vue')` 懒加载。
+   路由 `name` 保持唯一；页面标题写入 `meta.title`，由统一的路由钩子设置 `document.title`，不在页面中重复修改。
+   站内导航使用 `RouterLink`，不要用普通 `<a>` 标签跳转站内路由。
+   主题由 `stores/theme.ts` 统一管理，通过 `<html data-theme="light|dark">` 和 CSS 变量切换，不在组件中硬编码亮/暗配色。
+   依赖 `localStorage` 等浏览器存储的状态需要兼容读取异常与写入失败，持久化失败不能影响当前会话的功能。

#### 样式与资源

+   全局样式与主题变量放在 `src/styles/`，组件专属样式写在 `<style scoped>` 中；作用于 `html`、`body` 的样式使用 `:global(...)`，并保持最小化。
+   主题颜色分为亮色与暗色两套，通过 `:root` 与 `:root[data-theme='dark']` 定义；尺寸、过渡时长等通用变量使用 CSS 自定义属性（如 `--navbar-height`、`--transition-speed`），不在组件中重复写死主题配色。
+   布局优先使用正常文档流、Flex 与 Grid；使用绝对定位或 `!important` 时应说明必要性。
+   被 CSS 或 TypeScript 引用的图片等资源放在 `src/assets/`，由 Vite 生成带哈希的文件名；需要固定访问路径或由外部直接访问的资源才放在 `public/`，并使用绝对路径引用。

#### 移动端适配

前端设计需保证在 320px 宽度到桌面宽度之间均可正常使用：无页面级横向滚动、无内容遮挡、主要操作可触达。当前项目采用桌面优先 + `max-width` 媒体查询，主要断点为 1024px 与 768px。

+   视口设置：保留 `index.html` 中的 `viewport`（`width=device-width, initial-scale=1.0`），不要通过 `user-scalable=no` 等方式禁用缩放。
+   断点：默认沿用 1024px（收紧间距）与 768px（折叠导航、减小内容区留白）两个断点；新组件不要随意新增断点，确需额外断点时说明原因并保持一致。
+   布局与尺寸：优先使用正常文档流、Flex 与 Grid；宽度用 `%`、`max-width`、`clamp()` 等相对写法，避免固定像素宽度和固定高度；页面内容保持统一的最大宽度与左右内边距。
+   字号与换行：字号使用 `rem` 或 `clamp()`，保证移动端正文可读；长单词、URL、代码需使用 `overflow-wrap` 或 `word-break` 防止撑破容器。
+   触控目标：按钮、链接、菜单项等可点击区域的触控尺寸不小于 44×44px；图标按钮需要扩大热区，避免过小或紧贴。
+   交互状态：不要依赖 hover 完成关键操作或仅靠 hover 展示内容；新增的 hover 样式放在 `@media (hover: hover)` 中，同时保证 `:focus-visible` 与 `:active` 状态可用。
+   导航与菜单：窄屏导航折叠后需完整支持展开/收起、点击外部、Esc 与路由切换收起，并保留 `aria-expanded`、`aria-controls` 等属性；高度和触控尺寸符合移动端要求，现有实现见 `NavBar.vue`。
+   图片与媒体：图片等媒体使用 `max-width: 100%`、`height: auto`；固定比例的图片、iframe 等用 `aspect-ratio` 或等比例容器占位，避免加载抖动；非首屏资源按需懒加载。
+   背景图：使用 `cover` 时注意窄屏裁切，必要时通过 `background-position` 或媒体查询保证主体可见；亮、暗主题分别检查。
+   溢出处理：任何模块不得产生页面级横向滚动；表格、代码块、长内容使用自身的横向滚动容器，不要压缩到不可读或撑破页面。
+   视口高度与安全区：需要占满视口或使用固定定位的底部元素时，考虑移动端地址栏与安全区，使用 `100dvh`（提供 `100vh` 回退）和 `env(safe-area-inset-*)`。
+   表单：输入框使用合适的 `type` 与 `inputmode`，字号不小于 16px（避免 iOS 聚焦时自动缩放），宽度占满可用空间；提交按钮满足触控要求。
+   主题与动效：亮、暗主题在移动端都要检查对比度、背景和菜单样式；过渡动画响应 `prefers-reduced-motion: reduce`，移动端减少不必要的动画。
+   验证：至少在 320px、375px、768px、1024px、1440px 宽度下检查无横向溢出和遮挡；同时检查横竖屏切换、虚拟键盘弹出与真机表现。

#### 模块导入

+   导入顺序为外部依赖 → 项目内部模块 → 样式文件，各块之间空一行。
+   跨目录导入使用 `@/` 别名，同一目录内使用相对路径。
+   仅用于类型的导入使用 `import type`。

#### 注释

+   注释使用中文，只解释不直观的逻辑、设计取舍、跨文件约定或必要的使用说明，不写一眼能看出的逐行说明，也不要为简单组件堆砌注释。
+   注释应与代码同步更新，失效的注释及时删除。
+   函数或模块需要说明时可使用 JSDoc，不强制为每个函数和组件编写。

### 后端

本规范适用于 `server/` 目录下的后端代码，技术栈为 C++23 + CMake + vcpkg 清单模式。

基本规范详见 [C++ 编码规范](AGENTS/cpp.md)。

#### 配置

所有需要从外部文件读取并存储的配置需在项目初始化阶段进行。任意必须配置确实时需终止程序。

#### 日志

后端日志使用 spdlog 分级别进行记录。

对于配置文件缺失、系统异常等影响程序正常运行的问题，日志级别使用 `error`。

对于出现问题但可降级处理或可自恢复的情况，如连接池资源耗尽等，日志级别使用 `warn`。

对于 `src/` 根目录下的文件（即 `main` 函数和 `Application` 类），此处为程序入口，日志级别使用 `info`。

对于 `src/config/` 目录下的文件，此处为配置信息相关代码，日志级别使用 `info`。此处的所有初始化函数由 `src/config/config.cpp` 中的 `init()` 函数统一调用并记录日志。

## 文档

项目文档统一置于 `doc/` 目录下，使用 Markdown 编写、中文表述。

文档内容应与当前实现保持一致，相关代码或流程变化时同步更新对应文档。

### 功能介绍文档

见 [网站功能介绍](doc/网站功能介绍.md)，记录导航栏、主题、页面布局与各页面的操作方式。新增、删除页面或调整交互时同步更新。

功能介绍文档主要面向访问网站的用户，主要展示有什么、能做什么，而不需要透露具体细节。

### 项目部署文档

见 [项目部署流程](doc/项目部署流程.md)，记录从克隆仓库、配置环境到前端构建和后端编译运行的完整流程。依赖、构建命令或部署方式变化时同步更新。

项目部署文档主要面向希望将项目部署到服务器上的运营者，明确项目配置运行所需的流程，而无需关心内部细节。

### 代码架构文档

记录前端与后端的技术栈、目录结构、模块职责、关键数据流与扩展方式。

代码架构文档面向开发者及 AI Agent，应简洁明了地说明各模块的内容，但不要过度展示细节。

以各部分目录作为代码根目录，使用 2~4 级标题精确记录到 1~3 级目录。

#### 前端代码文档

见 [前端代码文档](doc/前端代码文档.md)，记录 `client/` 的目录结构、路由、状态管理、主题机制和组件职责等。

#### 后端代码文档

见 [后端代码文档](doc/后端代码文档.md)，记录 `server/` 的目录结构、模块划分、接口设计等。
