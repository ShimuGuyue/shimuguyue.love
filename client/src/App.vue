<script setup lang="ts">
import { RouterView } from 'vue-router'
import NavBar from '@/components/NavBar.vue'
</script>

<template>
  <NavBar />
  <main>
    <RouterView />
  </main>
</template>

<style scoped>
/* scoped 样式需通过 :global 才能作用于 body，清除浏览器默认外边距 */
:global(body) {
  margin: 0;
}

main {
  width: 100%;
  max-width: 1200px;
  margin: 0 auto;
  padding: 32px;
}

@media (max-width: 768px) {
  main {
    padding: 24px 16px;
  }
}
</style>
