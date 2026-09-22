document.addEventListener("DOMContentLoaded", () => {
    const pinInput = document.getElementById("pin-input");
    const errorMsg = document.getElementById("error-msg");
    const pinSection = document.getElementById("pin-section");
    const contentSection = document.getElementById("content-section");
    const contentCard = document.getElementById("content-card");
    const resetBtn = document.getElementById("reset-btn");
    const fetchBtn = document.getElementById("fetch-btn");

    // Auto-fetch if PIN is present in the URL path (e.g., wisp.local/1234)
    const pathPin = window.location.pathname.replace("/", "").trim();
    if (pathPin.length === 4 && /^\d+$/.test(pathPin)) {
        pinInput.value = pathPin;
        fetchPayload(pathPin);
    }

    // Enforce 4-digit numeric input
    pinInput.addEventListener("input", (e) => {
        e.target.value = e.target.value.replace(/[^0-9]/g, '');
    });

    fetchBtn.addEventListener("click", () => {
        const pin = pinInput.value.trim();
        if (pin.length === 4) {
            fetchPayload(pin);
        } else {
            showError("KEY REQUIRES 4 DIGITS");
        }
    });

    resetBtn.addEventListener("click", () => {
        contentSection.classList.add("hidden");
        pinSection.classList.remove("hidden");
        pinInput.value = "";
        errorMsg.classList.add("hidden");
        window.history.pushState({}, "", "/");
        pinInput.focus();
    });

    async function fetchPayload(pin) {
        errorMsg.classList.add("hidden");

        try {
            const response = await fetch(`/api/share/${pin}`);
            if (!response.ok) throw new Error("KEY INVALID OR EXPIRED");

            const data = await response.json();
            renderPayload(pin, data);
        } catch (err) {
            showError(err.message || "EXTRACTION FAILED");
        }
    }

    function renderPayload(pin, data) {
        pinSection.classList.add("hidden");
        contentSection.classList.remove("hidden");
        contentCard.innerHTML = "";

        if (data.type === "text") {
            const textDisplay = document.createElement("pre");
            textDisplay.className = "note-text";
            textDisplay.innerText = data.content;
            contentCard.appendChild(textDisplay);
        } else if (data.type === "files") {
            const fileList = document.createElement("ul");
            fileList.className = "file-list";

            data.files.forEach(file => {
                const li = document.createElement("li");
                li.innerHTML = `
                    <span class="file-name">${file.name}</span>
                    <a href="/api/download/${pin}/${file.id}" class="download-link" download>GET ↵</a>
                `;
                fileList.appendChild(li);
            });

            contentCard.appendChild(fileList);
        }
    }

    function showError(msg) {
        errorMsg.innerText = `[!] ${msg}`;
        errorMsg.classList.remove("hidden");
    }
});