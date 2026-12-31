import { expect, type Locator, type Page } from "@playwright/test";

/**
 * The home page : play the engine, new game, join or watch a game ; the name is in the settings dialog.
 * "Invite a friend" and "I have a code" open sheets : the methods below open them first.
 */
export class HomePage {
  readonly page: Page;
  readonly nameInput: Locator;
  readonly saveName: Locator;
  readonly createGame: Locator;
  readonly codeInput: Locator;
  readonly play: Locator;
  readonly watch: Locator;

  constructor(page: Page) {
    this.page = page;
    this.nameInput = page.getByLabel("Your name");
    this.saveName = page.getByRole("button", { name: "Save" });
    this.createGame = page.getByRole("button", { name: "Create a game" });
    this.codeInput = page.getByLabel("Invitation code");
    this.play = page.getByRole("button", { name: "Play", exact: true });
    this.watch = page.getByRole("button", { name: "Watch", exact: true });
  }

  async goto() {
    await this.page.goto("/");
    // The page is ready once its CTAs show : a tap before the socket opens is queued
    await expect(this.page.getByRole("button", { name: "Play the engine" })).toBeVisible();
  }

  async openInvite() {
    await this.page.getByRole("button", { name: "Invite a friend" }).click();
    await expect(this.createGame).toBeVisible();
  }

  async openCode() {
    if (!(await this.codeInput.isVisible())) {
      await this.page.getByRole("button", { name: "I have a code" }).click();
    }
    await expect(this.codeInput).toBeVisible();
  }

  async setName(name: string) {
    // The name lives in the settings dialog : Save closes it
    await this.page.getByRole("button", { name: "Settings" }).click();
    await this.nameInput.fill(name);
    await this.saveName.click();
    await expect(this.page.locator("header")).toContainText(name);
  }

  /**
   * Create a game and return its invitation code.
   */
  async create(color: "White" | "Random" | "Black" = "White"): Promise<string> {
    await this.openInvite();
    await this.page
      .getByRole("radiogroup", { name: "Your color", exact: true })
      .getByRole("radio", { name: color })
      .click();
    await this.createGame.click();
    await this.page.waitForURL(/\/game\/[A-Z0-9]{6}$/);
    return this.page.url().split("/").pop()!;
  }

  /**
   * Start a game against the engine and return its code.
   */
  async playEngine(
    level: "Easy" | "Medium" | "Hard" | "Max",
    color: "White" | "Random" | "Black" = "White",
    time?: "No limit" | "3+2" | "5+3" | "10+5" | "15+10",
  ): Promise<string> {
    await this.page.getByRole("radiogroup", { name: "Engine level" }).getByRole("radio", { name: level }).click();
    if (time) {
      await this.page
        .getByRole("radiogroup", { name: /^Time control/ })
        .getByRole("radio", { name: time, exact: true })
        .click();
    }
    await this.page
      .getByRole("radiogroup", { name: "Your color against the engine" })
      .getByRole("radio", { name: color })
      .click();
    await this.page.getByRole("button", { name: "Play the engine" }).click();
    await this.page.waitForURL(/\/game\/[A-Z0-9]{6}$/);
    return this.page.url().split("/").pop()!;
  }

  async join(code: string) {
    await this.openCode();
    await this.codeInput.fill(code);
    await this.play.click();
  }

  async spectate(code: string) {
    await this.openCode();
    await this.codeInput.fill(code);
    await this.watch.click();
  }
}
