import { expect, type Locator, type Page } from "@playwright/test";

/**
 * A game : board, status, moves and actions.
 */
export class GamePage {
  readonly page: Page;
  readonly status: Locator;
  readonly roomCode: Locator;
  readonly moves: Locator;
  readonly resultHeadline: Locator;
  readonly resultDetail: Locator;
  readonly promotionDialog: Locator;

  constructor(page: Page) {
    this.page = page;
    this.status = page.getByTestId("status");
    this.roomCode = page.getByTestId("room-code");
    this.moves = page.locator("ol");
    this.resultHeadline = page.getByTestId("result-headline");
    this.resultDetail = page.getByTestId("result-detail");
    this.promotionDialog = page.getByRole("dialog", { name: "Choose the promotion piece" });
  }

  square(square: string): Locator {
    return this.page.locator(`[data-square="${square}"]`);
  }

  button(name: string): Locator {
    return this.page.getByRole("button", { name, exact: true });
  }

  async goto(code: string, watch = false) {
    await this.page.goto(`/game/${code}${watch ? "?watch" : ""}`);
  }

  async expectStatus(text: string) {
    await expect(this.status).toHaveText(text);
  }

  /**
   * Play a move by clicking its two squares (and the promotion piece, if any).
   */
  async play(uci: string) {
    await this.square(uci.slice(0, 2)).click();
    await this.square(uci.slice(2, 4)).click();
    if (uci.length > 4) {
      const names: Record<string, string> = { q: "queen", r: "rook", b: "bishop", n: "knight" };
      await this.page.getByRole("button", { name: `Promote to ${names[uci[4]!]}` }).click();
    }
  }

  /**
   * Play a move by drag and drop.
   */
  async drag(from: string, to: string) {
    const a = (await this.square(from).boundingBox())!;
    const b = (await this.square(to).boundingBox())!;
    await this.page.mouse.move(a.x + a.width / 2, a.y + a.height / 2);
    await this.page.mouse.down();
    // A few steps : the drag only starts after a small move
    await this.page.mouse.move(a.x + a.width / 2 + 5, a.y + a.height / 2 + 5, { steps: 3 });
    await this.page.mouse.move(b.x + b.width / 2, b.y + b.height / 2, { steps: 10 });
    await this.page.mouse.up();
  }

  /**
   * Moves of the move list, in algebraic notation.
   */
  async sanMoves(): Promise<string[]> {
    const text = await this.moves.innerText();
    return text.split(/\s+/).filter((token) => token !== "" && !/^\d+\.$/.test(token));
  }
}
