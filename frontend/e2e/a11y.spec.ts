import AxeBuilder from "@axe-core/playwright";
import type { Page } from "@playwright/test";

import { expect, test } from "./fixtures";

/**
 * axe on each main screen: no serious or critical violation.
 */
async function expectNoSeriousViolations(page: Page, screen: string) {
  const { violations } = await new AxeBuilder({ page }).analyze();
  const serious = violations
    .filter((v) => v.impact === "serious" || v.impact === "critical")
    .map((v) => `${v.id} (${v.impact}): ${v.nodes.map((n) => n.target.join(" ")).join(", ")}`);
  expect(serious, screen).toEqual([]);
}

test.describe("Accessibility", () => {
  test("home and its invite sheet", async ({ newPlayer }) => {
    const { home } = await newPlayer("alice", { viewport: { width: 390, height: 844 } });
    await expectNoSeriousViolations(home.page, "home");
    await home.openInvite();
    await expectNoSeriousViolations(home.page, "invite sheet");
  });

  test("invite panel while waiting for a player", async ({ newPlayer }) => {
    const { home, game } = await newPlayer("alice");
    const code = await home.create();
    await expect(game.roomCode).toHaveText(code);
    await expectNoSeriousViolations(game.page, "invite panel");
  });

  test("game, then the end screen", async ({ startGame }) => {
    const { white, black } = await startGame();
    await expectNoSeriousViolations(white.game.page, "game (desktop)");
    await expectNoSeriousViolations(black.game.page, "game (phone)");

    await black.game.button("Resign").click();
    await black.game.button("Confirm").click();
    await expect(white.game.resultHeadline).toHaveText("You won!");
    await expect(black.game.resultHeadline).toHaveText("You lost");
    await expectNoSeriousViolations(white.game.page, "end screen (desktop)");
    await expectNoSeriousViolations(black.game.page, "end screen (phone)");
  });
});
