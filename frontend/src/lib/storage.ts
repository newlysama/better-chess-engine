/**
 * Browser storage of the session.
 *
 * The name is kept across visits (localStorage). The session token is kept per tab
 * (sessionStorage) : a reloaded tab resumes its session, while two tabs are two
 * different sessions (a session can only be used by one connection at a time).
 */

const NAME_KEY = "bce.name";
const TOKEN_KEY = "bce.token";

function read(storage: Storage, key: string): string | null {
  try {
    return storage.getItem(key);
  } catch {
    return null;
  }
}

function write(storage: Storage, key: string, value: string): void {
  try {
    storage.setItem(key, value);
  } catch {
    // Storage disabled (private browsing...) : the session just won't survive a reload
  }
}

export const loadName = (): string => read(localStorage, NAME_KEY) ?? "";
export const saveName = (name: string): void => write(localStorage, NAME_KEY, name);
export const loadToken = (): string | null => read(sessionStorage, TOKEN_KEY);
export const saveToken = (token: string): void => write(sessionStorage, TOKEN_KEY, token);
