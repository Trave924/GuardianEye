// ============================================================
// SOCKET.IO-STYLE WRAPPER OVER NATIVE WEBSOCKET
//
// Same wrapper used on the dashboard page — gives you
// `.on(event, handler)` / `.emit(event, data)` backed by a
// plain WebSocket, so it works against a Crow (or any
// plain C++) WS server instead of a Socket.IO server.
// Message envelope on the wire: { "event": "...", "data": ... }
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


// Login page has no auth token yet (that's the point of this
// page), so no token is attached to the handshake here.
function buildSocketUrl() {

    const proto =
        window.location.protocol === "https:" ? "wss:" : "ws:";

    return `${proto}//${window.location.host}/api/socket`;
}


const socket = new WSClient(buildSocketUrl());


// ============================================================
// ELEMENTS
// ============================================================

const nameFieldWrap = document.getElementById("nameFieldWrap");
const nameField = document.getElementById("nameField");
const hwidFieldWrap = document.getElementById("hwidFieldWrap");
const hwidBox = document.getElementById("hwidBox");
const hwidText = document.getElementById("hwidText");
const passwordField = document.getElementById("passwordField");
const submitBtn = document.getElementById("submitBtn");
const msgBox = document.getElementById("msgBox");
const toggleMode = document.getElementById("toggleMode");
const formTitle = document.getElementById("formTitle");
const formSub = document.getElementById("formSub");
const statusDot = document.getElementById("statusDot");
const statusText = document.getElementById("statusText");
const blipDot = document.getElementById("blipDot");

let isRegisterMode = false;
let detectedHwid = null;

function refreshSubmitState() {
    if (isRegisterMode) {
        submitBtn.disabled = !detectedHwid || !nameField.value.trim() || !passwordField.value;
    } else {
        submitBtn.disabled = !passwordField.value;
    }
}

nameField.addEventListener("input", refreshSubmitState);
passwordField.addEventListener("input", refreshSubmitState);

statusDot.classList.add("waiting");

socket.on("PendingDevice", ({ hwid }) => {
    detectedHwid = hwid;

    hwidBox.classList.add("found");
    hwidText.innerHTML = `تم اكتشاف الجهاز: <span class="hwid-code">${hwid}</span>`;

    statusDot.classList.remove("waiting");
    statusDot.classList.add("found");
    statusText.textContent = "الجهاز جاهز للربط";

    blipDot.setAttribute("cx", 340);
    blipDot.setAttribute("cy", 190);
    blipDot.setAttribute("r", 6);

    refreshSubmitState();
});

toggleMode.addEventListener("click", () => {
    isRegisterMode = !isRegisterMode;

    nameFieldWrap.style.display = isRegisterMode ? "block" : "none";
    hwidFieldWrap.style.display = isRegisterMode ? "block" : "none";

    formTitle.textContent = isRegisterMode ? "إنشاء حساب الأهل" : "تسجيل الدخول";
    formSub.textContent = isRegisterMode
        ? "أول مرة؟ اربط حسابك بجهاز ابنك"
        : "ادخل ببيانات حساب الأهل بتاعك";
    submitBtn.textContent = isRegisterMode ? "إنشاء الحساب" : "دخول";

    toggleMode.innerHTML = isRegisterMode
        ? 'عندك حساب بالفعل؟ <span>سجل دخول</span>'
        : 'مفيش حساب لسه؟ <span>اعمل حساب الأهل</span>';

    msgBox.textContent = "";
    msgBox.className = "msg";
    refreshSubmitState();
});

submitBtn.addEventListener("click", async () => {
    msgBox.textContent = "";
    msgBox.className = "msg";

    const password = passwordField.value;
    const url = "https://ark-falcons.koyeb.app";

    const endpoint = isRegisterMode ? url + "/auth/register" : url + "/auth/login";
    const body = isRegisterMode
        ? { name: nameField.value.trim(), password, hwid: detectedHwid }
        : { hwid: detectedHwid, password };

    if (isRegisterMode && !detectedHwid) {
        msgBox.textContent = "استنى ظهور كود الجهاز الأول";
        msgBox.classList.add("error");
        return;
    }

    submitBtn.disabled = true;

    try {
        const res = await fetch(endpoint, {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify(body),
        });

        const data = await res.json();

        if (!res.ok) {
            msgBox.textContent = data.message || "حصل خطأ";
            msgBox.classList.add("error");
            submitBtn.disabled = false;
            return;
        }

        localStorage.setItem("token", data.token);
        msgBox.textContent = "تم بنجاح، جاري التحويل...";
        msgBox.classList.add("success");

        setTimeout(() => {
            window.location.href = "/";
        }, 800);

    } catch (err) {
        msgBox.textContent = "تعذر الاتصال بالسيرفر";
        msgBox.classList.add("error");
        submitBtn.disabled = false;
    }
});

socket.emit("DeviceHandshake", {});