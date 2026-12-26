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
</style>
