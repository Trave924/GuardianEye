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

        loadingVeil.style.display = "none";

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

socket.on("video-ready", (data) => {
    video.src = data.url;
    video.style.display = "block";
    screenEmpty.style.display = "none";
});

video.src = "/output.mp4"

loadSession();