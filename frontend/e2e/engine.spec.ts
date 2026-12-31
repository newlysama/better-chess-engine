import { expect, test } from "./fixtures";
import { GamePage } from "./pages/GamePage";
import { HomePage } from "./pages/HomePage";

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
    await alice.home.playEngine("Max", "Black");

    // The max level thinks about 1 s per move (the others wait 1 to 3 s, as a human would)
    await alice.game.expectStatus("The engine is thinking…");
    await alice.game.expectStatus("Your turn");
  });

  test("plays on a clock, and takes its time at the weaker levels", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    await alice.home.playEngine("Easy", "White", "3+2");

    const white = alice.game.page.getByTestId("clock-white");
    const black = alice.game.page.getByTestId("clock-black");
    await expect(black).toHaveText("3:00");
    // Our clock runs while it is our turn
    await expect(white).not.toHaveText("3:00", { timeout: 3_000 });

    await alice.game.play("e2e4");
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

  test("rematch against the engine swaps colours", async ({ newPlayer }) => {
    const alice = await newPlayer("alice");
    const code = await alice.home.playEngine("Easy", "White");
    await alice.game.expectStatus("Your turn");

    await alice.game.button("Resign").click();
    await alice.game.button("Confirm").click();
    await expect(alice.game.resultHeadline).toHaveText("You lost");

    await alice.game.page.getByRole("button", { name: /^Rematch/ }).click();
    // A new room where the engine has white : it plays the first move
    await expect(alice.game.page).not.toHaveURL(new RegExp(`/game/${code}$`));
    await expect(alice.game.status).toHaveText(/^(The engine is thinking…|Your turn)$/);
    await expect.poll(async () => (await alice.game.sanMoves()).length).toBe(1);
    await alice.game.expectStatus("Your turn");
  });

  test("rematch error stays on the end screen", async ({ page }) => {
    // The second create_room (the rematch) gets the server's capacity error
    let creates = 0;
    await page.routeWebSocket(/\/ws$/, (ws) => {
      const server = ws.connectToServer();
      ws.onMessage((message) => {
        if ((JSON.parse(String(message)) as { type: string }).type === "create_room" && ++creates === 2) {
          ws.send(JSON.stringify({ type: "error", message: "The server is busy" }));
          return;
        }
        server.send(message);
      });
    });
    const home = new HomePage(page);
    const game = new GamePage(page);
    await home.goto();
    await home.playEngine("Easy", "White");
    await game.expectStatus("Your turn");
    await game.button("Resign").click();
    await game.button("Confirm").click();

    await page.getByRole("button", { name: /^Rematch/ }).click();
    await expect(page.getByRole("alert")).toHaveText("The server is busy");
    await expect(game.resultHeadline).toBeVisible();
    await expect(page.getByText("Not connected to the server")).toHaveCount(0);
  });

  test("game page fits without scrolling", async ({ newPlayer }) => {
    for (const viewport of [
      { width: 390, height: 844 },
      { width: 1440, height: 900 },
    ]) {
      // A new session per size : the previous one would be sent back to its finished room
      const { home, game } = await newPlayer("alice", { viewport });
      const fits = () =>
        game.page.evaluate(
          // Runs in the browser : the e2e tsconfig has no DOM types
          "document.scrollingElement.scrollHeight <= window.innerHeight + 1",
        );

      await home.playEngine("Easy", "White");
      await game.expectStatus("Your turn");
      await game.play("e2e4");
      await expect.poll(async () => (await game.sanMoves()).length).toBe(2);
      expect(await fits(), `game at ${viewport.width}×${viewport.height}`).toBe(true);

      // The end screen too
      await game.button("Resign").click();
      await game.button("Confirm").click();
      await expect(game.resultHeadline).toBeVisible();
      expect(await fits(), `end screen at ${viewport.width}×${viewport.height}`).toBe(true);
    }
  });
});
