import { test as base, type Browser, type BrowserContextOptions } from "@playwright/test";

import { GamePage } from "./pages/GamePage";
import { HomePage } from "./pages/HomePage";

/**
 * A participant : its own browser context (its own session), and its pages.
 */
export interface Player {
  name: string;
  home: HomePage;
  game: GamePage;
}

interface Fixtures {
  /**
   * Open the home page as a new participant, already named.
   */
  newPlayer: (name: string, options?: BrowserContextOptions) => Promise<Player>;

  /**
   * Start a game : white creates it, black joins with the invitation link.
   */
  startGame: () => Promise<{ white: Player; black: Player; code: string }>;
}

async function openPlayer(browser: Browser, name: string, options?: BrowserContextOptions): Promise<Player> {
  const context = await browser.newContext(options);
  const page = await context.newPage();
  const player = { name, home: new HomePage(page), game: new GamePage(page) };
  await player.home.goto();
  await player.home.setName(name);
  return player;
}

export const test = base.extend<Fixtures>({
  newPlayer: async ({ browser, baseURL }, use) => {
    const contexts: Awaited<ReturnType<Browser["newContext"]>>[] = [];
    await use(async (name, options) => {
      const player = await openPlayer(browser, name, { baseURL, ...options });
      contexts.push(player.home.page.context());
      return player;
    });
    await Promise.all(contexts.map((context) => context.close()));
  },

  startGame: async ({ newPlayer }, use) => {
    await use(async () => {
      const white = await newPlayer("alice");
      const code = await white.home.create("White");
      await white.game.expectStatus("Waiting for your opponent");

      // Black plays on a phone-sized screen
      const black = await newPlayer("bob", { viewport: { width: 390, height: 844 } });
      await black.game.goto(code);
      await black.game.expectStatus("Your opponent's turn");
      await white.game.expectStatus("Your turn");

      return { white, black, code };
    });
  },
});

export { expect } from "@playwright/test";
