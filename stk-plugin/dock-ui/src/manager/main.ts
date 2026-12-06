import { mount } from 'svelte';
import App from './App.svelte';
import '../app.css';

if (import.meta.env.DEV) {
  // Vite drops this branch from the shipped build.
  const { mock } = await import('./dev/mock-obs');
  mock.seed();
  mock.attach();
}

mount(App, { target: document.getElementById('app')! });
