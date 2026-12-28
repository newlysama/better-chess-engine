import { expect, test } from "./fixtures";

test.describe("Sessions and links", () => {
  test("gets the seat back after a reload", async ({ startGame }) => {
    const { white, black } = await startGame();

    await white.game.play("e2e4");
    await black.game.expectStatus("Your turn");

    await black.game.page.reload();
    await black.game.expectStatus("Your turn");
    await black.game.play("e7e5");
    await white.game.expectStatus("Your turn");
  });

  test("shows the opponent's disconnection", async ({ startGame }) => {
    const { white, black } = await startGame();

    await black.game.page.context().close();
    await expect(white.game.page.getByText("disconnected")).toBeVisible();
  });

  test("watches a started game opened with an invitation link", async ({ startGame, newPlayer }) => {
    const { code } = await startGame();

    const carol = await newPlayer("carol");
    await carol.game.goto(code);
    await expect(carol.game.page.getByText("This game has already started : you are watching it")).toBeVisible();
    await carol.game.expectStatus("White to move");
    await expect(carol.game.page).toHaveURL(new RegExp(`/game/${code}\\?watch$`));
    await expect(carol.game.button("Resign")).toHaveCount(0);
  });

  test("spectator view fits without scrolling", async ({ startGame, newPlayer }) => {
    const { black, code } = await startGame();
    await black.game.page.context().close();

    for (const viewport of [
      { width: 390, height: 844 },
      { width: 1440, height: 900 },
    ]) {
      const carol = await newPlayer("carol", { viewport });
      await carol.game.goto(code, true);
      await carol.game.expectStatus("White to move");
      await expect(carol.game.page.getByText("You are watching this game")).toBeVisible();
      await expect(carol.game.page.getByText("disconnected")).toBeVisible();
      await expect(carol.game.button("Copy spectator link")).toBeVisible();
      const fits = await carol.game.page.evaluate(
        // Runs in the browser : the e2e tsconfig has no DOM types
        "document.scrollingElement.scrollHeight <= window.innerHeight + 1",
      );
      expect(fits, `spectator at ${viewport.width}×${viewport.height}`).toBe(true);
    }
  });

  test("the board takes no move while offline", async ({ newPlayer }) => {
    const { home, game } = await newPlayer("alice");
    // Sockets go through the route: the test cuts them, and refuses the reconnections
    let offline = false;
    const sockets: { close: () => Promise<void> }[] = [];
    await game.page.routeWebSocket(/\/ws$/, (ws) => {
      if (offline) {
        void ws.close();
        return;
      }
      ws.connectToServer();
      sockets.push(ws);
    });
    await game.page.reload();
    await home.playEngine("Easy", "White");
    await game.expectStatus("Your turn");

    offline = true;
    await Promise.all(sockets.map((ws) => ws.close()));
    await expect(game.page.getByText("Connection lost, reconnecting…")).toBeVisible();
    await game.play("e2e4");
    await expect(game.square("e4")).toHaveAttribute("aria-label", "e4");
    await expect(game.page.locator("[data-board]").locator("..")).toHaveCSS("opacity", "0.55");
  });

  test("hands the session over to another tab, and takes it back", async ({ startGame }) => {
    const { white } = await startGame();
    const first = white.game.page;

    // A duplicated tab : same session token
    const token = await first.evaluate(() => sessionStorage.getItem("bce.token"));
    const second = await first.context().newPage();
    await second.addInitScript((value) => sessionStorage.setItem("bce.token", value!), token);
    await second.goto(first.url());
    await expect(second.getByTestId("status")).toHaveText("Your turn");
    await expect(first.getByText("This session is open in another tab or window.")).toBeVisible();

    await first.getByRole("button", { name: "Use it here" }).click();
    await expect(second.getByText("This session is open in another tab or window.")).toBeVisible();
    await expect(first.getByText("This session is open in another tab or window.")).toBeHidden();
    await expect(first.getByTestId("status")).toHaveText("Your turn");
  });
});
