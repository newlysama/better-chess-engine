import { expect, test } from "./fixtures";

test.describe("Playing the engine", () => {
  test("answers each move", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    await alice.home.playEngine("Easy", "White");

    const page = alice.game.page;
    await alice.game.expectStatus("Your turn");
    await expect(page.getByText("Engine (Easy)")).toBeVisible();
    await expect(page.getByText("engine", { exact: true })).toBeVisible();

    await alice.game.play("e2e4");
    // The engine plays, then it is our turn again
    await alice.game.expectStatus("Your turn");
    await expect.poll(async () => (await alice.game.sanMoves()).length).toBe(2);

    await alice.game.play("d2d4");
    await alice.game.expectStatus("Your turn");
    await expect.poll(async () => (await alice.game.sanMoves()).length).toBe(4);
  });

  test("plays first with white", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    await alice.home.playEngine("Easy", "Black");

    await alice.game.expectStatus("Your turn");
    await expect.poll(async () => (await alice.game.sanMoves()).length).toBe(1);
  });

  test("shows that it is thinking", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    await alice.home.playEngine("Hard", "Black");

    // The hard level thinks 1.5 s per move
    await alice.game.expectStatus("The engine is thinking…");
    await alice.game.expectStatus("Your turn");
  });

  test("can't be offered a draw, and wins on resignation", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    await alice.home.playEngine("Medium", "White");

    await expect(alice.game.button("Offer a draw")).toHaveCount(0);

    await alice.game.button("Resign").click();
    await alice.game.button("Confirm").click();
    await expect(alice.game.resultHeadline).toHaveText("You lost");
  });

  test("can be watched", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    const code = await alice.home.playEngine("Easy", "White");

    const carol = await newPlayer("carol");
    await carol.game.goto(code, true);
    await carol.game.expectStatus("White to move");

    await alice.game.play("e2e4");
    await expect.poll(async () => (await carol.game.sanMoves()).length).toBe(2);
  });
});
