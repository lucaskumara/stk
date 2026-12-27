import { mount } from 'svelte';
import OverlayBuilder from './OverlayBuilder.svelte';
import '../app.css';

mount(OverlayBuilder, { target: document.getElementById('app')! });
