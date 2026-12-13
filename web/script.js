let ModuleInstance = null;
let visitTimes = {};
let shownURL = null;

function fmtTime(d) {
    return d.toLocaleTimeString([], { hour: "numeric", minute: "2-digit" });
}

// Initialize the browser engine
async function initializeBrowser() {

    try {

        ModuleInstance = await createBrowserModule();

        ModuleInstance.ccall(
            "browser_init",
            null,
            [],
            []
        );

        updateInterface();

    } catch (error) {

        console.error("Browser initialization failed:", error);

        document.getElementById("pageContent").innerHTML =
            "<h2>Failed to load Browser Engine</h2>" +
            "<p>Please check that server.py is running.</p>";
    }
}

// Call a C function
function callC(functionName, returnType, argTypes = [], args = []) {

    if (!ModuleInstance)
        return null;

    return ModuleInstance.ccall(
        functionName,
        returnType,
        argTypes,
        args
    );
}

// Show the last message from the C code
function showMessage(text) {

    const el = document.getElementById("message");

    el.textContent = text || "";
    el.className = text ? "message show" : "message";
}

// Visit a new page
function visitPage() {

    const input = document.getElementById("urlInput");

    const url = input.value.trim();

    if (url === "")
        return;

    callC("browser_visit", null, ["string"], [url]);

    showMessage(callC("browser_last_message", "string"));

    // remember the time of the new entry
    visitTimes[callC("browser_history_count", "number") - 1] = new Date();

    updateInterface();

    input.value = "";
}

// Go Back
function goBack() {

    callC("browser_back", "number");

    showMessage(callC("browser_last_message", "string"));

    updateInterface();
}

// Go Forward
function goForward() {

    callC("browser_forward", "number");

    showMessage(callC("browser_last_message", "string"));

    updateInterface();
}

// Open a page from the history list
function openHistoryPage(index) {

    callC("browser_go_to_history", "number", ["number"], [index]);

    showMessage(callC("browser_last_message", "string"));

    updateInterface();
}

// Clear History
function clearHistory() {

    if (!confirm("Are you sure you want to clear all history?"))
        return;

    callC("browser_clear", null);

    visitTimes = {};

    showMessage("");

    updateInterface();
}

// Delete one page from the history
function deleteHistoryItem(url, index, event) {

    event.stopPropagation();

    callC("browser_delete_history", "number", ["string"], [url]);

    showMessage(callC("browser_last_message", "string"));

    shiftTimes(index);

    updateInterface();
}

// Move the saved times one step left after a delete
function shiftTimes(deletedIndex) {

    const count = callC("browser_history_count", "number");

    const next = {};

    for (let i = 0; i < count; i++) {

        const from = i < deletedIndex ? i : i + 1;

        if (visitTimes[from])
            next[i] = visitTimes[from];
    }

    visitTimes = next;
}

// Search a page in the history
function searchHistory() {

    const input = document.getElementById("historySearch");

    const url = input.value.trim();

    if (url === "")
        return;

    const found = callC("browser_search_history", "number", ["string"], [url]);

    showMessage(found
        ? "Found in History: " + url
        : "Website not found in History");
}

// Add the current page to the bookmarks
function addBookmark() {

    const url = callC("browser_current_url", "string");

    if (!url) {

        showMessage("Open a page first");
        return;
    }

    callC("browser_bookmark_add", "number", ["string"], [url]);

    showMessage(callC("browser_last_message", "string"));

    updateInterface();
}

// Delete one bookmark
function deleteBookmarkItem(url, event) {

    event.stopPropagation();

    callC("browser_bookmark_delete", "number", ["string"], [url]);

    showMessage(callC("browser_last_message", "string"));

    updateInterface();
}

// Search a page in the bookmarks
function searchBookmarks() {

    const input = document.getElementById("bookmarkSearch");

    const url = input.value.trim();

    if (url === "")
        return;

    const found = callC("browser_bookmark_search", "number", ["string"], [url]);

    showMessage(found
        ? "Found in Bookmarks: " + url
        : "Website not found in Bookmarks");
}

const KNOWN = {
  wikipedia: "wikipedia.org",
  python: "python.org",
  mozilla: "mozilla.org",
};

// يحول اللي اتكتب لرابط كامل للعرض بس (الهيستوري بيحتفظ باللي اتكتب)
function toFullURL(url) {
  let u = url.trim();

  if (/^https?:\/\//i.test(u)) return u;

  const host = u.split("/")[0];

  if (!host.includes(".") && host !== "localhost")
    u = (KNOWN[host.toLowerCase()] || host + ".com") + u.slice(host.length);

  return "https://" + u;
}

// Display current page
function displayCurrentPage() {

    const url = callC("browser_current_url", "string");

    const pageContent = document.getElementById("pageContent");

    if (url === shownURL) return;

    shownURL = url;

    if (!url) {

        pageContent.innerHTML = `
            <div class="welcome">
                <h1>Welcome to HistoryX</h1>
                <p>Your simple Browser History Manager.</p>
                <p class="hint">Enter a URL above to visit a page.</p>
            </div>
        `;

        return;
    }

    const safeURL = escapeHTML(url);
    const fullRaw = toFullURL(url);
    const full = escapeHTML(fullRaw);

    pageContent.innerHTML = `
        <div class="welcome">
            <h1>Loading…</h1>
            <p>${safeURL}</p>
        </div>
    `;

    fetch("/embed?url=" + encodeURIComponent(fullRaw))
      .then((r) => r.json())
      .then((d) => d.ok)
      .catch(() => false)
      .then((ok) => {
        if (shownURL !== url) return;

        pageContent.innerHTML = ok
          ? `
                <div class="site-bar">
                    <span>${safeURL}</span>
                    <a href="${full}" target="_blank" rel="noopener">Open in new tab ↗</a>
                </div>
                <iframe class="site-frame" src="${full}" referrerpolicy="no-referrer"></iframe>
            `
          : `
                <div class="welcome">
                    <h1>Page Loaded Successfully!</h1>
                    <p>You are currently visiting:</p>
                    <h2>${safeURL}</h2>
                    <p class="hint">
                        This site doesn't allow being shown here.
                        <a href="${full}" target="_blank" rel="noopener">Open it in a new tab ↗</a>
                    </p>
                </div>
            `;
      });

    document.getElementById("urlInput").value = url;
}

// Display History List (oldest first)
function displayHistory() {

    const historyList = document.getElementById("historyList");

    const count = callC("browser_history_count", "number");

    const currentURL = callC("browser_current_url", "string");

    historyList.innerHTML = "";

    if (count === 0) {

        historyList.innerHTML = `
            <div class="empty">
                <div class="empty-icon"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg></div>
                <p>No browsing history yet.</p>
                <small>Visited pages will show up here.</small>
            </div>
        `;

    } else {

        // آخر موضع ليها في القائمة هو اللي يتعلّم كصفحة حالية
        let activeIndex = -1;

        for (let k = 0; k < count; k++) {
            if (callC("browser_history_url", "string", ["number"], [k]) === currentURL)
                activeIndex = k;
        }

        // الأحدث فوق (عرض بس، الليست نفسها مترتبة من الأقدم للأحدث)
        for (let i = count - 1; i >= 0; i--) {

            const url = callC(
                "browser_history_url",
                "string",
                ["number"],
                [i]
            );

            const item = document.createElement("div");

            item.className = "history-item";

            if (i === activeIndex)
                item.classList.add("active");

            const letter = escapeHTML((url.replace(/^https?:\/\//, "").replace(/^www\./, "")[0] || "?").toUpperCase());
            const when = visitTimes[i] ? fmtTime(visitTimes[i]) : "Entry " + (i + 1);

            item.innerHTML = `
                <span class="number">${i + 1}</span>
                <span class="avatar">${letter}</span>
                <div class="item-text">
                    <strong>${escapeHTML(url)}</strong>
                    <small>${when}</small>
                </div>
                <button class="delete-btn" title="Delete from History">×</button>
            `;

            item.addEventListener("click", () => {
                openHistoryPage(i);
            });

            item.querySelector(".delete-btn").addEventListener("click", event => {
                deleteHistoryItem(url, i, event);
            });

            historyList.appendChild(item);
        }
    }

    document.getElementById("pageCount").textContent =
        `${count} Pages`;
}

// Display the bookmarks
function displayBookmarks() {

    const bookmarkList = document.getElementById("bookmarkList");

    const count = callC("browser_bookmark_count", "number");

    bookmarkList.innerHTML = "";

    document.getElementById("bookmarkCount").textContent = count;

    if (count === 0) {

        bookmarkList.innerHTML = `
            <div class="empty">
                                <div class="empty-icon"><svg viewBox="0 0 24 24"><path d="M12 3l2.7 5.6 6.1.9-4.4 4.3 1 6.1L12 17l-5.4 2.9 1-6.1L3.2 9.5l6.1-.9z"/></svg></div>
                <p>No bookmarks yet.</p>
                <small>Open a page and click ★ to save it.</small>
            </div>
        `;

        return;
    }

    for (let i = 0; i < count; i++) {

        const url = callC(
            "browser_bookmark_url",
            "string",
            ["number"],
            [i]
        );

        const item = document.createElement("div");

        item.className = "history-item bookmark-item";

        item.innerHTML = `
            <span class="avatar bookmark-avatar">${escapeHTML((url.replace(/^https?:\/\//, "").replace(/^www\./, "")[0] || "?").toUpperCase())}</span>
            <div class="item-text">
                <strong>${escapeHTML(url)}</strong>
                <small>Bookmark ${i + 1}</small>
            </div>
            <button class="delete-btn" title="Delete from Bookmarks">×</button>
        `;

        item.addEventListener("click", () => {

            document.getElementById("urlInput").value = url;

            visitPage();
        });

        item.querySelector(".delete-btn").addEventListener("click", event => {
            deleteBookmarkItem(url, event);
        });

        bookmarkList.appendChild(item);
    }
}

// Show the two stacks
function displayStacks() {

    fillStack(
        "backStack",
        "browser_back_count",
        "browser_back_url",
        "Empty"
    );

    fillStack(
        "forwardStack",
        "browser_forward_count",
        "browser_forward_url",
        "Empty"
    );
}

// Fill one stack box with chips (the top of the stack is the first one)
function fillStack(elementId, countName, urlName, emptyText) {

    const box = document.getElementById(elementId);

    const count = callC(countName, "number") || 0;

    box.innerHTML = "";

    if (count === 0) {

        box.innerHTML = `<span class="stack-empty">${emptyText}</span>`;
        return;
    }

    for (let i = 0; i < count; i++) {

        const url = callC(urlName, "string", ["number"], [i]);

        const chip = document.createElement("span");

        chip.className = i === 0 ? "chip top" : "chip";

        chip.textContent = shortURL(url);

        chip.title = url;

        box.appendChild(chip);
    }
}

// Short name of a url for the stack chips
function shortURL(url) {

    const name = url.replace(/^https?:\/\//, "").replace(/^www\./, "");

    return name.length > 18 ? name.slice(0, 18) + "…" : name;
}

// Update the Back and Forward buttons
function updateNavButtons() {

    document.getElementById("backBtn").disabled = !callC("browser_can_back", "number");

    document.getElementById("forwardBtn").disabled = !callC("browser_can_forward", "number");
}

// Update the whole interface
function updateInterface() {

    updateNavButtons();

    displayCurrentPage();

    displayHistory();

    displayBookmarks();

    displayStacks();
}

// Refresh current display
function refreshPage() {
    shownURL = null;

    callC("browser_refresh", null);

    updateInterface();
}

// Escape HTML characters
function escapeHTML(value) {

    return String(value).replace(/[&<>"']/g, char => {

        const entities = {
            "&": "&amp;",
            "<": "&lt;",
            ">": "&gt;",
            '"': "&quot;",
            "'": "&#039;"
        };

        return entities[char];
    });
}

// Event Listeners
document.getElementById("visitBtn")
    .addEventListener("click", visitPage);

document.getElementById("backBtn")
    .addEventListener("click", goBack);

document.getElementById("forwardBtn")
    .addEventListener("click", goForward);

document.getElementById("refreshBtn")
    .addEventListener("click", refreshPage);

document.getElementById("clearBtn")
    .addEventListener("click", clearHistory);

document.getElementById("bookmarkBtn")
    .addEventListener("click", addBookmark);

document.getElementById("searchBtn")
    .addEventListener("click", searchHistory);

document.getElementById("bookmarkSearchBtn")
    .addEventListener("click", searchBookmarks);

document.getElementById("urlInput")
    .addEventListener("keydown", event => {

        if (event.key === "Enter")
            visitPage();
    });

document.getElementById("historySearch")
    .addEventListener("keydown", event => {

        if (event.key === "Enter")
            searchHistory();
    });

document.getElementById("bookmarkSearch")
    .addEventListener("keydown", event => {

        if (event.key === "Enter")
            searchBookmarks();
    });

    // ===== Side panel =====
const sidePanel = document.getElementById("sidePanel");

function setPanel(tab) {
    const open = tab !== null;
    sidePanel.classList.toggle("open", open);
    if (open) sidePanel.dataset.tab = tab;

    document.getElementById("railHome").classList.toggle("active", !open);
    document.getElementById("railHistory").classList.toggle("active", tab === "history");
    document.getElementById("railBookmarks").classList.toggle("active", tab === "bookmarks");
    document.getElementById("tabHistory").classList.toggle("active", tab === "history");
    document.getElementById("tabBookmarks").classList.toggle("active", tab === "bookmarks");
}

function togglePanel(tab) {
    const same = sidePanel.classList.contains("open") && sidePanel.dataset.tab === tab;
    setPanel(same ? null : tab);
}

document.getElementById("railHome").addEventListener("click", () => setPanel(null));
document.getElementById("railHistory").addEventListener("click", () => togglePanel("history"));
document.getElementById("railBookmarks").addEventListener("click", () => togglePanel("bookmarks"));
document.getElementById("tabHistory").addEventListener("click", () => setPanel("history"));
document.getElementById("tabBookmarks").addEventListener("click", () => setPanel("bookmarks"));
document.getElementById("panelClose").addEventListener("click", () => setPanel(null));

// Start application
initializeBrowser();
