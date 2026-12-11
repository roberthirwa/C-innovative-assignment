// ======================================================
// Hangman - FRONTEND
// This file only draws the game and sends letters to C++.
// The C++ server keeps the secret word, checks the guesses,
// picks words from words.txt and saves history.txt.
// ======================================================

const $ = id => document.getElementById(id);

// Makes text safe to put into HTML
const esc = text => String(text).replace(/[&<>"']/g,
  ch => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[ch]));

let mode = "solo";                         // the mode being played
let chosenMode = "solo";                   // the mode selected in the start popup
const genders = ["neutral", "neutral"];    // chosen in the start popup
let names = ["Player 1", "Player 2"];
const scores = [0, 0];
let lastMasked = "";                       // to animate newly found letters
let lastWrong = 0;                         // to shake the card on a wrong guess
let counted = true;                        // so a finished round is only counted once
let busy = false;                          // ignore clicks while waiting for the server

const isOver = s => s.phase === "won" || s.phase === "lost";
const anyPopupOpen = () => document.querySelector(".overlay.open") !== null;

// "man", "woman" or "person" - who is on the gallows
const personWord = gender => ({ male: "man", female: "woman" }[gender] || "person");


// ---------- Talk to the C++ backend ----------
async function api(path, method = "POST") {
  let res;
  try {
    res = await fetch(path, { method });
  } catch (e) {
    showToast("Can't reach the C++ server. Run hangman.exe first.", "error");
    return null;
  }
  try {
    const data = await res.json();
    if (data.error === "Unknown request") throw new Error();
    return data;
  } catch (e) {
    showToast("The server is an old version. Close it, rebuild and run hangman.exe.", "error");
    return null;
  }
}

async function guess(letter) {
  if (busy) return;
  busy = true;
  const state = await api("/guess?l=" + letter);
  busy = false;
  if (state) render(state);
}

async function nextRound() {
  closePopup("endPopup");
  const state = await api("/next");
  if (state) beginRound(state);
}

// A new round has started: reset the animations and say who does what
function beginRound(state) {
  counted = false;
  lastMasked = "";
  lastWrong = 0;
  render(state);
  if (state.error) return;
  if (state.mode === "multi") {
    const s = names[state.setter], g = names[state.guesser];
    showToast(`${s} chooses the word, ${g} guesses`);
  }
}


// ---------- Draw everything from the server's answer ----------
function render(state) {
  const over = isOver(state);
  const guesser = state.players[state.guesser];

  // the drawing: matches the guesser's gender, one part per mistake
  const figure = $("figure");
  figure.dataset.gender = guesser.gender;
  figure.dataset.face = state.phase === "won" ? "happy" : state.phase === "lost" ? "dead" : "normal";
  figure.classList.toggle("swing", state.phase === "lost");
  figure.querySelectorAll(".part").forEach(part => {
    part.classList.toggle("on", Number(part.dataset.step) <= state.wrong);
  });

  // mistakes counter
  $("livesText").textContent = `Mistakes: ${state.wrong} / ${state.maxWrong}`;
  $("livesDots").innerHTML = "";
  for (let i = 0; i < state.maxWrong; i++) {
    const dot = document.createElement("span");
    dot.className = "dot" + (i < state.wrong ? " lost" : "");
    $("livesDots").appendChild(dot);
  }

  // the word: "_" for hidden letters
  const wordBox = $("word");
  wordBox.innerHTML = "";
  wordBox.classList.toggle("won", state.phase === "won");
  [...state.masked].forEach((ch, i) => {
    const tile = document.createElement("div");
    tile.className = "tile";
    if (ch === " ") tile.classList.add("space");
    else if (ch !== "_") {
      tile.textContent = ch;
      if (!state.used.includes(ch)) tile.classList.add("missed");          // shown after losing
      else if (lastMasked && lastMasked[i] === "_") tile.classList.add("new");
    }
    wordBox.appendChild(tile);
  });
  lastMasked = state.masked;

  // hint
  if (state.phase === "word" || state.phase === "idle") $("hint").textContent = "";
  else if (state.mode === "solo") $("hint").innerHTML = `Hint: <b>${esc(state.hint)}</b>`;
  else $("hint").textContent = state.hint;

  renderKeyboard(state);
  renderPlayers(state);
  renderStatus(state);

  // wrong guess or error: shake
  if (state.error) showToast(state.error, "error");
  if (state.error || state.wrong > lastWrong) shake();
  lastWrong = state.wrong;

  // two players: the setter must type the secret word
  if (state.phase === "word") openWordPopup(state);

  if (over && !counted) {
    counted = true;
    roundOver(state);
  }
}

function renderKeyboard(state) {
  const kb = $("keyboard");
  if (!kb.children.length) {
    for (const letter of "ABCDEFGHIJKLMNOPQRSTUVWXYZ") {
      const key = document.createElement("button");
      key.className = "key";
      key.textContent = letter;
      key.onclick = () => guess(letter);
      kb.appendChild(key);
    }
  }
  for (const key of kb.children) {
    const letter = key.textContent;
    const tried = state.used.includes(letter);
    const inWord = state.masked.includes(letter);
    key.classList.toggle("hit", tried && inWord);
    key.classList.toggle("miss", tried && !inWord);
    key.disabled = tried || state.phase !== "playing";
  }
}

function renderPlayers(state) {
  if (state.mode === "solo") {
    $("name0").textContent = names[0];
    $("role0").textContent = "wins";
    $("name1").textContent = "Hangman";
    $("role1").textContent = "wins";
    $("card0").classList.add("active");
    $("card1").classList.remove("active");
  } else {
    for (const i of [0, 1]) {
      $("name" + i).textContent = names[i];
      $("role" + i).textContent = i === state.guesser ? "guessing" : "chose the word";
      $("card" + i).classList.toggle("active", i === state.guesser);
    }
  }
  $("score0").textContent = scores[0];
  $("score1").textContent = scores[1];
}

function renderStatus(state) {
  const g = esc(names[state.guesser]), s = esc(names[state.setter]);
  let html;
  if (state.phase === "idle")       html = "Press <b>Mode / Players</b> to start";
  else if (state.phase === "word")  html = `Waiting for <b>${s}</b> to choose a word`;
  else if (state.phase === "won")   html = `<b>${g}</b> found the word!`;
  else if (state.phase === "lost")  html = `The ${personWord(state.players[state.guesser].gender)} was hanged`;
  else if (state.mode === "solo")   html = `<b>${g}</b>, guess the word!`;
  else                              html = `<b>${g}</b>, guess <b>${s}</b>'s word!`;
  $("status").innerHTML = html;
}

function shake() {
  const card = document.querySelector(".game");
  card.classList.remove("shake");
  void card.offsetWidth;   // restart the animation
  card.classList.add("shake");
}


// ---------- Round finished popup ----------
function roundOver(state) {
  const solo = state.mode === "solo";
  const g = names[state.guesser], s = names[state.setter];
  const who = personWord(state.players[state.guesser].gender);
  const mistakes = `${state.wrong} mistake${state.wrong === 1 ? "" : "s"}`;
  const won = state.phase === "won";

  if (solo) scores[won ? 0 : 1]++;
  else scores[won ? state.guesser : state.setter]++;

  $("endIcon").src = won ? "images/trophy.svg" : "images/lost.svg";
  $("endTitle").className = won ? "" : "red";
  if (won) {
    $("endTitle").textContent = solo ? "You win!" : `${g} wins!`;
    $("endText").textContent = `${g} saved the ${who} with ${mistakes}.`;
  } else {
    $("endTitle").textContent = solo ? `The ${who} was hanged` : `${s} wins!`;
    $("endText").textContent = solo ? "Better luck next time!" : `${g} couldn't find the word. The ${who} was hanged.`;
  }
  if (!solo) $("endText").textContent += ` Next round, ${g} chooses the word.`;   // roles swap
  $("endWord").textContent = state.word;
  renderPlayers(state);

  setTimeout(() => {
    openPopup("endPopup");
    if (won) launchConfetti();
  }, 900);
}


// ---------- Two players: secret word popup ----------
function openWordPopup(state) {
  if ($("wordPopup").classList.contains("open")) return;
  $("wordTitle").textContent = `${names[state.setter]}, choose the secret word`;
  $("wordText").textContent = `${names[state.guesser]}, look away until the word is hidden!`;
  $("secretInput").value = "";
  $("secretInput").type = "password";
  $("showBtn").textContent = "Show";
  $("wordError").textContent = "";
  openPopup("wordPopup");
  setTimeout(() => $("secretInput").focus(), 300);
}

async function submitWord() {
  const word = $("secretInput").value.trim();
  if (!word) { $("wordError").textContent = "Please type a word."; return; }
  const state = await api("/word?w=" + encodeURIComponent(word));
  if (!state) return;
  if (state.error) { $("wordError").textContent = state.error; return; }
  $("secretInput").value = "";
  closePopup("wordPopup");
  render(state);
}

function toggleShowWord() {
  const input = $("secretInput");
  const hidden = input.type === "password";
  input.type = hidden ? "text" : "password";
  $("showBtn").textContent = hidden ? "Hide" : "Show";
  input.focus();
}


// ---------- Start popup: mode, names and gender ----------
function selectMode(newMode) {
  chosenMode = newMode;
  const solo = newMode === "solo";
  $("modeSolo").classList.toggle("selected", solo);
  $("modeMulti").classList.toggle("selected", !solo);
  $("field1").classList.toggle("hidden", solo);
  $("label0").textContent = solo ? "Your name" : "Player 1 name";
}

function selectGender(player, gender) {
  genders[player] = gender;
  for (const btn of $("gender" + player).children)
    btn.classList.toggle("selected", btn.dataset.g === gender);
}

function openStart() {
  selectMode(mode);
  $("input0").value = names[0] === "Player 1" ? "" : names[0];
  $("input1").value = names[1] === "Player 2" ? "" : names[1];
  closePopup("endPopup");
  openPopup("startPopup");
}

async function startGame() {
  const solo = chosenMode === "solo";
  const n0 = $("input0").value.trim() || "Player 1";
  const n1 = solo ? "Player 2" : ($("input1").value.trim() || "Player 2");

  // new mode or new players: reset the scoreboard
  if (chosenMode !== mode || n0 !== names[0] || n1 !== names[1]) scores[0] = scores[1] = 0;
  mode = chosenMode;
  names = [n0, n1];
  $("modeBadge").textContent = solo ? "PLAY ALONE" : "TWO PLAYERS";

  const query = `/start?mode=${mode}` +
    `&n1=${encodeURIComponent(n0)}&g1=${genders[0]}` +
    `&n2=${encodeURIComponent(n1)}&g2=${genders[1]}`;
  const state = await api(query);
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
    list.innerHTML = `<li class="history-empty">No rounds played yet.</li>`;

  for (const line of data.games) {
    // each line in the file: "date | mode | details | result"
    const [when, gameMode, details, result = ""] = line.split(" | ");
    const lost = result.startsWith("Lost") || result.includes("hanged");
    const li = document.createElement("li");
    li.innerHTML =
      `<div class="meta">${esc(when)} · ${esc(gameMode)}</div>` +
      `<div>${esc(details)}</div>` +
      `<div class="result ${lost ? "lost" : ""}">${esc(result)}</div>`;
    list.appendChild(li);
  }

  $("historyInfo").textContent =
    `${data.total} round${data.total === 1 ? "" : "s"} saved in history.txt` +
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


// ---------- Buttons and keys ----------
$("modeSolo").onclick   = () => selectMode("solo");
$("modeMulti").onclick  = () => selectMode("multi");
for (const p of [0, 1])
  for (const btn of $("gender" + p).children)
    btn.onclick = () => selectGender(p, btn.dataset.g);
$("startBtn").onclick   = startGame;
$("nextBtn").onclick    = nextRound;
$("againBtn").onclick   = nextRound;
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
$("wordBtn").onclick    = submitWord;
$("showBtn").onclick    = toggleShowWord;
$("secretInput").addEventListener("keydown", e => { if (e.key === "Enter") submitWord(); });
["input0", "input1"].forEach(id =>
  $(id).addEventListener("keydown", e => { if (e.key === "Enter") startGame(); })
);

// typing a letter on the real keyboard also guesses it
document.addEventListener("keydown", e => {
  if (anyPopupOpen() || e.ctrlKey || e.altKey || e.metaKey) return;
  if (/^[a-z]$/i.test(e.key)) {
    const key = [...$("keyboard").children].find(k => k.textContent === e.key.toUpperCase());
    if (key && !key.disabled) guess(key.textContent);
  }
});


// ---------- When the page opens ----------
openPopup("startPopup");
if (location.protocol === "file:") {
  // the page was double-clicked instead of opened through the C++ server
  showToast("Open http://localhost:8081 in the browser (not the file).", "error");
} else {
  // show a round that is already running (but not the secret-word popup behind the start popup)
  api("/state", "GET").then(state => { if (state && state.phase !== "word") render(state); });
}
