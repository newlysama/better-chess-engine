import { expect, test, type Page } from "@playwright/test";

import { GamePage } from "./pages/GamePage";

// A French browser: the page objects' English labels don't apply, so the steps use the French copy
test.use({ locale: "fr-FR" });

async function playEngineInFrench(page: Page): Promise<GamePage> {
  await page.goto("/");
  await page.getByRole("radiogroup", { name: "Niveau du moteur" }).getByRole("radio", { name: "Facile" }).click();
  await page
    .getByRole("radiogroup", { name: "Ta couleur contre le moteur" })
    .getByRole("radio", { name: "Blancs" })
    .click();
  await page.getByRole("button", { name: "Jouer contre le moteur" }).click();
  const game = new GamePage(page);
  await game.expectStatus("À toi de jouer");
  return game;
}

async function chooseLanguage(page: Page, language: "English" | "Français") {
  await page.getByRole("button", { name: /^(Settings|Réglages)$/ }).click();
  await page.getByRole("radio", { name: language }).click();
  await page.getByRole("button", { name: /^(Close|Fermer)$/ }).click();
}

test.describe("French locale", () => {
  test("French by default for a French browser", async ({ page }) => {
    await page.goto("/");
    await expect(page.getByRole("button", { name: "Jouer contre le moteur" })).toBeVisible();
    await expect(page.locator("html")).toHaveAttribute("lang", "fr");

    const game = await playEngineInFrench(page);
    await game.play("e2e4");
    await game.expectStatus("À toi de jouer");
    // Moves stay in English algebraic notation
    await expect.poll(async () => (await game.sanMoves()).length).toBe(2);
    expect((await game.sanMoves())[0]).toBe("e4");
    await expect(page).toHaveTitle("À toi de jouer · Better Chess");
  });

  test("the language choice persists after reload", async ({ page }) => {
    await page.goto("/");
    await chooseLanguage(page, "English");
    await expect(page.getByRole("button", { name: "Play the engine" })).toBeVisible();

    await page.reload();
    await expect(page.getByRole("button", { name: "Play the engine" })).toBeVisible();
    await expect(page.locator("html")).toHaveAttribute("lang", "en");
  });

  test("switching language mid-game keeps the game", async ({ page }) => {
    const game = await playEngineInFrench(page);
    await game.play("e2e4");
    // Wait for the engine's reply: the move list is stable before the switch
    await game.expectStatus("À toi de jouer");
    await expect.poll(async () => (await game.sanMoves()).length).toBe(2);
    const before = await game.sanMoves();
    const code = await game.roomCode.textContent();

    await chooseLanguage(page, "English");
    await game.expectStatus("Your turn");
    expect(await game.sanMoves()).toEqual(before);
    await expect(game.roomCode).toHaveText(code!);
    await expect(game.square("e4")).toBeVisible();

    await chooseLanguage(page, "Français");
    await game.expectStatus("À toi de jouer");
    expect(await game.sanMoves()).toEqual(before);
  });
});
