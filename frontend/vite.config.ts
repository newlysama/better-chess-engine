import tailwindcss from "@tailwindcss/vite";
import react from "@vitejs/plugin-react";
import { defineConfig } from "vitest/config";

// The game server (./chess --server), proxied on /ws during development
const serverUrl = process.env.CHESS_SERVER ?? "ws://127.0.0.1:8080";

export default defineConfig({
  plugins: [react(), tailwindcss()],
  server: {
    proxy: {
      "/ws": { target: serverUrl, ws: true },
    },
  },
  preview: {
    proxy: {
      "/ws": { target: serverUrl, ws: true },
    },
  },
  test: {
    environment: "node",
    // Unit tests only : the end-to-end tests (e2e/) run with Playwright
    include: ["src/**/*.test.ts"],
  },
});
