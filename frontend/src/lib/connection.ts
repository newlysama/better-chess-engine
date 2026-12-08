/**
 * WebSocket connection to the game server, with automatic reconnection.
 */
import { parseServerMessage, type ClientMessage, type ServerMessage } from "../protocol/messages";

export type ConnectionStatus = "connecting" | "open" | "closed";

export interface ConnectionHandlers {
  onOpen: () => void; // Called on every (re)connection : the session must be resumed (hello)
  onMessage: (message: ServerMessage) => void;
  onStatus: (status: ConnectionStatus) => void;
}

const MIN_RETRY_DELAY_MS = 500;
const MAX_RETRY_DELAY_MS = 10_000;

/**
 * URL of the game server : VITE_SERVER_URL if set at build time,
 * otherwise /ws on the current host (proxied to the server by Vite or the web server).
 */
export function defaultServerUrl(): string {
  const configured = import.meta.env.VITE_SERVER_URL as string | undefined;
  if (configured) {
    return configured;
  }
  const protocol = window.location.protocol === "https:" ? "wss:" : "ws:";
  return `${protocol}//${window.location.host}/ws`;
}

export class Connection {
  private socket: WebSocket | null = null;
  private retryDelay = MIN_RETRY_DELAY_MS;
  private retryTimer: ReturnType<typeof setTimeout> | null = null;
  private stopped = true;

  private readonly url: string;
  private readonly handlers: ConnectionHandlers;

  constructor(url: string, handlers: ConnectionHandlers) {
    this.url = url;
    this.handlers = handlers;
  }

  /**
   * Open the connection, and reopen it whenever it closes until stop() is called.
   */
  start(): void {
    if (!this.stopped) {
      return;
    }
    this.stopped = false;
    this.open();
  }

  /**
   * Close the connection without reconnecting.
   */
  stop(): void {
    this.stopped = true;
    if (this.retryTimer) {
      clearTimeout(this.retryTimer);
      this.retryTimer = null;
    }
    this.socket?.close();
    this.socket = null;
    this.handlers.onStatus("closed");
  }

  /**
   * Reconnect immediately (e.g. when the user asks to retry, or the page becomes visible again).
   */
  retryNow(): void {
    if (this.stopped || this.socket) {
      return;
    }
    if (this.retryTimer) {
      clearTimeout(this.retryTimer);
      this.retryTimer = null;
    }
    this.open();
  }

  /**
   * Send a message. Returns false if the connection isn't open.
   */
  send(message: ClientMessage): boolean {
    if (this.socket?.readyState !== WebSocket.OPEN) {
      return false;
    }
    this.socket.send(JSON.stringify(message));
    return true;
  }

  private open(): void {
    this.handlers.onStatus("connecting");

    const socket = new WebSocket(this.url);
    this.socket = socket;

    socket.onopen = () => {
      this.retryDelay = MIN_RETRY_DELAY_MS;
      this.handlers.onStatus("open");
      this.handlers.onOpen();
    };

    socket.onmessage = (event: MessageEvent) => {
      if (typeof event.data !== "string") {
        return;
      }
      const message = parseServerMessage(event.data);
      if (message) {
        this.handlers.onMessage(message);
      } else {
        console.warn("Ignored an invalid message from the server", event.data);
      }
    };

    socket.onclose = () => {
      if (this.socket !== socket) {
        return;
      }
      this.socket = null;
      if (this.stopped) {
        return;
      }
      this.handlers.onStatus("closed");
      this.retryTimer = setTimeout(() => {
        this.retryTimer = null;
        this.open();
      }, this.retryDelay);
      this.retryDelay = Math.min(this.retryDelay * 2, MAX_RETRY_DELAY_MS);
    };
  }
}
