// ======================================================
// Library Management - FRONTEND
// This file only shows the library and sends actions to C++.
// The C++ server checks every rule (fees, already borrowed,
// unique ISBN...) and saves everything in text files.
// ======================================================

const $ = id => document.getElementById(id);

// Makes text safe to put into HTML
const esc = text => String(text).replace(/[&<>"']/g,
  ch => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[ch]));

const GENRES = ["Fiction", "Nonfiction", "Periodical", "Biography", "Children"];   // 1 to 5, like main.cpp
const money = n => Number(n).toLocaleString("en-US");

let data = null;              // everything the server sent last time
let genreFilter = "All";
let chosenGenre = 1;          // in the "Add a book" popup
let currentBook = null;       // the book being borrowed or returned
let currentMember = null;     // the member whose fees are being changed
let currentLib = localStorage.getItem("library") || "";   // ID of the library shown, e.g. "LIB1"


// ---------- Talk to the C++ backend ----------
async function api(path) {
  let res;
  try {
    res = await fetch(path, { method: "POST" });
  } catch (e) {
    showToast("Can't reach the C++ server. Run library.exe first.", "error");
    return null;
  }
  try {
    const answer = await res.json();
    if (answer.error === "Unknown request") throw new Error();
    if (answer.books) {
      data = answer;
      currentLib = answer.library;              // the server says which library this data is from
      localStorage.setItem("library", currentLib);
      renderAll();
    }
    return answer;
  } catch (e) {
    showToast("The server is an old version. Close it, rebuild and run library.exe.", "error");
    return null;
  }
}

// Builds "/borrow?lib=LIB1&isbn=...&card=..." with the values made safe for a URL.
// Every request says which library it is for.
const query = (route, params = {}) =>
  route + "?" + Object.entries({ lib: currentLib, ...params })
    .map(([k, v]) => `${k}=${encodeURIComponent(v)}`).join("&");


// ---------- Book cover picture ----------
function coverHTML(book) {
  return `
    <div class="cover g-${book.genre}">
      <img src="images/${book.genre.toLowerCase()}.svg" alt="">
      <div class="c-title">${esc(book.title)}</div>
      <div class="c-author">${esc(book.author)}</div>
      ${book.borrowed ? '<div class="ribbon">BORROWED</div>' : ""}
    </div>`;
}

const emptyHTML = text => `<div class="empty"><img src="images/empty.svg" alt="">${text}</div>`;


// ---------- Draw everything ----------
function renderAll() {
  renderLibraries();
  const s = data.stats;
  $("statBooks").textContent = s.books;
  $("statAvailable").textContent = s.available;
  $("statBorrowed").textContent = s.borrowed;
  $("statMembers").textContent = s.patrons;
  $("statFees").textContent = money(s.fees);
  renderBooks();
  renderMembers();
  renderHistory();
}

// The library switcher at the top
function renderLibraries() {
  $("libraryTitle").textContent = data.libraryName;
  document.title = `${data.libraryName} - Library`;
  const select = $("librarySelect");
  select.innerHTML = "";
  for (const l of data.libraries) {
    const option = document.createElement("option");
    option.value = l.id;
    option.textContent = `${l.name} (${l.books} books, ${l.patrons} members)`;
    select.appendChild(option);
  }
  select.value = data.library;
}

function switchLibrary(id) {
  currentLib = id;
  genreFilter = "All";
  renderGenreChips();
  ["bookSearch", "memberSearch", "historySearch"].forEach(box => $(box).value = "");
  api(query("/data"));
}

function renderBooks() {
  const text = $("bookSearch").value.trim().toLowerCase();
  const status = $("statusFilter").value;

  const books = data.books.filter(b =>
    (genreFilter === "All" || b.genre === genreFilter) &&
    (status === "all" || (status === "borrowed") === b.borrowed) &&
    (b.title + " " + b.author + " " + b.isbn).toLowerCase().includes(text));

  $("bookGrid").innerHTML = books.length ? "" : emptyHTML("No books match your search.");
  for (const b of books) {
    const card = document.createElement("div");
    card.className = "book-card";
    card.innerHTML = `
      ${coverHTML(b)}
      <h3>${esc(b.title)}</h3>
      <div class="author">${esc(b.author)}</div>
      <div class="meta">${b.year} · ${b.genre} · ${esc(b.isbn)}</div>
      ${b.borrowed
        ? `<span class="pill out">Borrowed by ${esc(b.borrowerName || b.borrowerCard)}</span>`
        : `<span class="pill ok">Available</span>`}
      <button class="btn ${b.borrowed ? "blue" : ""}">${b.borrowed ? "Return" : "Borrow"}</button>`;
    card.querySelector("button").onclick = () => b.borrowed ? openReturn(b) : openBorrow(b);
    $("bookGrid").appendChild(card);
  }
}

function renderMembers() {
  const text = $("memberSearch").value.trim().toLowerCase();
  const filter = $("feeFilter").value;

  const members = data.patrons.filter(p =>
    (filter === "all" || (filter === "owes") === (p.fees > 0)) &&
    (p.name + " " + p.card).toLowerCase().includes(text));

  $("memberGrid").innerHTML = members.length ? "" : emptyHTML("No members match your search.");
  for (const p of members) {
    const card = document.createElement("div");
    card.className = "member-card";
    card.innerHTML = `
      <div class="member-top">
        <img src="images/member.svg" alt="">
        <div><h3>${esc(p.name)}</h3><div class="card">${esc(p.card)}</div></div>
      </div>
      ${p.fees > 0
        ? `<span class="pill owes">Owes RWF ${money(p.fees)} · can't borrow</span>`
        : `<span class="pill ok">No fees · can borrow</span>`}
      ${p.books.length
        ? `<ul>${p.books.map(t => `<li>${esc(t)}</li>`).join("")}</ul>`
        : `<div class="none">No books borrowed right now</div>`}
      <button class="btn light">Update fees</button>`;
    card.querySelector("button").onclick = () => openFees(p);
    $("memberGrid").appendChild(card);
  }
}

function renderHistory() {
  const text = $("historySearch").value.trim().toLowerCase();
  const rows = data.transactions.filter(t =>
    (t.title + " " + t.patron + " " + t.card + " " + t.isbn).toLowerCase().includes(text));

  $("historyBody").innerHTML = rows.length ? "" :
    `<tr><td colspan="5">${emptyHTML("No transactions yet. Borrow a book to start!")}</td></tr>`;
  for (const t of rows) {
    const tr = document.createElement("tr");
    tr.innerHTML = `
      <td>${t.id}</td>
      <td><span class="pill ${t.activity === "Borrowed" ? "out" : "ok"}">${t.activity}</span></td>
      <td>${esc(t.title)}<br><small>${esc(t.isbn)}</small></td>
      <td>${esc(t.patron)}<br><small>${esc(t.card)}</small></td>
      <td>${t.date}</td>`;
    tr.style.cursor = "pointer";
    tr.title = "Show receipt";
    tr.onclick = () => showReceipt(t.id);
    $("historyBody").appendChild(tr);
  }
}

function renderGenreChips() {
  $("genreChips").innerHTML = "";
  for (const g of ["All", ...GENRES]) {
    const chip = document.createElement("button");
    chip.className = "chip" + (g === genreFilter ? " active" : "");
    chip.textContent = g;
    chip.onclick = () => { genreFilter = g; renderGenreChips(); renderBooks(); };
    $("genreChips").appendChild(chip);
  }
}


// ---------- Borrow ----------
function bookLineHTML(b) {
  return `${coverHTML(b)}<div><b>${esc(b.title)}</b><small>${esc(b.author)} · ${esc(b.isbn)}</small></div>`;
}

function openBorrow(book) {
  currentBook = book;
  $("borrowBook").innerHTML = bookLineHTML(book);
  const select = $("borrowMember");
  select.innerHTML = `<option value="">Choose a member...</option>`;
  for (const p of data.patrons) {
    const option = document.createElement("option");
    option.value = p.card;
    option.textContent = `${p.name} (${p.card})` + (p.fees > 0 ? ` - owes RWF ${money(p.fees)}` : "");
    option.disabled = p.fees > 0;     // same rule as the C++: no borrowing with fees
    select.appendChild(option);
  }
  const blocked = data.patrons.filter(p => p.fees > 0).length;
  $("borrowHint").className = "hint";
  $("borrowHint").textContent = blocked
    ? `${blocked} member(s) can't borrow until their fees are paid (Members tab).`
    : "";
  $("borrowDate").value = data.today;
  $("borrowError").textContent = "";
  openPopup("borrowPopup");
}

$("borrowForm").onsubmit = async e => {
  e.preventDefault();
  const answer = await api(query("/borrow", {
    isbn: currentBook.isbn, card: $("borrowMember").value, date: $("borrowDate").value }));
  if (!answer) return;
  if (answer.error) { $("borrowError").textContent = answer.error; return; }
  closePopup("borrowPopup");
  showReceipt(answer.receipt);
};


// ---------- Return ----------
function openReturn(book) {
  currentBook = book;
  $("returnBook").innerHTML = bookLineHTML(book);
  $("returnHint").textContent = `Borrowed by ${book.borrowerName || "?"} (${book.borrowerCard})`;
  $("returnDate").value = data.today;
  $("returnError").textContent = "";
  openPopup("returnPopup");
}

$("returnForm").onsubmit = async e => {
  e.preventDefault();
  const answer = await api(query("/return", { isbn: currentBook.isbn, date: $("returnDate").value }));
  if (!answer) return;
  if (answer.error) { $("returnError").textContent = answer.error; return; }
  closePopup("returnPopup");
  showReceipt(answer.receipt);
};


// ---------- Receipt (like printReceipt in main.cpp) ----------
function showReceipt(id) {
  const t = data.transactions.find(x => x.id === id);
  if (!t) return;
  const rows = [
    ["Library", data.libraryName],
    ["Transaction ID", t.id],
    ["Activity", t.activity === "Borrowed" ? "CHECK OUT" : "CHECK IN"],
    ["Book", t.title],
    ["ISBN", t.isbn],
    ["Member", t.patron],
    ["Card number", t.card],
    ["Date", t.date]
  ];
  $("receiptBody").innerHTML = rows.map(([k, v]) => `<dt>${k}</dt><dd>${esc(v)}</dd>`).join("");
  openPopup("receiptPopup");
}


// ---------- Add a book ----------
function openAddBook() {
  $("bookForm").reset();
  $("fYear").value = data ? data.today.slice(0, 4) : "";
  $("fYear").max = $("fYear").value;
  chosenGenre = 1;
  renderGenrePicker();
  updatePreview();
  $("bookError").textContent = "";
  openPopup("bookPopup");
  setTimeout(() => $("fTitle").focus(), 200);
}

function renderGenrePicker() {
  $("genrePicker").innerHTML = "";
  GENRES.forEach((g, i) => {
    const option = document.createElement("button");
    option.type = "button";
    option.className = `genre-option g-${g}` + (chosenGenre === i + 1 ? " selected" : "");
    option.innerHTML = `<span><img src="images/${g.toLowerCase()}.svg" alt=""></span>${g}`;
    option.onclick = () => { chosenGenre = i + 1; renderGenrePicker(); updatePreview(); };
    $("genrePicker").appendChild(option);
  });
}

// The cover in the popup changes while you type
function updatePreview() {
  $("bookPreview").innerHTML = coverHTML({
    title: $("fTitle").value.trim() || "Book title",
    author: $("fAuthor").value.trim() || "Author",
    genre: GENRES[chosenGenre - 1],
    borrowed: false
  });
}

$("bookForm").onsubmit = async e => {
  e.preventDefault();
  const answer = await api(query("/addBook", {
    isbn: $("fIsbn").value, title: $("fTitle").value, author: $("fAuthor").value,
    year: $("fYear").value, genre: chosenGenre }));
  if (!answer) return;
  if (answer.error) { $("bookError").textContent = answer.error; return; }
  closePopup("bookPopup");
  showTab("books");
  showToast(answer.message);
};


// ---------- New library ----------
function openAddLibrary() {
  $("libraryForm").reset();
  $("libraryError").textContent = "";
  openPopup("libraryPopup");
  setTimeout(() => $("lName").focus(), 200);
}

$("libraryForm").onsubmit = async e => {
  e.preventDefault();
  const answer = await api(query("/addLibrary", { name: $("lName").value }));
  if (!answer) return;
  if (answer.error) { $("libraryError").textContent = answer.error; return; }
  closePopup("libraryPopup");   // the server switched to the new library
  showTab("books");
  showToast(answer.message);
};


// ---------- New member ----------
function openAddMember() {
  $("memberForm").reset();
  $("mCard").value = data ? data.nextCard : "";
  $("mFees").value = 0;
  $("memberError").textContent = "";
  openPopup("memberPopup");
  setTimeout(() => $("mName").focus(), 200);
}

$("memberForm").onsubmit = async e => {
  e.preventDefault();
  const answer = await api(query("/addPatron", {
    name: $("mName").value, card: $("mCard").value, fees: $("mFees").value || 0 }));
  if (!answer) return;
  if (answer.error) { $("memberError").textContent = answer.error; return; }
  closePopup("memberPopup");
  showTab("members");
  showToast(answer.message);
};


// ---------- Fees ----------
function openFees(member) {
  currentMember = member;
  $("feesTitle").textContent = `Fees for ${member.name}`;
  $("feesText").textContent = member.fees > 0
    ? `Currently owes RWF ${money(member.fees)}. Members with fees can't borrow.`
    : "This member owes nothing right now.";
  $("feesAmount").value = member.fees;
  $("feesError").textContent = "";
  openPopup("feesPopup");
}

async function saveFees(amount) {
  const answer = await api(query("/fees", { card: currentMember.card, amount }));
  if (!answer) return;
  if (answer.error) { $("feesError").textContent = answer.error; return; }
  closePopup("feesPopup");
  showToast(amount == 0 ? `${currentMember.name} has paid. They can borrow again.` : answer.message);
}

$("feesForm").onsubmit = e => { e.preventDefault(); saveFees($("feesAmount").value); };
$("paidBtn").onclick = () => saveFees(0);


// ---------- Tabs, popups and messages ----------
function showTab(name) {
  document.querySelectorAll(".tab").forEach(t => t.classList.toggle("active", t.dataset.tab === name));
  document.querySelectorAll(".panel").forEach(p => p.classList.toggle("hidden", p.id !== name + "Tab"));
}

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

// Cancel buttons, clicking outside a popup, and the Escape key close popups
document.querySelectorAll("[data-close]").forEach(btn =>
  btn.addEventListener("click", () => btn.closest(".overlay").classList.remove("open")));
document.querySelectorAll(".overlay").forEach(o =>
  o.addEventListener("mousedown", e => { if (e.target === o) o.classList.remove("open"); }));
document.addEventListener("keydown", e => {
  if (e.key === "Escape") document.querySelectorAll(".overlay.open").forEach(o => o.classList.remove("open"));
});


// ---------- Buttons and search boxes ----------
document.querySelectorAll(".tab").forEach(t => t.onclick = () => showTab(t.dataset.tab));
$("librarySelect").onchange = e => switchLibrary(e.target.value);
$("addLibraryBtn").onclick = openAddLibrary;
$("addBookBtn").onclick = openAddBook;
$("addMemberBtn").onclick = openAddMember;
$("fTitle").oninput = updatePreview;
$("fAuthor").oninput = updatePreview;
$("bookSearch").oninput = renderBooks;
$("statusFilter").onchange = renderBooks;
$("memberSearch").oninput = renderMembers;
$("feeFilter").onchange = renderMembers;
$("historySearch").oninput = renderHistory;


// ---------- When the page opens ----------
renderGenreChips();
if (location.protocol === "file:") {
  // the page was double-clicked instead of opened through the C++ server
  showToast("Open http://localhost:8082 in the browser (not the file).", "error");
} else {
  api(query("/data"));
}
