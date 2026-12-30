import { StrictMode } from "react";
import { createRoot } from "react-dom/client";

import App from "./App";
import { followTheme } from "./lib/settings";
import "@fontsource-variable/jost";
import "./index.css";

followTheme();

createRoot(document.getElementById("root")!).render(
  <StrictMode>
    <App />
  </StrictMode>,
);
