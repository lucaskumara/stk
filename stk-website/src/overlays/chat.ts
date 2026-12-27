import { mount } from 'svelte';
import ChatOverlay from './ChatOverlay.svelte';
// Fonts only: app.css paints a background, and an overlay must stay see-through.
import '../fonts.css';

mount(ChatOverlay, { target: document.getElementById('app')! });
