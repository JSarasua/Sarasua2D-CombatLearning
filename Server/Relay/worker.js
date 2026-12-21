// Multiplayer relay: one Durable Object per room, holding up to four WebSockets. It knows only
// who is in the room; everything a player sends is passed to the others unchanged, so the games
// keep the rules and the relay never needs updating when they change.
//
//   GET /rooms/<code>/ws  -> WebSocket   join (or open) that room. Codes are 4 letters or
//                                        digits from CODE_LETTERS; the host makes one up.
//
// Messages are plain text, words split by spaces. On joining, the relay sends
//   welcome <seat> <code> <seats in the room, comma separated>
// and tells the others  joined <seat>  (and later  left <seat>). Once someone sends a message
// starting with "start ", the room takes no one new: a late joiner gets  full  and is closed.
// A player leaving sends  bye  so the others hear  left <seat>  at once rather than whenever
// the network notices. Every other message is forwarded to everyone else exactly as sent.

const MAX_PLAYERS = 4;
const CODE_LETTERS = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // no I, O, 0 or 1 to misread
const CODE_LENGTH = 4;

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    const parts = url.pathname.split("/").filter(Boolean);

    if (parts.length === 3 && parts[0] === "rooms" && parts[2] === "ws") {
      const code = parts[1].toUpperCase();
      if (!isValidCode(code)) return new Response("bad room code", { status: 400 });
      if (request.headers.get("Upgrade") !== "websocket") {
        return new Response("expected a WebSocket", { status: 426 });
      }
      const room = env.ROOMS.get(env.ROOMS.idFromName(code));
      return room.fetch(request);
    }
    return new Response("not found", { status: 404 });
  },
};

export class Room {
  constructor(state) {
    this.state = state;
  }

  async fetch(request) {
    const code = new URL(request.url).pathname.split("/")[2].toUpperCase();
    const pair = new WebSocketPair();
    const [client, server] = Object.values(pair);
    const sockets = this.state.getWebSockets();
    const seat = this.findFreeSeat(sockets);
    const hasStarted = (await this.state.storage.get("started")) === true;

    this.state.acceptWebSocket(server);
    if (seat === null || hasStarted) {
      server.send("full");
      server.close(4000, "room is full or already playing");
      return new Response(null, { status: 101, webSocket: client });
    }

    server.serializeAttachment({ seat });
    const seats = sockets.map((socket) => socket.deserializeAttachment()?.seat).filter((s) => s !== undefined);
    seats.push(seat);
    seats.sort((a, b) => a - b);
    server.send(`welcome ${seat} ${code} ${seats.join(",")}`);
    this.sendToOthers(server, `joined ${seat}`);
    return new Response(null, { status: 101, webSocket: client });
  }

  async webSocketMessage(sender, message) {
    if (message === "bye") {
      this.noteLeft(sender);
      sender.close(1000, "bye");
      return;
    }
    if (typeof message === "string" && message.startsWith("start ")) {
      await this.state.storage.put("started", true);
    }
    this.sendToOthers(sender, message);
  }

  async webSocketClose(socket) {
    // Finish the closing handshake, so the player's game is not left waiting for it.
    try {
      socket.close(1000, "bye");
    } catch {
      // Already closed.
    }
    this.noteLeft(socket);
    if (this.state.getWebSockets().every((each) => each === socket || each.readyState !== WebSocket.OPEN)) {
      await this.state.storage.deleteAll();
    }
  }

  async webSocketError(socket) {
    await this.webSocketClose(socket);
  }

  noteLeft(socket) {
    const attachment = socket.deserializeAttachment();
    if (!attachment || attachment.hasLeft) return;
    socket.serializeAttachment({ ...attachment, hasLeft: true });
    this.sendToOthers(socket, `left ${attachment.seat}`);
  }

  findFreeSeat(sockets) {
    const taken = new Set(sockets.map((socket) => socket.deserializeAttachment()?.seat));
    for (let seat = 0; seat < MAX_PLAYERS; ++seat) {
      if (!taken.has(seat)) return seat;
    }
    return null;
  }

  sendToOthers(sender, message) {
    for (const socket of this.state.getWebSockets()) {
      if (socket === sender) continue;
      try {
        socket.send(message);
      } catch {
        // A socket closing at this moment misses the message; its close is handled separately.
      }
    }
  }
}

function isValidCode(code) {
  return code.length === CODE_LENGTH && [...code].every((letter) => CODE_LETTERS.includes(letter));
}
