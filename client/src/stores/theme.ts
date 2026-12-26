/**
 * 主题状态：优先读取 localStorage 中的选择，否则跟随系统主题；
 * 当前主题写入 <html data-theme>，供 CSS 变量选择器使用。
 */
import { computed, ref } from 'vue'
import { defineStore } from 'pinia'

export type Theme = 'light' | 'dark'

const STORAGE_KEY = 'theme'

function getInitialTheme(): Theme {
  try {
    const stored = localStorage.getItem(STORAGE_KEY)
    if (stored === 'light' || stored === 'dark') {
      return stored
    }
  } catch {
    // localStorage 不可用时忽略异常，继续使用系统主题
  }

  return window.matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light'
}

function applyTheme(theme: Theme): void {
  document.documentElement.dataset.theme = theme
}

export const useThemeStore = defineStore('theme', () => {
  const theme = ref<Theme>(getInitialTheme())
  const isDark = computed(() => theme.value === 'dark')

  // 初始化时立即应用，避免首屏使用错误配色
  applyTheme(theme.value)

  function setTheme(value: Theme): void {
    theme.value = value
    applyTheme(value)

    try {
      localStorage.setItem(STORAGE_KEY, value)
    } catch {
      // 无法持久化时仍保留本次会话的主题切换
    }
  }

  function toggle(): void {
    setTheme(isDark.value ? 'light' : 'dark')
  }

  return { theme, isDark, setTheme, toggle }
})
