import { expect, test } from "./fixtures";
import { GamePage } from "./pages/GamePage";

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
    const invite = await page.getByRole("link", { name: "Invite a friend" }).boundingBox();
    expect(invite!.y + invite!.height).toBeLessThanOrEqual(844);
  });

  test("engine settings persist", async ({ page }) => {
    await page.goto("/");
    const level = page.getByRole("radiogroup", { name: "Engine level" });
    const color = page.getByRole("radiogroup", { name: "Your color against the engine" });
    await level.getByRole("radio", { name: "Hard" }).click();
    await color.getByRole("radio", { name: "Black" }).click();

    await page.reload();
    await expect(level.getByRole("radio", { name: "Hard" })).toBeChecked();
    await expect(color.getByRole("radio", { name: "Black" })).toBeChecked();
    await expect(page.getByRole("button", { name: "Play the engine against Zug" })).toBeVisible();
  });

  test("sends unknown paths and invalid game links home", async ({ page }) => {
    await page.goto("/nowhere");
    await expect(page.getByRole("button", { name: "Create a game" })).toBeVisible();

    await page.goto("/game/not-a-code");
    await expect(page.getByRole("button", { name: "Create a game" })).toBeVisible();
  });
});
