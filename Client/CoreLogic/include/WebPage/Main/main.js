const token = localStorage.getItem("token");
const url = "https://ark-falcons.koyeb.app";

if (!token) {
    window.location.href = "/login.html";
}

const loadingVeil = document.getElementById("loadingVeil");

const parentName = document.getElementById("parentName");
const deviceHwid = document.getElementById("deviceHwid");
const deviceLinkedAt = document.getElementById("deviceLinkedAt");

const devicePill = document.getElementById("devicePill");
const deviceStatusText = document.getElementById("deviceStatusText");

const logoutBtn = document.getElementById("logoutBtn");

const video = document.getElementById("video");
const screenEmpty = document.getElementById("screenEmpty");


// Apps
const appsEmpty = document.getElementById("appsEmpty");
const appsTableBody = document.getElementById("appsTableBody");

const selectAllApps = document.getElementById("selectAllApps");

const appsAction = document.getElementById("appsAction");
const applyTimeBtn = document.getElementById("applyTimeBtn");
const applySelectedBtn = document.getElementById("applySelectedBtn");
const applyAllBtn = document.getElementById("applyAllBtn");


// Network
const tcpEmpty = document.getElementById("tcpEmpty");
const tcpTableBody = document.getElementById("tcpTableBody");


// Times
const timeEmpty = document.getElementById("timeEmpty");
const timeTableBody = document.getElementById("timeTableBody");

const timeName = document.getElementById("timeName");
const timeHour = document.getElementById("timeHour");
const timeMinutes = document.getElementById("timeMinutes");
const addTimeBtn = document.getElementById("addTimeBtn");
const timePeriod = document.getElementById("timePeriod");

const appsSearch = document.getElementById("appsSearch");
const appsCount = document.getElementById("appsCount");
//const appsNoResults = document.getElementById("appsNoResults");

// Service
const stopServiceBtn = document.getElementById("stopServiceBtn");


video.muted = true;


let parentHwid = null;


// ============================================================
// SOCKET.IO-STYLE WRAPPER OVER NATIVE WEBSOCKET
//
// Crow (and most plain C++ WS servers) don't speak the
// Socket.IO wire protocol — they just send/receive raw
// WebSocket frames. This wrapper gives you the same
// `.emit(event, data)` / `.on(event, handler)` surface
// you already had, backed by a plain WebSocket and a
// simple JSON envelope: { "event": "...", "data": ... }
//
// Server side (Crow) just needs to:
//   - read ws.handshake / query string for the token
//   - parse each incoming message as JSON {event, data}
//   - reply the same way
// ============================================================

class WSClient {

    constructor(url, { reconnectDelay = 1500, maxReconnectDelay = 15000 } = {}) {

        this.url = url;
        this.handlers = new Map();
        this.ws = null;

        this.reconnectDelay = reconnectDelay;
        this.maxReconnectDelay = maxReconnectDelay;
        this.currentDelay = reconnectDelay;

        this.shouldReconnect = true;
        this.queue = [];

        this._connect();
    }

    _connect() {

        this.ws = new WebSocket(this.url);

        this.ws.addEventListener("open", () => {

            this.currentDelay = this.reconnectDelay;

            // flush anything queued while we were offline
            while (this.queue.length > 0) {
                this.ws.send(this.queue.shift());
            }

            this._dispatch("connect", null);
        });

        this.ws.addEventListener("close", () => {

            this._dispatch("disconnect", null);

            if (this.shouldReconnect) {
                this._scheduleReconnect();
            }
        });

        this.ws.addEventListener("error", (err) => {
            this._dispatch("connect_error", err);
        });

        this.ws.addEventListener("message", (event) => {

            let msg;

            try {
                msg = JSON.parse(event.data);
            } catch (err) {
                console.error("WSClient: bad message", event.data, err);
                return;
            }

            if (!msg || typeof msg.event !== "string") {
                return;
            }

            this._dispatch(msg.event, msg.data);
        });
    }

    _scheduleReconnect() {

        setTimeout(() => {

            if (!this.shouldReconnect) {
                return;
            }

            this._connect();

        }, this.currentDelay);

        this.currentDelay = Math.min(
            this.currentDelay * 2,
            this.maxReconnectDelay
        );
    }

    _dispatch(event, data) {

        const list = this.handlers.get(event);

        if (!list) {
            return;
        }

        list.forEach((fn) => {
            try {
                fn(data);
            } catch (err) {
                console.error(`WSClient: handler for "${event}" threw`, err);
            }
        });
    }

    on(event, handler) {

        if (!this.handlers.has(event)) {
            this.handlers.set(event, []);
        }

        this.handlers.get(event).push(handler);

        return this;
    }

    emit(event, data) {

        const payload = JSON.stringify({ event, data });

        if (this.ws && this.ws.readyState === WebSocket.OPEN) {
            this.ws.send(payload);
        } else {
            // not connected yet (or reconnecting) — queue it
            this.queue.push(payload);
        }

        return this;
    }

    close() {
        this.shouldReconnect = false;
        if (this.ws) {
            this.ws.close();
        }
    }
}


// Build ws:// or wss:// URL matching the page protocol.
// Token goes in the query string since native WebSocket can't
// set an Authorization header from the browser.
function buildSocketUrl() {

    const proto = window.location.protocol === "https:" ? "wss:" : "ws:";

    const base = `${proto}//${window.location.host}/api/socket`;

    const params = new URLSearchParams({ token: token || "" });

    return `${base}?${params.toString()}`;
}


let socket = null;

async function loadSession() {
    try {
        const res = await fetch(url + "/auth/me", {
            headers: {
                Authorization: `Bearer ${token}`
            }
        });

        if (!res.ok) {
            localStorage.removeItem("token");
            window.location.replace("./login.html");
            return;
        }

        const data = await res.json();

        parentName.textContent = data.parent.name;
        deviceHwid.textContent = data.parent.hwid;
        parentHwid = data.parent.hwid;

        deviceLinkedAt.textContent =
            new Date(data.parent.createdAt).toLocaleDateString("ar-EG");

        loadingVeil.style.display = "none";

        socket = new WSClient(buildSocketUrl());

        socket.emit("get-device-data", parentHwid);

        // ============================================================
        // SOCKET CONNECTION
        // ============================================================

        socket.on(
            "connect",
            () => {

                devicePill.classList.remove(
                    "offline"
                );

                devicePill.classList.add(
                    "online"
                );

                deviceStatusText.textContent =
                    "متصل بالسيرفر";
            }
        );


        socket.on(
            "disconnect",
            () => {

                devicePill.classList.remove(
                    "online"
                );

                devicePill.classList.add(
                    "offline"
                );

                deviceStatusText.textContent =
                    "غير متصل";
            }
        );


        socket.on(
            "connect_error",
            (err) => {

                console.error(
                    "socket connect_error:",
                    err
                );
            }
        );


        // ============================================================
        // VIDEO
        // ============================================================

        socket.on(
            "video-ready",
            (data) => {

                video.src =
                    data.url;

                video.load();

                video.style.display =
                    "block";

                screenEmpty.style.display =
                    "none";

                video.play().catch(() => { });
            }
        );


        // ============================================================
        // APPS DATA
        // ============================================================

        socket.on("apps-usage", (data) => {
            if (data && data.hwid && parentHwid && data.hwid !== parentHwid)
                return;
            renderAppsUsage(data && data.times);
        });


        // ============================================================
        // NETWORK DATA
        // ============================================================

        socket.on("tcp-usage", (data) => {
            if (data && data.hwid && parentHwid && data.hwid !== parentHwid)
                return;
            renderTcpUsage(data && data.session);
        });

        socket.on("time-usage", (data) => {
            if (data && data.hwid && parentHwid && data.hwid !== parentHwid)
                return;
            renderTimes(data && data.events);
        });

        // ============================================================
        // DEVICE DATA
        // ============================================================

        socket.on(
            "device-data",
            (data) => {

                renderAppsUsage(
                    data && data.times
                );

                renderTcpUsage(
                    data && data.session
                );

                renderTimes(
                    data && data.events
                );
            }
        );

    } catch (err) {
        loadingVeil.textContent = "تعذر الاتصال بالسيرفر " + err;
        console.error(err);
    }
}

// ============================================================
// HELPERS
// ============================================================

function formatDuration(seconds) {

    seconds = Math.max(
        0,
        Math.floor(Number(seconds) || 0)
    );

    const pad = (n) =>
        String(n).padStart(2, "0");

    const h = Math.floor(seconds / 3600);

    const m = Math.floor(
        (seconds % 3600) / 60
    );

    const s = seconds % 60;

    return `${pad(h)}:${pad(m)}:${pad(s)}`;
}


function formatBytes(bytes) {

    const mb =
        (Number(bytes) || 0) /
        (1024 * 1024);

    return `${mb.toFixed(2)} MB`;
}


function escapeHtml(str) {

    const div =
        document.createElement("div");

    div.textContent = String(str);

    return div.innerHTML;
}


// ============================================================
// APPS
// ============================================================

// ============================================================
// APPS (keyed in-place rendering)
// ============================================================

const STATUS_META = {
    free: { label: "نشط", cls: "free" },
    frozen: { label: "مجمّد", cls: "frozen" },
    terminated: { label: "تم الإنهاء", cls: "terminated" },
};

const ACTION_TO_STATUS = { freeze: "frozen", terminate: "terminated" };

const appRows = new Map();    // name -> { tr, checkbox, timeCell, statusEl, freezeBtn, terminateBtn, status }
let searchTerm = "";

function normalizeStatus(s) {
    s = String(s || "").toLowerCase();
    if (["freeze", "frozen", "freezed", "suspended"].includes(s)) return "frozen";
    if (["terminate", "terminated", "killed"].includes(s)) return "terminated";
    return "free";
}

function setRowStatus(row, status) {
    row.status = status;
    const meta = STATUS_META[status];
    row.statusEl.className = "app-status " + meta.cls;
    row.statusEl.textContent = meta.label;
    row.tr.classList.toggle("is-terminated", status === "terminated");
    row.freezeBtn.disabled = status !== "free";
    row.terminateBtn.disabled = status === "terminated";
}

function createAppRow(name) {
    const tr = document.createElement("tr");
    tr.dataset.name = name;

    const checkTd = document.createElement("td");
    checkTd.className = "check-col";
    const checkbox = document.createElement("input");
    checkbox.type = "checkbox";
    checkbox.className = "app-checkbox";
    checkTd.appendChild(checkbox);

    const nameTd = document.createElement("td");
    nameTd.className = "app-name";
    nameTd.textContent = name;
    nameTd.title = name;

    const timeCell = document.createElement("td");
    timeCell.className = "mono";

    const statusTd = document.createElement("td");
    const statusEl = document.createElement("span");
    statusTd.appendChild(statusEl);

    const actionsTd = document.createElement("td");
    const actions = document.createElement("div");
    actions.className = "row-actions";

    const freezeBtn = document.createElement("button");
    freezeBtn.className = "row-btn freeze";
    freezeBtn.dataset.action = "freeze";
    freezeBtn.textContent = "تجميد";

    const terminateBtn = document.createElement("button");
    terminateBtn.className = "row-btn terminate";
    terminateBtn.dataset.action = "terminate";
    terminateBtn.textContent = "إنهاء";

    actions.append(freezeBtn, terminateBtn);
    actionsTd.appendChild(actions);

    tr.append(checkTd, nameTd, timeCell, statusTd, actionsTd);

    const row = { tr, checkbox, timeCell, statusEl, freezeBtn, terminateBtn, status: "free" };
    setRowStatus(row, "free");
    return row;
}

function renderAppsUsage(apps) {

    apps = Array.isArray(apps) ? apps.filter((a) => a && a.name) : [];

    const seen = new Set();

    apps.forEach((app, index) => {

        const name = String(app.name);
        seen.add(name);

        let row = appRows.get(name);

        if (!row) {
            row = createAppRow(name);
            appRows.set(name, row);
        }

        // update only what changed
        const timeText = formatDuration(app.time);
        if (row.timeCell.textContent !== timeText) {
            row.timeCell.textContent = timeText;
        }

        // server-provided status wins if present, otherwise keep local one
        if (app.status !== undefined) {
            const s = normalizeStatus(app.status);
            if (s !== row.status) setRowStatus(row, s);
        }

        // keep server order without recreating rows
        if (appsTableBody.children[index] !== row.tr) {
            appsTableBody.insertBefore(row.tr, appsTableBody.children[index] || null);
        }
    });

    // remove apps that no longer exist
    for (const [name, row] of appRows) {
        if (!seen.has(name)) {
            row.tr.remove();
            appRows.delete(name);
        }
    }

    appsEmpty.style.display = appRows.size === 0 ? "" : "none";

    applyAppsFilter();
}

// ---------- search ----------

function applyAppsFilter() {

    const term = searchTerm.trim().toLowerCase();
    let visible = 0;

    for (const [name, row] of appRows) {
        const match = !term || name.toLowerCase().includes(term);
        row.tr.hidden = !match;
        if (match) visible++;
    }

    appsCount.textContent = appRows.size ? `${visible}/${appRows.size}` : "";
    //appsNoResults.style.display = appRows.size > 0 && visible === 0 ? "" : "none";

    syncSelectAll();
}

appsSearch.addEventListener("input", () => {
    searchTerm = appsSearch.value;
    applyAppsFilter();
});

// ---------- selection ----------

function getVisibleRows() {
    return [...appRows.entries()].filter(([, row]) => !row.tr.hidden);
}

function syncSelectAll() {
    const visible = getVisibleRows();
    selectAllApps.checked =
        visible.length > 0 && visible.every(([, row]) => row.checkbox.checked);
}

selectAllApps.addEventListener("change", () => {
    // affects only the rows currently shown by the search filter
    getVisibleRows().forEach(([, row]) => {
        row.checkbox.checked = selectAllApps.checked;
    });
});

appsTableBody.addEventListener("change", (event) => {
    if (event.target.classList.contains("app-checkbox")) syncSelectAll();
});

// ---------- actions ----------

function markStatus(names, action) {
    const status = ACTION_TO_STATUS[action];
    if (!status) return;
    names.forEach((name) => {
        const row = appRows.get(name);
        if (row) setRowStatus(row, status);
    });
}

// per-app buttons
appsTableBody.addEventListener("click", (event) => {

    const btn = event.target.closest(".row-btn");
    if (!btn || btn.disabled) return;

    const name = btn.closest("tr").dataset.name;
    const action = btn.dataset.action;

    socket.emit("app-action", { app: name, action });
    markStatus([name], action);
});

// selected apps
applySelectedBtn.addEventListener("click", () => {

    const action = appsAction.value;

    const apps = getVisibleRows().filter(([, row]) => row.checkbox.checked).map(([name]) => name);

    if (apps.length === 0) {
        alert("اختار تطبيق واحد على الأقل.");
        return;
    }

    socket.emit("apps-action", { action, apps });
    markStatus(apps, action);
});

applyTimeBtn.addEventListener("click", () => {

    const action = appsAction.value;
    const apps = getVisibleRows().filter(([, row]) => row.checkbox.checked).map(([name]) => name);

    if (apps.length === 0) {
        alert("اختار تطبيق واحد على الأقل.");
        return;
    }

    socket.emit("time-action", { action, apps });
});

// all apps
applyAllBtn.addEventListener("click", () => {

    const action = appsAction.value;
    if (action === "nothing") return;

    socket.emit("apps-action-all", { action });
    markStatus([...appRows.keys()], action);
});


// ============================================================
// NETWORK
// ============================================================

function renderTcpUsage(sessions) {

    sessions = Array.isArray(sessions)
        ? sessions.filter(
            (s) => s && s.name
        )
        : [];


    if (sessions.length === 0) {

        tcpEmpty.style.display = "";
        tcpTableBody.innerHTML = "";

        return;
    }


    tcpEmpty.style.display = "none";


    tcpTableBody.innerHTML =
        sessions.map((session) => {

            const name =
                escapeHtml(session.name);

            return `
                <tr>

                    <td class="app-name"
                        title="${name}">
                        ${name}
                    </td>

                    <td class="net-down">
                        ↓ ${formatBytes(session.download)}
                    </td>

                    <td class="net-up">
                        ↑ ${formatBytes(session.upload)}
                    </td>

                </tr>
            `;

        }).join("");
}


// ============================================================
// TIMES
// ============================================================

function renderTimes(times) {

    times = Array.isArray(times)
        ? times.filter(Boolean)
        : [];


    if (times.length === 0) {

        timeEmpty.style.display = "";
        timeTableBody.innerHTML = "";

        return;
    }


    timeEmpty.style.display = "none";


    timeTableBody.innerHTML =
        times.map((time) => {

            const name =
                escapeHtml(time.name || "—");

            let hour = String(Number(time.hours) || 0).padStart(2, "0");
            const minutes = String(Number(time.mins) || 0).padStart(2, "0");
            const period = hour > 12 ? "PM" : "AM";
            if (hour > 12)
                hour -= 12;

            return `<tr>
                        <td>
                            ${name}
                        </td>

                        <td class="mono">
                            ${hour}:${minutes}${period}
                        </td>

                        <td>

                            <span class="time-status">
                                مفعّل
                            </span>

                        </td>
                    </tr>`;

        }).join("");
}


// ============================================================
// APP SELECTION
// ============================================================

selectAllApps.addEventListener(
    "change",
    () => {

        const checkboxes =
            document.querySelectorAll(
                ".app-checkbox"
            );


        checkboxes.forEach(
            (checkbox) => {
                checkbox.checked =
                    selectAllApps.checked;
            }
        );
    }
);


// Keep "select all" state updated
appsTableBody.addEventListener(
    "change",
    (event) => {

        if (
            !event.target.classList.contains(
                "app-checkbox"
            )
        ) {
            return;
        }


        const checkboxes =
            [...document.querySelectorAll(
                ".app-checkbox"
            )];


        selectAllApps.checked =
            checkboxes.length > 0 &&
            checkboxes.every(
                (checkbox) => checkbox.checked
            );
    }
);

// ============================================================
// INDIVIDUAL APP ACTION
// ============================================================

appsTableBody.addEventListener(
    "change",
    (event) => {

        if (
            !event.target.classList.contains(
                "app-action"
            )
        ) {
            return;
        }


        const action =
            event.target.value;

        const appName =
            event.target.dataset.name;


        if (action === "nothing") {
            return;
        }


        socket.emit(
            "app-action",
            {
                hwid: parentHwid,
                app: appName,
                action
            }
        );
    }
);


// ============================================================
// ADD TIME
// ============================================================

addTimeBtn.addEventListener(
    "click",
    () => {

        const name = timeName.value.trim();
        let hour = Number(timeHour.value);
        const minutes = Number(timeMinutes.value);
        const period = timePeriod.value;

        if (!name) {
            alert("اكتب اسم للوقت.");
            return;
        }


        if (!Number.isInteger(hour) || hour < 1 || hour > 12) {
            alert("الساعة لازم تكون من 1 إلى 12.");
            return;
        }
        if (!Number.isInteger(minutes) || minutes < 0 || minutes > 59) {
            alert("الدقائق لازم تكون من 0 إلى 59.");
            return;
        }
        if (hour == 12 && period == "AM")
            hour = 0;
        socket.emit("add-time", { name, hour, minutes, period });


        timeName.value = "";
        timeHour.value = "";
        timeMinutes.value = "";
    }
);


// ============================================================
// STOP SERVICE
// ============================================================

stopServiceBtn.addEventListener(
    "click",
    () => {

        const confirmed =
            confirm(
                "متأكد إنك عايز توقف الخدمة على الجهاز؟"
            );


        if (!confirmed) {
            return;
        }


        socket.emit(
            "stop-service",
            {
                hwid: parentHwid
            }
        );
    }
);


// ============================================================
// SESSION
// ============================================================




// ============================================================
// LOGOUT
// ============================================================

logoutBtn.addEventListener(
    "click",
    () => {

        localStorage.removeItem("token");

        window.location.href =
            "/login.html";
    }
);





// Existing video fallback
//video.src = "/output.mp4";


loadSession();