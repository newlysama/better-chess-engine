import { expect, test } from "./fixtures";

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

  test("doesn't offer to play the engine yet", async ({ newPlayer }) => {
    const { home } = await newPlayer("alice");
    await expect(home.page.getByRole("button", { name: "Not available yet" })).toBeDisabled();
  });

  test("sends unknown paths and invalid game links home", async ({ page }) => {
    await page.goto("/nowhere");
    await expect(page.getByRole("button", { name: "Create a game" })).toBeVisible();

    await page.goto("/game/not-a-code");
    await expect(page.getByRole("button", { name: "Create a game" })).toBeVisible();
  });
});
