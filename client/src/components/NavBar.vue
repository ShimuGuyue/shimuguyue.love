<script setup lang="ts">
import { storeToRefs } from 'pinia'
import { RouterLink } from 'vue-router'

import { useThemeStore } from '@/stores/theme'

const theme = useThemeStore()
const { isDark } = storeToRefs(theme)
const { toggle } = theme
</script>

<template>
  <header class="navbar">
    <RouterLink to="/" class="navbar-logo">石木古月</RouterLink>
    <button
      type="button"
      class="header__theme-btn"
      :aria-label="isDark ? '切换到亮色主题' : '切换到暗色主题'"
      :title="isDark ? '切换到亮色主题' : '切换到暗色主题'"
      :style="{
        maskImage: `url(https://cdn.jsdelivr.net/npm/heroicons@2.1.1/24/solid/${isDark ? 'moon' : 'sun'}.svg)`,
      }"
      @click="toggle"
    ></button>
    <div class="navbar-spacer"></div>
    <nav class="header__nav" aria-label="主导航">
      <RouterLink to="/" class="header__nav-link">首页</RouterLink>
      <RouterLink to="/blogs" class="header__nav-link">博客</RouterLink>
      <RouterLink to="/projects" class="header__nav-link">项目</RouterLink>
      <RouterLink to="/about" class="header__nav-link">关于</RouterLink>
      <RouterLink to="/links" class="header__nav-link">友链</RouterLink>
    </nav>
    <div class="header__divider"></div>
    <div class="header__social">
      <a
        href="https://github.com/ShimuGuyue"
        target="_blank"
        rel="noopener noreferrer"
        aria-label="GitHub"
        class="header__social-icon"
        style="mask-image: url(https://cdn.jsdelivr.net/npm/simple-icons@11.15.0/icons/github.svg)"
      ></a>
    </div>
  </header>
</template>

<style scoped>
.navbar {
  box-sizing: border-box;
  position: sticky;
  top: 0;
  z-index: 10000;
  display: flex;
  align-items: center;
  height: var(--navbar-height);
  padding: 0 32px;
  background-color: var(--color-nav-bg);
  border-bottom: 1px solid var(--color-nav-border);
  box-shadow: 0 1px 4px rgba(0, 0, 0, 0.06);
  transition: all var(--transition-speed);
}

.navbar-logo {
  font-size: 1.8rem;
  font-weight: 700;
  color: var(--color-nav-text);
  text-decoration: none;
  transition: color var(--transition-speed);
}

/* 图标形状由模板内联的 mask-image 提供，background-color 控制图标颜色 */
.header__theme-btn {
  width: 24px;
  height: 24px;
  margin-left: 16px;
  padding: 0;
  border: none;
  background-color: var(--color-nav-text-secondary);
  mask-size: contain;
  mask-repeat: no-repeat;
  mask-position: center;
  -webkit-mask-size: contain;
  -webkit-mask-repeat: no-repeat;
  -webkit-mask-position: center;
  cursor: pointer;
  transition: background-color var(--transition-speed);
}

.header__theme-btn:hover {
  background-color: var(--color-nav-text);
}

.navbar-spacer {
  flex: 1;
}

.header__nav {
  align-self: stretch;
  display: flex;
  align-items: center;
  gap: 80px;
}

.header__nav-link {
  font-size: 1.125rem;
  color: var(--color-nav-text-secondary);
  text-decoration: none;
  transition: color var(--transition-speed);
}

.header__nav-link:hover {
  color: var(--color-nav-text);
}

.header__nav-link.router-link-active {
  font-weight: 700;
  color: var(--color-nav-text);
}

.header__divider {
  width: 1px;
  height: 24px;
  margin: 0 40px;
  background-color: var(--color-nav-border);
  transition: background-color var(--transition-speed);
}

.header__social {
  display: flex;
  align-items: center;
  gap: 12px;
}

.header__social-icon {
  display: block;
  width: 24px;
  height: 24px;
  background-color: var(--color-nav-text-secondary);
  mask-size: contain;
  mask-repeat: no-repeat;
  mask-position: center;
  -webkit-mask-size: contain;
  -webkit-mask-repeat: no-repeat;
  -webkit-mask-position: center;
  transition: background-color var(--transition-speed);
}

.header__social-icon:hover {
  background-color: var(--color-nav-text);
}
</style>
