import { expect, test } from "./fixtures";
import { GamePage } from "./pages/GamePage";
import { HomePage } from "./pages/HomePage";

test.describe("Home page", () => {
  test("connects to the server and remembers the name", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    const page = alice.home.page;

    await page.reload();
    await expect(alice.home.nameInput).toHaveValue("alice");
    await expect(page.locator("header")).toContainText("alice");
  });

  test("only accepts well-formed invitation codes", async ({ newPlayer }) => {
    const { home } = await newPlayer("alice");

    await home.openCode();
    await home.codeInput.fill("ABC");
    await expect(home.play).toBeDisabled();
    await expect(home.watch).toBeDisabled();

    // 0, 1, I, L and O are never used in codes
    await home.codeInput.fill("K0MQ2X");
    await expect(home.play).toBeDisabled();

    await home.codeInput.fill("k7mq2x");
    await expect(home.codeInput).toHaveValue("K7MQ2X");
    await expect(home.play).toBeEnabled();
    await expect(home.watch).toBeEnabled();
  });

  test("reports an unknown game and stays home", async ({ newPlayer }) => {
    const { home } = await newPlayer("alice");

    await home.join("ZZZZZZ");
    await expect(home.page.getByText("Room not found: ZZZZZZ")).toBeVisible();
    await expect(home.page).toHaveURL(/\/$/);
  });

  test("a tap before the socket opens still starts the game", async ({ page }) => {
    // Hold the WebSocket for 1 s before it reaches the server
    await page.routeWebSocket(/\/ws$/, async (ws) => {
      await new Promise((resolve) => setTimeout(resolve, 1000));
      ws.connectToServer();
    });
    const game = new GamePage(page);

    await page.goto("/");
    // Short timeout : the button must take the tap while the socket is still held
    await page.getByRole("button", { name: "Play the engine" }).click({ timeout: 500 });
    await expect(page.getByText("Not connected to the server")).toHaveCount(0);
    await expect(game.status).toHaveText(/^(Your turn|The engine is thinking…)$/);
  });

  test("engine CTA is above the fold on a phone", async ({ page }) => {
    await page.setViewportSize({ width: 390, height: 844 });
    await page.goto("/");
    const box = await page.getByRole("button", { name: "Play the engine" }).boundingBox();
    expect(box).not.toBeNull();
    expect(box!.y).toBeLessThanOrEqual(700);
    expect(box!.y + box!.height).toBeLessThanOrEqual(844);
    // The way to a friend game shows too
    const invite = await page.getByRole("button", { name: "Invite a friend" }).boundingBox();
    expect(invite!.y + invite!.height).toBeLessThanOrEqual(844);
  });

  test("engine settings persist", async ({ page }) => {
    await page.goto("/");
    const level = page.getByRole("radiogroup", { name: "Engine level" });
    const color = page.getByRole("radiogroup", { name: "Your color against the engine" });
    await level.getByRole("radio", { name: "Max" }).click();
    await color.getByRole("radio", { name: "Black" }).click();

    await page.reload();
    await expect(level.getByRole("radio", { name: "Max" })).toBeChecked();
    await expect(color.getByRole("radio", { name: "Black" })).toBeChecked();
    await expect(page.getByRole("button", { name: "Play the engine against Kaïssa" })).toBeVisible();
  });

  test("sends unknown paths and invalid game links home", async ({ page }) => {
    await page.goto("/nowhere");
    await expect(page.getByRole("button", { name: "Invite a friend" })).toBeVisible();

    await page.goto("/game/not-a-code");
    await expect(page.getByRole("button", { name: "Invite a friend" })).toBeVisible();
  });

  test("the invite sheet opens, and closes on Escape and on the backdrop", async ({ page }) => {
    const home = new HomePage(page);
    await home.goto();
    await home.openInvite();
    await page.keyboard.press("Escape");
    await expect(home.createGame).toBeHidden();

    await home.openInvite();
    // The backdrop is the <dialog> box outside its content: click its top-left corner (above the sheet)
    await page.mouse.click(5, 5);
    await expect(home.createGame).toBeHidden();
  });

  for (const viewport of [
    { width: 390, height: 844 },
    { width: 1440, height: 900 },
    { width: 375, height: 667 },
  ]) {
    test(`home fits without scrolling at ${viewport.width}×${viewport.height}`, async ({ page }) => {
      await page.setViewportSize(viewport);
      await page.goto("/");
      const cta = page.getByRole("button", { name: "Play the engine" });
      await expect(cta).toBeVisible();

      // A string: the e2e TypeScript project has no DOM types
      const scroll = await page.evaluate<number>("document.scrollingElement.scrollHeight");
      expect(scroll).toBeLessThanOrEqual(viewport.height + 1);
      // The CTA and the lowest row (invite / code) sit fully inside the viewport
      for (const target of [cta, page.getByRole("button", { name: "I have a code" })]) {
        const box = (await target.boundingBox())!;
        expect(box.y).toBeGreaterThanOrEqual(0);
        expect(box.y + box.height).toBeLessThanOrEqual(viewport.height);
      }
    });
  }

  test("home works without WebGL", async ({ page }) => {
    // No WebGL: the browser hands out no webgl / webgl2 context (a string: no DOM types in the e2e project)
    await page.addInitScript(`
      const getContext = HTMLCanvasElement.prototype.getContext;
      HTMLCanvasElement.prototype.getContext = function (type, ...rest) {
        return type === "webgl" || type === "webgl2" ? null : getContext.call(this, type, ...rest);
      };
    `);
    const errors: string[] = [];
    page.on("console", (message) => message.type() === "error" && errors.push(message.text()));
    page.on("pageerror", (error) => errors.push(error.message));

    await page.setViewportSize({ width: 390, height: 844 });
    await page.goto("/");
    const board = page.getByTestId("home-board");
    await expect(board.locator("img")).toBeVisible();
    await expect(page.getByRole("button", { name: "Play the engine" })).toBeInViewport({ ratio: 1 });
    await page.waitForTimeout(1500);
    await expect(board.locator("canvas")).toHaveCount(0);
    expect(errors).toEqual([]);
  });

  test.describe("with reduced motion", () => {
    test.use({ reducedMotion: "reduce" });

    test("reduced motion shows the poster only", async ({ page }) => {
      const scenes: string[] = [];
      page.on("request", (request) => /HomeScene|three/i.test(request.url()) && scenes.push(request.url()));

      await page.goto("/");
      const board = page.getByTestId("home-board");
      await expect(board.locator("img")).toBeVisible();
      await page.waitForTimeout(1500);
      await expect(board.locator("canvas")).toHaveCount(0);
      expect(scenes).toEqual([]);
    });
  });
});
