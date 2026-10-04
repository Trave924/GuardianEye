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


// Apps
const appsEmpty = document.getElementById("appsEmpty");
const appsTableBody = document.getElementById("appsTableBody");

const selectAllApps = document.getElementById("selectAllApps");

const selectedAppsAction =
    document.getElementById("selectedAppsAction");

const allAppsAction =
    document.getElementById("allAppsAction");

const applySelectedBtn =
    document.getElementById("applySelectedBtn");

const applyAllBtn =
    document.getElementById("applyAllBtn");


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


// Service
const stopServiceBtn =
    document.getElementById("stopServiceBtn");


video.muted = true;


let parentHwid = null;


// ============================================================
// SOCKET
// ============================================================

const socket = io();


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

function renderAppsUsage(times) {

    times = Array.isArray(times)
        ? times.filter(
            (t) => t && t.name
        )
        : [];


    if (times.length === 0) {

        appsEmpty.style.display = "";
        appsTableBody.innerHTML = "";

        return;
    }


    appsEmpty.style.display = "none";


    appsTableBody.innerHTML =
        times.map((app, index) => {

            const name =
                escapeHtml(app.name);

            return `
                <tr>

                    <td class="check-col">
                        <input
                            type="checkbox"
                            class="app-checkbox"
                            data-index="${index}"
                            data-name="${name}"
                        >
                    </td>

                    <td class="app-name"
                        title="${name}">
                        ${name}
                    </td>

                    <td class="mono">
                        ${formatDuration(app.time)}
                    </td>

                    <td>

                        <select
                            class="app-action"
                            data-name="${name}"
                        >
                            <option value="nothing">
                                Nothing
                            </option>

                            <option value="freeze">
                                Freeze
                            </option>

                            <option value="terminate">
                                Terminate
                            </option>
                        </select>

                    </td>

                </tr>
            `;

        }).join("");
}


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

            const hour =
                String(
                    Number(time.hour) || 0
                ).padStart(2, "0");

            const minutes =
                String(
                    Number(time.minutes) || 0
                ).padStart(2, "0");


            return `
                <tr>

                    <td>
                        ${name}
                    </td>

                    <td class="mono">
                        ${hour}:${minutes}
                    </td>

                    <td>

                        <span class="time-status">
                            مفعّل
                        </span>

                    </td>

                </tr>
            `;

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
// SELECTED APPS ACTION
// ============================================================

applySelectedBtn.addEventListener(
    "click",
    () => {

        const action =
            selectedAppsAction.value;


        if (action === "nothing") {
            return;
        }


        const selected =
            [
                ...document.querySelectorAll(
                    ".app-checkbox:checked"
                )
            ];


        if (selected.length === 0) {

            alert("اختار تطبيق واحد على الأقل.");

            return;
        }


        const apps =
            selected.map(
                (checkbox) =>
                    checkbox.dataset.name
            );


        // ====================================================
        // TODO:
        // ابعت الأمر للـbackend هنا.
        //
        // Example:
        //
        // socket.emit(
        //     "apps-action",
        //     {
        //         hwid: parentHwid,
        //         action,
        //         apps
        //     }
        // );
        // ====================================================

        socket.emit(
            "apps-action",
            {
                hwid: parentHwid,
                action,
                apps
            }
        );
    }
);


// ============================================================
// ALL APPS ACTION
// ============================================================

applyAllBtn.addEventListener(
    "click",
    () => {

        const action =
            allAppsAction.value;


        if (action === "nothing") {
            return;
        }


        // ====================================================
        // TODO:
        // ابعت الأمر للـbackend.
        //
        // Example:
        //
        // socket.emit(
        //     "apps-action-all",
        //     {
        //         hwid: parentHwid,
        //         action
        //     }
        // );
        // ====================================================

        socket.emit(
            "apps-action-all",
            {
                hwid: parentHwid,
                action
            }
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


        // ====================================================
        // TODO:
        // ابعت أمر التطبيق الواحد للـbackend.
        //
        // Example:
        //
        // socket.emit(
        //     "app-action",
        //     {
        //         hwid: parentHwid,
        //         app: appName,
        //         action
        //     }
        // );
        // ====================================================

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

        const name =
            timeName.value.trim();

        const hour =
            Number(timeHour.value);

        const minutes =
            Number(timeMinutes.value);


        if (!name) {

            alert("اكتب اسم للوقت.");

            return;
        }


        if (
            !Number.isInteger(hour) ||
            hour < 0 ||
            hour > 23
        ) {

            alert(
                "الساعة لازم تكون من 0 إلى 23."
            );

            return;
        }


        if (
            !Number.isInteger(minutes) ||
            minutes < 0 ||
            minutes > 59
        ) {

            alert(
                "الدقائق لازم تكون من 0 إلى 59."
            );

            return;
        }


        // ====================================================
        // TODO:
        // ابعت الوقت الجديد للـbackend.
        //
        // Example:
        //
        // socket.emit(
        //     "add-time",
        //     {
        //         hwid: parentHwid,
        //         name,
        //         hour,
        //         minutes
        //     }
        // );
        // ====================================================

        socket.emit(
            "add-time",
            {
                hwid: parentHwid,
                name,
                hour,
                minutes
            }
        );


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


        // ====================================================
        // TODO:
        // ابعت أمر إيقاف الخدمة للـbackend.
        //
        // Example:
        //
        // socket.emit(
        //     "stop-service",
        //     {
        //         hwid: parentHwid
        //     }
        // );
        // ====================================================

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

async function loadSession() {

    try {

        const res =
            await fetch(
                "/auth/me",
                {
                    headers: {
                        Authorization:
                            `Bearer ${token}`,
                    },
                }
            );


        if (!res.ok) {

            localStorage.removeItem("token");

            window.location.href =
                "./login.html";

            return;
        }


        const data =
            await res.json();


        parentName.textContent =
            data.parent.name;

        deviceHwid.textContent =
            data.parent.hwid;

        deviceLinkedAt.textContent =
            new Date(
                data.parent.createdAt
            ).toLocaleDateString("ar-EG");


        parentHwid =
            data.parent.hwid;


        loadingVeil.style.display =
            "none";


        socket.emit(
            "get-device-data",
            parentHwid
        );

    } catch (err) {

        loadingVeil.textContent =
            "تعذر الاتصال بالسيرفر";

        console.error(err);
    }
}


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

socket.on(
    "apps-usage",
    (data) => {

        if (
            data &&
            data.hwid &&
            parentHwid &&
            data.hwid !== parentHwid
        ) {
            return;
        }


        renderAppsUsage(
            data && data.times
        );
    }
);


// ============================================================
// NETWORK DATA
// ============================================================

socket.on(
    "tcp-usage",
    (data) => {

        if (
            data &&
            data.hwid &&
            parentHwid &&
            data.hwid !== parentHwid
        ) {
            return;
        }


        renderTcpUsage(
            data && data.sessions
        );
    }
);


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
            data && data.timesList
        );
    }
);


// ============================================================
// TODO:
// لما الـbackend ينفذ commands، ممكن تضيف responses:
//
// socket.on("apps-action-result", ...)
// socket.on("add-time-result", ...)
// socket.on("stop-service-result", ...)
//
// عشان تعرض success/error للمستخدم.
// ============================================================


// Existing video fallback
video.src = "/output.mp4";


loadSession();
