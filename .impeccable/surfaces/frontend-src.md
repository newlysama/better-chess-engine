---
version: 1
slug: "frontend-src"
primary_target: "frontend/src"
related_targets: []
---

# Surface brief: Better Chess web app (home, game, end of game, invite)

Scope: the whole web client (`frontend/`): home `/`, game `/game/<code>`. Visitor mode: Operate (play a game), with a playful register.
Audience and job: casual player on a phone, plays the engine (primary) or a friend by link (secondary). Success: first move in one tap, "play again" after every game.
Constraints: PRODUCT.md; 22 e2e scenarios kept; Lighthouse >= baseline (perf 96, a11y 100); 3D lazy-loaded and optional; EN + FR.
Chosen direction: B "Bauhaus game", with classic chess pieces (user decision 2026-12-18). Memorable moment: the three geometric characters (yellow triangle Pépin, red square Gambit, blue circle Zug) and the light isometric 3D board on home.
Unresolved: desktop layout, connection / draw / promotion / spectator states, sound set, Three.js scope.

## Direction contract

THESIS: Chess as a Bauhaus object: primary colours, pure geometry, one idea per block. Refuses the category default (dark UI, wood or green board, card grid of options).
OWN-WORLD: off-white ground #f6f4ef, ink #121212, primary red #d7261e (actions only), blue #1f4e9e (end-of-game field, Zug), yellow #f2b705 (last move, Pépin). Square corners everywhere, 2px ink rules, Jost. Classic piece glyphs in ink and off-white. Board squares #ecebe5 / #b9b6ad.
STORY: The visitor sees a board and three characters, picks one, taps the red bar, plays; the character answers and reacts; at the end a full-colour field gives the result and a red "Rematch" bar.
FIRST VIEWPORT: Phone: header (logo of red square + blue circle, FR/EN), isometric board 330px tall, "Choose your opponent" with three 104px character tiles (selected = ink fill), colour segmented control, red full-width "Play against Gambit" bar with a right triangle, links "Invite a friend" and "I have a code". All above the fold at 390x844.
FORM: grounded candidate 1 of 7 (Bauhaus / Hartwig set), presented as the pick card; seed: b75da2740b6b9bc9.
FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance
