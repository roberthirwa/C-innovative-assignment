// ======================================================
// Tic Tac Toe - FRONTEND
// This file only draws the game and sends clicks to C++.
// The C++ server decides whose turn it is, who wins,
// where the computer plays, and saves history.txt.
// ======================================================

const $ = id => document.getElementById(id);

// Makes names safe to put into HTML
const esc = text => String(text).replace(/[&<>"']/g,
  ch => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[ch]));

const wait = ms => new Promise(resolve => setTimeout(resolve, ms));

const names  = { X: "Player 1", O: "Player 2" };
const scores = { X: 0, O: 0, tie: 0 };
let mode = "multi";            // the mode being played
let chosenMode = "multi";      // the mode selected in the start popup
let lastBoard = "123456789";   // to know which square is new (for the pop animation)
let gameCounted = false;       // so a finished game is only counted once

const isOver = state => state.winner !== "" || state.tie;
const computersTurn = state => state.mode === "solo" && state.current === "O" && !isOver(state);


// ---------- Talk to the C++ backend ----------
async function api(path, method = "POST") {
  let res;
  try {
    res = await fetch(path, { method });
  } catch (e) {
    showToast("Can't reach the C++ server. Run server.exe first.", "error");
    return null;
  }
  try {
    const data = await res.json();
    if (data.error === "Unknown request") throw new Error();
    return data;
  } catch (e) {
    showToast("The server is an old version. Close it, rebuild and run server.exe.", "error");
    return null;
  }
}


// ---------- Playing ----------
async function play(position) {
  const state = await api("/move?pos=" + position);
  if (!state) return;
  render(state);
  if (!state.error) computerTurn(state);
}

// Solo mode: wait a moment, then ask C++ for the computer's move
async function computerTurn(state) {
  if (!computersTurn(state)) return;
  await wait(700);
  const next = await api("/computer");
  if (next) render(next);
}

async function newGame() {
  closePopup("endPopup");
  gameCounted = false;
  lastBoard = "123456789";
  const state = await api("/reset");
  if (!state) return;
  beginRound(state);
}

// Shows who starts (it switches every game for fairness).
// If it's the computer's turn to start, it plays the first move.
function beginRound(state) {
  render(state);
  showToast(`${names[state.starter]} (${state.starter}) starts this round`);
  computerTurn(state);
}


// ---------- Draw everything from the server's answer ----------
function render(state) {
  const board = $("board");
  const over = isOver(state);
  const locked = over || computersTurn(state);   // no clicking while the computer plays
  board.innerHTML = "";
  board.classList.toggle("finished", state.winner !== "");

  for (let i = 0; i < 9; i++) {
    const mark = state.board[i];
    const taken = mark === "X" || mark === "O";
    const cell = document.createElement("button");

    cell.className = "cell";
    if (taken) {
      cell.classList.add(mark);
      cell.textContent = mark;
      if (lastBoard[i] !== mark) cell.classList.add("new");
    } else {
      cell.dataset.preview = state.current;
      cell.classList.add("preview-" + state.current);
    }
    if (state.line.includes(i)) cell.classList.add("win");

    cell.disabled = taken || locked;
    cell.onclick = () => play(i + 1);   // positions 1-9, same as the console game
    board.appendChild(cell);
  }
  lastBoard = state.board;

  $("cardX").classList.toggle("active", !over && state.current === "X");
  $("cardO").classList.toggle("active", !over && state.current === "O");

  if (state.winner)
    $("status").innerHTML = `<b>${esc(names[state.winner])}</b> wins!`;
  else if (state.tie)
    $("status").textContent = "It's a tie!";
  else if (computersTurn(state))
    $("status").innerHTML = `<b>Computer</b> is thinking<span class="dots"></span>`;
  else
    $("status").innerHTML = `<b>${esc(names[state.current])}</b>'s turn (${state.current})`;

  if (state.error) {
    showToast(state.error, "error");
    board.classList.remove("shake");
    void board.offsetWidth;   // restart the shake animation
    board.classList.add("shake");
  }

  if (over && !gameCounted) {
    gameCounted = true;
    gameOver(state);
  }
}


// ---------- Winner / tie popup ----------
function gameOver(state) {
  const solo = state.mode === "solo";
  let confetti = false;

  if (state.winner) {
    scores[state.winner]++;
    $("endTitle").className = state.winner === "X" ? "tx" : "to";

    if (solo && state.winner === "O") {
      $("endIcon").src = "images/robot.svg";
      $("endTitle").textContent = "Computer wins!";
      $("endText").textContent = "Better luck next time!";
    } else {
      $("endIcon").src = "images/trophy.svg";
      $("endTitle").textContent = solo ? "You win!" : `${names[state.winner]} wins!`;
      $("endText").textContent = `Three ${state.winner}'s in a row. Congratulations!`;
      confetti = true;
    }
  } else {
    scores.tie++;
    $("endIcon").src = "images/tie.svg";
    $("endTitle").className = "";
    $("endTitle").textContent = "It's a tie!";
    $("endText").textContent = "Well played!";
  }

  const next = state.starter === "X" ? "O" : "X";   // the other player starts next time
  $("endText").textContent += ` Next round, ${names[next]} (${next}) starts.`;
  updateScores();

  // short pause so players can see the winning line first
  setTimeout(() => {
    openPopup("endPopup");
    if (confetti) launchConfetti();
  }, 800);
}

function updateScores() {
  $("scoreX").textContent = scores.X;
  $("scoreO").textContent = scores.O;
  $("scoreTie").textContent = scores.tie;
}


// ---------- Start popup: choose mode and names ----------
function selectMode(newMode) {
  chosenMode = newMode;
  const solo = newMode === "solo";
  $("modeSolo").classList.toggle("selected", solo);
  $("modeMulti").classList.toggle("selected", !solo);
  $("fieldO").classList.toggle("hidden", solo);
  $("labelX").textContent = solo ? "Your name" : "Player 1 name";
  $("inputX").placeholder = solo ? "You" : "Player 1";
}

function openStart() {
  selectMode(mode);
  $("inputX").value = ["Player 1", "You"].includes(names.X) ? "" : names.X;
  $("inputO").value = (mode === "solo" || names.O === "Player 2") ? "" : names.O;
  closePopup("endPopup");
  openPopup("startPopup");
}

async function startGame() {
  const solo = chosenMode === "solo";
  const newX = $("inputX").value.trim() || (solo ? "You" : "Player 1");
  const newO = solo ? "Computer" : ($("inputO").value.trim() || "Player 2");

  // new mode or new players: reset the scoreboard
  if (chosenMode !== mode || newX !== names.X || newO !== names.O) {
    scores.X = scores.O = scores.tie = 0;
    updateScores();
  }
  mode = chosenMode;
  names.X = newX;
  names.O = newO;
  $("nameX").textContent = newX;
  $("nameO").textContent = newO;
  $("modeBadge").textContent = solo ? "SOLO · EASY" : "MULTIPLAYER";

  gameCounted = false;
  lastBoard = "123456789";
  const state = await api(`/start?mode=${mode}&x=${encodeURIComponent(newX)}&o=${encodeURIComponent(newO)}`);
  if (!state) return;   // keep the popup open if the server didn't answer
  closePopup("startPopup");
  beginRound(state);
}


// ---------- History popup (C++ reads history.txt) ----------
async function showHistory() {
  const data = await api("/history", "GET");
  if (!data) return;
  const list = $("historyList");
  list.innerHTML = "";

  if (data.games.length === 0)
    list.innerHTML = `<li class="history-empty">No games played yet.</li>`;

  for (const line of data.games) {
    // each line in the file: "date | mode | players | result"
    const [when, gameMode, players, result] = line.split(" | ");
    const li = document.createElement("li");
    li.innerHTML =
      `<div class="meta">${esc(when)} · ${esc(gameMode)}</div>` +
      `<div>${esc(players)}</div>` +
      `<div class="result ${result === "Tie" ? "tie" : ""}">${esc(result)}</div>`;
    list.appendChild(li);
  }

  $("historyInfo").textContent =
    `${data.total} game${data.total === 1 ? "" : "s"} saved in history.txt` +
    (data.total > data.games.length ? ` (showing last ${data.games.length})` : "");
  openPopup("historyPopup");
}


// ---------- Popups and messages ----------
function openPopup(id)  { $(id).classList.add("open"); }
function closePopup(id) { $(id).classList.remove("open"); }

let toastTimer;
function showToast(message, kind = "info") {
  const toast = $("toast");
  toast.textContent = message;
  toast.classList.toggle("error", kind === "error");
  toast.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toast.classList.remove("show"), 3000);
}


// ---------- Confetti for the winner ----------
function launchConfetti() {
  const canvas = $("confetti");
  const ctx = canvas.getContext("2d");
  canvas.width = innerWidth;
  canvas.height = innerHeight;

  const colors = ["#e5484d", "#2f80ed", "#10b981", "#f5c451"];
  const pieces = Array.from({ length: 140 }, () => ({
    x: Math.random() * canvas.width,
    y: -20 - Math.random() * canvas.height * 0.5,
    size: 6 + Math.random() * 6,
    speed: 2 + Math.random() * 4,
    drift: -1.5 + Math.random() * 3,
    angle: Math.random() * Math.PI,
    spin: -0.2 + Math.random() * 0.4,
    color: colors[Math.floor(Math.random() * colors.length)]
  }));

  const endTime = performance.now() + 3000;
  function frame(now) {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    for (const p of pieces) {
      p.y += p.speed;
      p.x += p.drift;
      p.angle += p.spin;
      ctx.save();
      ctx.translate(p.x, p.y);
      ctx.rotate(p.angle);
      ctx.fillStyle = p.color;
      ctx.fillRect(-p.size / 2, -p.size, p.size, p.size * 1.6);
      ctx.restore();
    }
    if (now < endTime) requestAnimationFrame(frame);
    else ctx.clearRect(0, 0, canvas.width, canvas.height);
  }
  requestAnimationFrame(frame);
}


// ---------- Buttons ----------
$("modeSolo").onclick   = () => selectMode("solo");
$("modeMulti").onclick  = () => selectMode("multi");
$("startBtn").onclick   = startGame;
$("newGameBtn").onclick = newGame;
$("againBtn").onclick   = newGame;
$("playersBtn").onclick = openStart;
$("changeBtn").onclick  = openStart;
$("historyBtn").onclick = showHistory;
$("closeHistoryBtn").onclick = () => closePopup("historyPopup");
$("closeEndBtn").onclick = () => closePopup("endPopup");   // X: hide the popup to look at the finished game

// Esc closes the result or history popup
document.addEventListener("keydown", e => {
  if (e.key !== "Escape") return;
  closePopup("endPopup");
  closePopup("historyPopup");
});
["inputX", "inputO"].forEach(id =>
  $(id).addEventListener("keydown", e => { if (e.key === "Enter") startGame(); })
);


// ---------- When the page opens ----------
openPopup("startPopup");
if (location.protocol === "file:") {
  // the page was double-clicked instead of opened through the C++ server
  showToast("Open http://localhost:8080 in the browser (not the file).", "error");
} else {
  api("/state", "GET").then(state => { if (state) render(state); });
}
