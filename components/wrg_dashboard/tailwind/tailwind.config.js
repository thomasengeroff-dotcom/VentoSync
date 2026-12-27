// VentoSync HRV – Tailwind configuration of the dashboard (components/wrg_dashboard)
// Copyright (c) 2026 Thomas Engeroff — GPL v3 (see LICENSE)
// Created: 2026-10-22, Modified: 2026-12-27
//
// Input of build_css.sh, which writes ../dashboard.css (only the classes that
// dashboard.html uses). Classes built in JavaScript must appear as complete
// strings in dashboard.html, or Tailwind does not find them.
module.exports = {
  content: {relative: true, files: ['../dashboard.html']},
  darkMode: 'class',
  theme: {
    extend: {
      colors: {
        bg: '#0a1419',
        card: '#12212a',
        accent: '#03dac6',
        accentHover: '#01b4a0',
        danger: '#cf6679',
        warn: '#f2b84b',
        // Greys with the blue-green tint of the background
        gray: {200: '#dfe9ee', 300: '#bccbd3', 400: '#8fa3ae', 500: '#7a909c', 600: '#38505d', 700: '#243a46', 800: '#1a2c36'},
      }
    }
  }
};
