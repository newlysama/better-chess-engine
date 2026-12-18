import { expect, test } from "./fixtures";

test.describe("Game actions", () => {
  test("declines, then accepts a draw offer", async ({ startGame }) => {
    const { white, black } = await startGame();

    await white.game.button("Offer a draw").click();
    await expect(white.game.button("Draw offered")).toBeDisabled();
    await expect(black.game.page.getByText("alice offers a draw")).toBeVisible();

    await black.game.button("Decline").click();
    await expect(black.game.page.getByText("alice offers a draw")).toBeHidden();
    await expect(white.game.button("Offer a draw")).toBeEnabled();

    await white.game.button("Offer a draw").click();
    await black.game.button("Accept").click();

    for (const player of [white, black]) {
      await expect(player.game.resultHeadline).toHaveText("Draw");
      await expect(player.game.resultDetail).toHaveText("By agreement");
      await player.game.expectStatus("Game over");
    }
  });

  test("resigns after a confirmation", async ({ startGame }) => {
    const { white, black } = await startGame();

    await black.game.button("Resign").click();
    await black.game.button("Confirm").click();

    await expect(black.game.resultHeadline).toHaveText("You lost");
    await expect(white.game.resultHeadline).toHaveText("You won!");
    await expect(white.game.resultDetail).toContainText("Resignation");
  });

  test("leaves a finished game for the home page", async ({ startGame }) => {
    const { white, black } = await startGame();

    await white.game.button("Resign").click();
    await white.game.button("Confirm").click();
    await expect(white.game.resultHeadline).toHaveText("You lost");

    await white.game.page.getByRole("button", { name: "Leave" }).click();
    await expect(white.game.page).toHaveURL(/\/$/);
    await white.home.openInvite();
    await expect(white.home.createGame).toBeEnabled();

    // The opponent is still in the room
    await expect(black.game.resultHeadline).toHaveText("You won!");
  });

  test("rematch after a friend game shows a new invitation", async ({ startGame }) => {
    const { white, code } = await startGame();

    await white.game.button("Resign").click();
    await white.game.button("Confirm").click();
    await expect(white.game.resultHeadline).toHaveText("You lost");

    await white.game.page.getByRole("button", { name: /^Rematch/ }).click();
    await white.game.expectStatus("Waiting for your opponent");
    await expect(white.game.roomCode).toBeVisible();
    await expect(white.game.roomCode).not.toHaveText(code);
  });
});
