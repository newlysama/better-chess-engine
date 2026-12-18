/**
 * English copy. Keys are dotted by screen or topic; templates use {name} placeholders.
 * Some values are frozen: the e2e tests read them verbatim (see i18n.test.ts).
 */
export const en = {
  "app.name": "Better Chess",

  // Status line (testid "status")
  "status.waitingOpponent": "Waiting for your opponent",
  "status.waitingPlayers": "Waiting for the players",
  "status.gameOver": "Game over",
  "status.sending": "Sending your move…",
  "status.engineThinking": "The engine is thinking…",
  "status.yourTurn": "Your turn",
  "status.opponentTurn": "Your opponent's turn",
  "status.whiteToMove": "White to move",
  "status.blackToMove": "Black to move",
  "status.browsing": "Browsing history",
  "status.joining": "Joining the game {code}…",

  // Game screen
  "game.title": "{status} · Better Chess",
  "game.code": "Game",
  "game.spectators": "Spectators",
  "game.flip": "Flip the board",
  "game.leave": "Leave",
  "game.leaveTitle": "Leave the game",
  "game.noMoves": "No moves yet",
  "game.firstMove": "First move",
  "game.previousMove": "Previous move",
  "game.nextMove": "Next move",
  "game.lastMove": "Last move",
  "game.reviewHint": "← → to review moves",

  // Draw offers and resignation
  "draw.offer": "Offer a draw",
  "draw.youOffered": "Draw offered",
  "draw.offered": "{name} offers a draw",
  "draw.accept": "Accept",
  "draw.decline": "Decline",
  "draw.claim": "Claim a draw",
  "resign.resign": "Resign",
  "resign.confirm": "Confirm",

  // Player bars
  "player.waiting": "Waiting for a player…",
  "player.you": "you",
  "player.engine": "Engine ({level})",
  "player.engineBadge": "engine",
  "player.disconnected": "disconnected",
  "player.toMove": "to move",
  "player.material": "Material: {pieces}",
  "player.opponent": "Your opponent",
  "player.anonymous": "Anonymous",

  // Engine levels and colours
  "level.easy": "Easy",
  "level.medium": "Medium",
  "level.hard": "Hard",
  "color.white": "White",
  "color.black": "Black",
  "color.random": "Random",

  // Board
  "board.square": "{square}, {piece}",
  "piece.wp": "white pawn",
  "piece.wn": "white knight",
  "piece.wb": "white bishop",
  "piece.wr": "white rook",
  "piece.wq": "white queen",
  "piece.wk": "white king",
  "piece.bp": "black pawn",
  "piece.bn": "black knight",
  "piece.bb": "black bishop",
  "piece.br": "black rook",
  "piece.bq": "black queen",
  "piece.bk": "black king",
  "promotion.choose": "Choose the promotion piece",
  "promotion.queen": "Promote to queen",
  "promotion.rook": "Promote to rook",
  "promotion.bishop": "Promote to bishop",
  "promotion.knight": "Promote to knight",

  // Result (testids "result-headline" / "result-detail")
  "result.draw": "Draw",
  "result.youWon": "You won!",
  "result.youLost": "You lost",
  "result.whiteWins": "White wins",
  "result.blackWins": "Black wins",
  "result.detail": "{title} · {reason}",
  "reason.checkmate": "Checkmate",
  "reason.resignation": "Resignation",
  "reason.stalemate": "Stalemate",
  "reason.insufficient_material": "Insufficient material",
  "reason.fivefold_repetition": "Fivefold repetition",
  "reason.seventy_five_moves": "75-move rule",
  "reason.threefold_repetition": "Threefold repetition",
  "reason.fifty_moves": "50-move rule",
  "reason.agreement": "By agreement",

  // End screen
  "end.rematch": "Rematch",
  "end.rematchAgainst": "Rematch against {character}",
  "end.levelUp": "Level up: {character}",

  // Home
  "home.title": "Play chess with a friend,",
  "home.titleHighlight": "right now",
  "home.subtitle":
    "Create a game, send the invitation code, and play. Or take on the engine. No account needed. Anyone with the code can watch.",
  "home.gameInProgress": "You have a game in progress",
  "home.inRoom": "You are in a game room",
  "home.roomSpectator": "Room {code}, as a spectator",
  "home.roomPlaying": "Room {code}, playing {color}",
  "home.backToGame": "Back to the game",
  "home.newGame": "New game",
  "home.newGameHint": "Get an invitation code to share.",
  "home.yourColor": "Your color",
  "home.createGame": "Create a game",
  "home.joinGame": "Join a game",
  "home.joinHint": "Enter the code you received.",
  "home.invitationCode": "Invitation code",
  "home.play": "Play",
  "home.watch": "Watch",
  "home.playEngine": "Play the engine",
  "home.engineHint": "A game against the computer.",
  "home.engineLevel": "Engine level",
  "home.engineColor": "Your color against the engine",
  "home.against": "against {character}",
  "home.inviteFriend": "Invite a friend",
  "home.haveCode": "I have a code",

  // Settings dialog
  "settings.open": "Settings",
  "settings.title": "Settings",
  "settings.close": "Close",
  "settings.name": "Your name",
  "settings.nameHint": "Shown to your opponent.",
  "settings.save": "Save",
  "settings.language": "Language",
  "settings.sound": "Sound",
  "settings.motion": "Animations",
  "settings.on": "On",
  "settings.off": "Off",

  // Invite panel
  "invite.sendCode": "Send this code to your opponent",
  "invite.startsSoon": "The game starts as soon as your opponent joins.",
  "invite.share": "Share",
  "invite.shareText": "Play chess with me: {link}",
  "invite.copyCode": "Copy the code",
  "invite.copyLink": "Copy link",
  "invite.copySpectatorLink": "Copy the spectator link",
  "invite.copied": "Copied",
  "invite.copyFailed": "Could not copy. Select the code and copy it by hand.",
  "invite.qr": "QR code of the invitation link",
  "invite.cancel": "Cancel",

  // Connection and toasts
  "connection.connecting": "Connecting to the server…",
  "connection.lost": "Connection lost, reconnecting…",
  "connection.offline": "Offline",
  "connection.notConnected": "Not connected to the server",
  "connection.takenOver": "This session is open in another tab or window.",
  "connection.useHere": "Use it here",
  "toast.watching": "This game has already started : you are watching it",
} as const;

export type MessageKey = keyof typeof en;
