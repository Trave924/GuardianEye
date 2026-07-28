const socket = io();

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

    const endpoint = isRegisterMode ? "/auth/register" : "/auth/login";
    const body = isRegisterMode
        ? { name: nameField.value.trim(), password, hwid: detectedHwid }
        : { password };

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