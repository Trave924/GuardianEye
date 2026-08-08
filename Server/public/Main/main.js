const token = localStorage.getItem("token");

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

video.muted = true;

const appsEmpty = document.getElementById("appsEmpty");
const appsList = document.getElementById("appsList");
const tcpEmpty = document.getElementById("tcpEmpty");
const tcpList = document.getElementById("tcpList");

let parentHwid = null;

function formatDuration(seconds) {
    seconds = Math.max(0, Math.floor(Number(seconds) || 0));
    const pad = (n) => String(n).padStart(2, "0");
    const h = Math.floor(seconds / 3600);
    const m = Math.floor((seconds % 3600) / 60);
    const s = seconds % 60;
    return `${pad(h)}:${pad(m)}:${pad(s)}`;
}

function formatBytes(bytes) {
    const mb = (Number(bytes) || 0) / (1024 * 1024);
    return `${mb.toFixed(2)} MB`;
}

function escapeHtml(str) {
    const div = document.createElement("div");
    div.textContent = String(str);
    return div.innerHTML;
}

function renderAppsUsage(times) {
    times = Array.isArray(times) ? times.filter((t) => t && t.name) : [];

    if (times.length === 0) {
        appsEmpty.style.display = "";
        appsList.style.display = "none";
        appsList.innerHTML = "";
        return;
    }

    appsEmpty.style.display = "none";
    appsList.style.display = "";
    appsList.innerHTML = times
        .map((t) => `
            <div class="row">
                <span class="name" title="${escapeHtml(t.name)}">${escapeHtml(t.name)}</span>
                <span class="value">${formatDuration(t.time)}</span>
            </div>
        `)
        .join("");
}

function renderTcpUsage(sessions) {
    sessions = Array.isArray(sessions) ? sessions.filter((s) => s && s.name) : [];

    if (sessions.length === 0) {
        tcpEmpty.style.display = "";
        tcpList.style.display = "none";
        tcpList.innerHTML = "";
        return;
    }

    tcpEmpty.style.display = "none";
    tcpList.style.display = "";
    tcpList.innerHTML = sessions
        .map((s) => `
            <div class="row">
                <span class="name" title="${escapeHtml(s.name)}">${escapeHtml(s.name)}</span>
                <span class="net-cell">
                    <span class="down">↓ ${formatBytes(s.download)}</span>
                    <span class="up">↑ ${formatBytes(s.upload)}</span>
                </span>
            </div>
        `)
        .join("");
}

async function loadSession() {
    try {
        const res = await fetch("/auth/me", {
            headers: { Authorization: `Bearer ${token}` },
        });

        if (!res.ok) {
            localStorage.removeItem("token");
            window.location.href = "./login.html";
            return;
        }

        const data = await res.json();

        parentName.textContent = data.parent.name;
        deviceHwid.textContent = data.parent.hwid;
        deviceLinkedAt.textContent = new Date(data.parent.createdAt).toLocaleDateString("ar-EG");

        parentHwid = data.parent.hwid;

        loadingVeil.style.display = "none";

        socket.emit("get-device-data", parentHwid);

    } catch (err) {
        loadingVeil.textContent = "تعذر الاتصال بالسيرفر";
    }
}

logoutBtn.addEventListener("click", () => {
    localStorage.removeItem("token");
    window.location.href = "/login.html";
});

const socket = io();

// Placeholder wiring: once the child device streaming pipeline sends
// real handshake/heartbeat events scoped to this parent, flip this pill.
socket.on("connect", () => {

    devicePill.classList.remove("offline");
    devicePill.classList.add("online");
    deviceStatusText.textContent = "متصل بالسيرفر";
});

socket.on("disconnect", () => {
    devicePill.classList.remove("online");
    devicePill.classList.add("offline");
    deviceStatusText.textContent = "غير متصل";
});

socket.on("connect_error", (err) => {
    console.error("socket connect_error:", err);
});

socket.on("video-ready", (data) => {
    video.src = data.url;
    video.load();
    video.style.display = "block";
    screenEmpty.style.display = "none";
    video.play().catch(() => { });
});

socket.on("apps-usage", (data) => {
    if (data && data.hwid && parentHwid && data.hwid !== parentHwid) return;
    renderAppsUsage(data && data.times);
});

socket.on("tcp-usage", (data) => {
    if (data && data.hwid && parentHwid && data.hwid !== parentHwid) return;
    renderTcpUsage(data && data.sessions);
});

socket.on("device-data", (data) => {
    renderAppsUsage(data && data.times);
    renderTcpUsage(data && data.session);
});

video.src = "/output.mp4"

loadSession();