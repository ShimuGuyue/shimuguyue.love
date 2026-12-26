<script setup lang="ts">
import { RouterLink } from 'vue-router'
</script>

<template>
  <header class="navbar">
    <RouterLink to="/" class="navbar-logo">石木古月</RouterLink>
    <div class="navbar-spacer"></div>
    <nav class="header__nav" aria-label="主导航">
      <RouterLink to="/" class="header__nav-link">首页</RouterLink>
      <RouterLink to="/blogs" class="header__nav-link">博客</RouterLink>
      <RouterLink to="/projects" class="header__nav-link">项目</RouterLink>
      <RouterLink to="/about" class="header__nav-link">关于</RouterLink>
      <RouterLink to="/links" class="header__nav-link">友链</RouterLink>
    </nav>
    <!-- 分割线 -->
    <div class="header__divider"></div>
    <!-- 个人链接 -->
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
  height: var(--navbar-height, 80px);
  padding: 0 32px;
  background-color: var(--color-nav-bg, #ffffff);
  border-bottom: 1px solid var(--color-border, #e5e7eb);
  box-shadow: 0 1px 4px rgba(0, 0, 0, 0.06);
  transition: all var(--transition-speed, 0.2s);
}

.navbar-logo {
  font-size: 1.8rem;
  font-weight: 700;
  color: var(--color-text, #111827);
  text-decoration: none;
  transition: color var(--transition-speed, 0.2s);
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
  color: var(--color-text-secondary, #6b7280);
  text-decoration: none;
  transition: color var(--transition-speed, 0.2s);
}

.header__nav-link:hover {
  color: var(--color-text, #111827);
}

.header__nav-link.router-link-active {
  font-weight: 700;
  color: var(--color-text, #111827);
}

.header__divider {
  width: 1px;
  height: 24px;
  margin: 0 40px;
  background-color: var(--color-border, #e5e7eb);
  transition: background-color var(--transition-speed, 0.2s);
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
  background-color: var(--color-text-secondary, #6b7280);
  mask-size: contain;
  mask-repeat: no-repeat;
  mask-position: center;
  -webkit-mask-size: contain;
  -webkit-mask-repeat: no-repeat;
  -webkit-mask-position: center;
  transition: background-color var(--transition-speed, 0.2s);
}

.header__social-icon:hover {
  background-color: var(--color-text, #111827);
}
</style>
