import { mount } from 'svelte';
import App from './App.svelte';
import '../app.css';

if (import.meta.env.DEV) {
  // Vite drops this branch from the shipped build.
  const { mock } = await import('./dev/mock-obs');
  const { default: DevPanel } = await import('./dev/DevPanel.svelte');
  mock.seed();
  mock.attach();
  document.body.classList.add('dev');
  mount(DevPanel, { target: document.body });
}

mount(App, { target: document.getElementById('app')! });
