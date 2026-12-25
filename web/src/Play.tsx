import { Chess, type Square } from "chess.js";
import { useEffect, useState, type FormEvent } from "react";
import { Chessboard } from "react-chessboard";

type Settings = { color: "white" | "black" };

export function Play() {
  const [settings, setSettings] = useState<Settings>({ color: "white" });
  const [game, setGame] = useState({ number: 0, settings });

  const start = (event: FormEvent) => {
    event.preventDefault();
    setGame({ number: game.number + 1, settings });
  };

  return (
    <main>
      <nav aria-label="New game">
        <form onSubmit={start}>
          <label>
            You play
            <select
              value={settings.color}
              onChange={(event) => setSettings({ color: event.target.value as Settings["color"] })}
            >
              <option value="white">White</option>
              <option value="black">Black</option>
            </select>
          </label>
          <button>New game</button>
        </form>
      </nav>
      <LiveGame key={game.number} {...game.settings} />
    </main>
  );
}

function LiveGame({ color }: Settings) {
  const [moves, setMoves] = useState<string[]>([]);
  const [selected, setSelected] = useState<Square>();
  const [error, setError] = useState("");

  const chess = new Chess();
  moves.forEach((move) => chess.move(move));
  const names = chess.history();
  const last = chess.history({ verbose: true }).at(-1);
  const isOver = chess.isGameOver();
  const isMyTurn = !isOver && chess.turn() === color[0];
  const waiting = !isOver && !isMyTurn && !error;

  useEffect(() => {
    if (!waiting) return;
    const request = new AbortController();
    askForMove({ moves }, request.signal).then(
      (move) => setMoves([...moves, move]),
      (reason: Error) => {
        if (!request.signal.aborted) setError(reason.message);
      },
    );
    return () => request.abort();
  }, [waiting, moves]);

  const tryMove = (from: string, to: string) => {
    if (!isMyTurn) return false;
    try {
      // shortcut: a pawn always becomes a queen, add a chooser if you ever want a knight
      const move = chess.move({ from, to, promotion: "q" });
      setMoves([...moves, move.lan]);
      setSelected(undefined);
      return true;
    } catch {
      return false; // chess.js throws when the move is illegal
    }
  };

  const clickSquare = (square: Square) => {
    if (!isMyTurn || (selected && tryMove(selected, square))) return;
    setSelected(chess.get(square)?.color === color[0] ? square : undefined);
  };

  const status = () => {
    if (!isOver) return isMyTurn ? (chess.inCheck() ? "Your turn, you're in check" : "Your turn") : "Thinking…";
    if (!chess.isCheckmate()) return `Draw: ${describeEnding(chess)}`;
    return chess.turn() === color[0] ? "Checkmate, you lost" : "Checkmate, you won!";
  };

  const squareStyles: Record<string, object> = {};
  if (last) {
    squareStyles[last.from] = squareStyles[last.to] = { backgroundColor: "rgba(255, 210, 60, 0.55)" };
  }
  if (selected) {
    squareStyles[selected] = { backgroundColor: "rgba(90, 160, 90, 0.7)" };
    for (const { to } of chess.moves({ square: selected, verbose: true })) {
      squareStyles[to] = { ...squareStyles[to], boxShadow: "inset 0 0 0 4px rgba(90, 160, 90, 0.8)" };
    }
  }

  return (
    <>
      <section aria-label="Board">
        <h2>You vs the network</h2>
        <p role="status">{error || status()}</p>
        {error && <div className="controls"><button onClick={() => setError("")}>Try again</button></div>}
        <Chessboard
          options={{
            position: chess.fen(),
            boardOrientation: color,
            canDragPiece: ({ piece }) => isMyTurn && piece.pieceType[0] === color[0],
            onPieceDrop: ({ sourceSquare, targetSquare }) => !!targetSquare && tryMove(sourceSquare, targetSquare),
            onSquareClick: ({ square }) => clickSquare(square as Square),
            squareStyles,
          }}
        />
      </section>
      <aside aria-label="Moves">
        <h2>Moves</h2>
        <ol>
          {Array.from({ length: Math.ceil(names.length / 2) }, (_, turn) => (
            <li key={turn}>{names.slice(turn * 2, turn * 2 + 2).join("  ")}</li>
          ))}
        </ol>
      </aside>
    </>
  );
}

async function askForMove(body: object, signal: AbortSignal): Promise<string> {
  const response = await fetch("/api/move", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(body),
    signal,
  });
  if (!response.ok) throw new Error("The network isn't built yet, so it can't reply.");
  return (await response.json()).move;
}

function describeEnding(chess: Chess): string {
  if (chess.isCheckmate()) return "Checkmate";
  if (chess.isStalemate()) return "Stalemate";
  if (chess.isInsufficientMaterial()) return "Not enough pieces to win";
  if (chess.isThreefoldRepetition()) return "Same position three times";
  if (chess.isDrawByFiftyMoves()) return "50 moves without progress";
  return "Unfinished";
}
