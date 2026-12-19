import { defineConfig, devices } from "@playwright/test";

/**
 * End-to-end tests : real browsers, the built web interface, and the real game server.
 *
 * By default, both are started here :
 *   - the game server, from CHESS_SERVER_BIN (default : ../build/src/main/chess, a -Dserver=true build)
 *   - the built web interface (vite preview), its /ws proxied to that server
 *
 * Set E2E_BASE_URL to test an already running site instead (e.g. docker compose, or a deployed one) :
 * the tests then run one at a time.
 */

const SERVER_PORT = 18765;
const WEB_PORT = 4317;
const serverBin = process.env.CHESS_SERVER_BIN ?? "../build/src/main/chess";
const external = process.env.E2E_BASE_URL;

export default defineConfig({
  testDir: "./e2e",
  fullyParallel: true,
  // Behind nginx, every test browser shares one address, limited to 1 new WebSocket per second (bursts of 20) :
  // one test at a time keeps under it
  workers: external ? 1 : undefined,
  forbidOnly: !!process.env.CI,
  retries: process.env.CI ? 2 : 0,
  reporter: process.env.CI ? [["list"], ["html", { open: "never" }]] : [["list"]],
  use: {
    baseURL: external ?? `http://localhost:${WEB_PORT}`,
    trace: "on-first-retry",
    screenshot: "only-on-failure",
    video: "retain-on-failure",
    actionTimeout: 10_000,
    locale: "en-US",
  },
  projects: [{ name: "chromium", use: { ...devices["Desktop Chrome"] } }],
  webServer: external
    ? undefined
    : [
        {
          command: `${serverBin} --server --port ${SERVER_PORT}`,
          url: `http://127.0.0.1:${SERVER_PORT}/health`,
          reuseExistingServer: !process.env.CI,
          stdout: "ignore",
        },
        {
          command: `vite build && vite preview --port ${WEB_PORT} --strictPort`,
          url: `http://localhost:${WEB_PORT}`,
          reuseExistingServer: !process.env.CI,
          env: { CHESS_SERVER: `ws://127.0.0.1:${SERVER_PORT}` },
          timeout: 120_000,
        },
      ],
});
