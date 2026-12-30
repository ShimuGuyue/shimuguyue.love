<script setup lang="ts">
import { onBeforeUnmount, onMounted, ref, watch } from 'vue'
import { storeToRefs } from 'pinia'
import { RouterLink, useRoute } from 'vue-router'

import { useThemeStore } from '@/stores/theme'

const theme = useThemeStore()
const { isDark } = storeToRefs(theme)
const { toggle } = theme

const route = useRoute()
const headerRef = ref<HTMLElement | null>(null)
const isMenuOpen = ref(false)

function toggleMenu(): void {
  isMenuOpen.value = !isMenuOpen.value
}

function closeMenu(): void {
  isMenuOpen.value = false
}

function handleDocumentClick(event: MouseEvent): void {
  if (!isMenuOpen.value) {
    return
  }

  const target = event.target
  if (target instanceof Node && headerRef.value && !headerRef.value.contains(target)) {
    closeMenu()
  }
}

function handleDocumentKeydown(event: KeyboardEvent): void {
  if (event.key === 'Escape') {
    closeMenu()
  }
}

onMounted(() => {
  document.addEventListener('click', handleDocumentClick)
  document.addEventListener('keydown', handleDocumentKeydown)
})

onBeforeUnmount(() => {
  document.removeEventListener('click', handleDocumentClick)
  document.removeEventListener('keydown', handleDocumentKeydown)
})

// 路由切换后收起菜单，避免点击当前页入口后菜单仍然展开
watch(
  () => route.fullPath,
  () => closeMenu(),
)
</script>

<template>
  <header ref="headerRef" class="navbar">
    <RouterLink to="/" class="navbar-logo">石木古月</RouterLink>
    <button
      type="button"
      class="header__theme-btn"
      :aria-label="isDark ? '切换到亮色主题' : '切换到暗色主题'"
      :title="isDark ? '切换到亮色主题' : '切换到暗色主题'"
      @click="toggle"
    >
      <span
        class="header__theme-icon"
        :style="{
          maskImage: `url(https://cdn.jsdelivr.net/npm/heroicons@2.1.1/24/solid/${isDark ? 'moon' : 'sun'}.svg)`,
        }"
      ></span>
    </button>
    <button
      type="button"
      class="header__menu-btn"
      :aria-label="isMenuOpen ? '关闭导航菜单' : '打开导航菜单'"
      :aria-expanded="isMenuOpen"
      aria-controls="primary-navigation"
      @click="toggleMenu"
    >
      <span class="header__menu-bar"></span>
      <span class="header__menu-bar"></span>
      <span class="header__menu-bar"></span>
    </button>
    <div class="navbar-spacer"></div>
    <div
      id="primary-navigation"
      class="navbar-menu"
      :class="{ 'navbar-menu--open': isMenuOpen }"
    >
      <nav class="header__nav" aria-label="主导航" @click="closeMenu">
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
  display: flex;
  align-items: center;
  justify-content: center;
  width: 24px;
  height: 24px;
  margin-left: 16px;
  padding: 0;
  border: none;
  background: none;
  cursor: pointer;
}

.header__theme-icon {
  display: block;
  width: 100%;
  height: 100%;
  background-color: var(--color-nav-text-secondary);
  mask-size: contain;
  mask-repeat: no-repeat;
  mask-position: center;
  -webkit-mask-size: contain;
  -webkit-mask-repeat: no-repeat;
  -webkit-mask-position: center;
  transition: background-color var(--transition-speed);
}

.header__theme-btn:hover .header__theme-icon {
  background-color: var(--color-nav-text);
}

.header__menu-btn {
  display: none;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  gap: 5px;
  width: 44px;
  height: 44px;
  margin-left: 4px;
  padding: 0;
  border: none;
  background: none;
  cursor: pointer;
}

.header__menu-bar {
  display: block;
  width: 22px;
  height: 2px;
  border-radius: 1px;
  background-color: var(--color-nav-text);
}

.header__menu-btn[aria-expanded='true'] .header__menu-bar:nth-child(1) {
  transform: translateY(7px) rotate(45deg);
}

.header__menu-btn[aria-expanded='true'] .header__menu-bar:nth-child(2) {
  opacity: 0;
}

.header__menu-btn[aria-expanded='true'] .header__menu-bar:nth-child(3) {
  transform: translateY(-7px) rotate(-45deg);
}

.navbar-spacer {
  flex: 1;
}

.navbar-menu {
  display: flex;
  align-items: center;
  align-self: stretch;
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

/* 中等宽度下收紧导航间距，避免折叠成菜单前溢出 */
@media (max-width: 1024px) {
  .header__nav {
    gap: 40px;
  }

  .header__divider {
    margin: 0 24px;
  }
}

@media (max-width: 768px) {
  .navbar {
    padding: 0 16px;
  }

  .navbar-logo {
    order: 0;
    font-size: 1.5rem;
  }

  .navbar-spacer {
    order: 1;
  }

  .header__theme-btn {
    order: 2;
    width: 44px;
    height: 44px;
    margin-left: 0;
  }

  .header__menu-btn {
    order: 3;
    display: flex;
  }

  .navbar-menu {
    position: absolute;
    top: 100%;
    right: 0;
    left: 0;
    display: none;
    flex-direction: column;
    align-items: stretch;
    align-self: auto;
    padding: 8px 16px 12px;
    background-color: var(--color-nav-bg);
    border-bottom: 1px solid var(--color-nav-border);
    box-shadow: 0 4px 12px rgba(0, 0, 0, 0.08);
  }

  .navbar-menu--open {
    display: flex;
  }

  .header__nav {
    flex-direction: column;
    align-items: stretch;
    align-self: auto;
    gap: 0;
  }

  .header__nav-link {
    display: flex;
    align-items: center;
    min-height: 44px;
    padding: 0 4px;
    font-size: 1rem;
    border-bottom: 1px solid var(--color-nav-border);
  }

  .header__nav-link:last-child {
    border-bottom: none;
  }

  .header__divider {
    display: none;
  }

  .header__social {
    padding: 12px 4px 0;
  }
}
</style>
