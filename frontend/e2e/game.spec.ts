import { expect, test } from "./fixtures";

test.describe("Playing a game", () => {
  test("waits for the opponent with the invitation code", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    const code = await alice.home.create("Black");

    await alice.game.expectStatus("Waiting for your opponent");
    await expect(alice.game.page.getByText("Send this code to your opponent")).toBeVisible();
    await expect(alice.game.page.getByText(code, { exact: true }).first()).toBeVisible();
    await expect(alice.game.page.getByText("Waiting for a player…")).toBeVisible();

    // The second player joins with the code, and gets the free seat (white)
    const bob = await newPlayer("bob");
    await bob.home.join(code);
    await bob.game.expectStatus("Your turn");
    await alice.game.expectStatus("Your opponent's turn");
  });

  test("plays moves by click and by drag and drop", async ({ startGame }) => {
    const { white, black } = await startGame();

    await white.game.play("e2e4");
    await black.game.expectStatus("Your turn");

    await black.game.drag("e7", "e5");
    await white.game.expectStatus("Your turn");

    await expect.poll(() => white.game.sanMoves()).toEqual(["e4", "e5"]);
    await expect.poll(() => black.game.sanMoves()).toEqual(["e4", "e5"]);
  });

  test("ignores illegal moves and moves out of turn", async ({ startGame }) => {
    const { white, black } = await startGame();

    // Not black's turn : nothing happens
    await black.game.play("e7e5");
    // Illegal for white
    await white.game.play("e2e5");
    await white.game.expectStatus("Your turn");

    await white.game.play("e2e4");
    await black.game.expectStatus("Your turn");
    await expect.poll(() => white.game.sanMoves()).toEqual(["e4"]);
  });

  test("ends on checkmate, for the players and a spectator", async ({ startGame, newPlayer }) => {
    const { white, black, code } = await startGame();

    const carol = await newPlayer("carol");
    await carol.game.goto(code, true);
    await carol.game.expectStatus("White to move");
    await expect(white.game.page.getByTitle("Spectators")).toHaveText("1");

    // Scholar's mate
    const moves = ["e2e4", "e7e5", "f1c4", "b8c6", "d1h5", "g8f6", "h5f7"];
    for (const [index, move] of moves.entries()) {
      const [player, opponent] = index % 2 === 0 ? [white, black] : [black, white];
      await player.game.expectStatus("Your turn");
      await player.game.play(move);
      if (index < moves.length - 1) {
        await opponent.game.expectStatus("Your turn");
      }
    }

    await expect(white.game.resultHeadline).toHaveText("You won!");
    await expect(black.game.resultHeadline).toHaveText("You lost");
    await expect(carol.game.resultHeadline).toHaveText("White wins");
    await expect(carol.game.resultDetail).toHaveText("Checkmate");
    await expect.poll(() => carol.game.sanMoves()).toEqual(["e4", "e5", "Bc4", "Nc6", "Qh5", "Nf6", "Qxf7#"]);
  });

  test("promotes to the chosen piece", async ({ startGame }) => {
    const { white, black } = await startGame();

    const moves = ["h2h4", "g7g5", "h4g5", "a7a6", "g5g6", "a6a5", "g6h7", "a5a4"];
    for (const [index, move] of moves.entries()) {
      const [player, opponent] = index % 2 === 0 ? [white, black] : [black, white];
      await player.game.play(move);
      await opponent.game.expectStatus("Your turn");
    }

    // Takes the knight on g8, and promotes to a knight
    await white.game.square("h7").click();
    await white.game.square("g8").click();
    await expect(white.game.promotionDialog).toBeVisible();
    await white.game.page.getByRole("button", { name: "Promote to knight" }).click();

    await black.game.expectStatus("Your turn");
    await expect.poll(async () => (await black.game.sanMoves()).at(-1)).toBe("hxg8=N");
  });

  test("plays a move with the keyboard", async ({ startGame }) => {
    const { white, black } = await startGame();

    await white.game.square("e2").focus();
    const keyboard = white.game.page.keyboard;
    await keyboard.press("Enter");
    await keyboard.press("ArrowUp");
    await keyboard.press("ArrowUp");
    await keyboard.press("Enter");

    await black.game.expectStatus("Your turn");
    await expect.poll(() => white.game.sanMoves()).toEqual(["e4"]);
  });

  test("Escape cancels a promotion", async ({ startGame }) => {
    const { white, black } = await startGame();

    const moves = ["h2h4", "g7g5", "h4g5", "a7a6", "g5g6", "a6a5", "g6h7", "a5a4"];
    for (const [index, move] of moves.entries()) {
      const [player, opponent] = index % 2 === 0 ? [white, black] : [black, white];
      await player.game.play(move);
      await opponent.game.expectStatus("Your turn");
    }
    const keyboard = white.game.page.keyboard;

    // By drag and drop
    await white.game.drag("h7", "g8");
    await expect(white.game.promotionDialog).toBeVisible();
    await keyboard.press("Escape");
    await expect(white.game.promotionDialog).toBeHidden();

    // By keyboard
    await white.game.square("h7").focus();
    await keyboard.press("Enter");
    await keyboard.press("ArrowUp");
    await keyboard.press("ArrowLeft");
    await keyboard.press("Enter");
    await expect(white.game.promotionDialog).toBeVisible();
    await keyboard.press("Escape");
    await expect(white.game.promotionDialog).toBeHidden();

    await white.game.expectStatus("Your turn");
    await expect.poll(() => white.game.sanMoves()).toHaveLength(moves.length);
  });

  test("browses the history with the keyboard", async ({ startGame }) => {
    const { white, black } = await startGame();

    await white.game.play("e2e4");
    await black.game.expectStatus("Your turn");
    await black.game.play("e7e5");
    await white.game.expectStatus("Your turn");

    const page = white.game.page;
    await page.keyboard.press("ArrowLeft");
    await expect(page.getByText("Browsing history")).toBeVisible();
    // The board shows the position after 1. e4 : no pawn on e5 yet
    await expect(white.game.square("e5").locator("[data-piece]")).toHaveCount(0);

    await page.keyboard.press("End");
    await expect(page.getByText("Browsing history")).toBeHidden();
    await expect(white.game.square("e5").locator("[data-piece]")).toHaveCount(1);
  });
});
