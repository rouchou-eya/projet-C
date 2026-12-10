let currentState = null;
let activeView = "overview";
let queuePrioFilter = "all";

const VIEW_META = {
    overview: {
        title: "Vue d'ensemble du service",
        subtitle: "Supervision temps réel · File de priorité, box de consultation & archivage ABR",
    },
    queue: {
        title: "Admissions & File de priorité",
        subtitle: "Gestion des patients en attente et reclassement dynamique des urgences",
    },
    archives: {
        title: "Suivi & Archives ABR",
        subtitle: "Localisation d'un dossier par ID et consultation de l'arbre binaire de recherche",
    },
    patients: {
        title: "Répertoire des patients",
        subtitle: "Consultation des patients enregistrés et admission rapide",
    },
};

function esc(str) {
    const div = document.createElement("div");
    div.textContent = str == null ? "" : String(str);
    return div.innerHTML;
}

function initials(prenom, nom) {
    const a = (prenom || "").trim().charAt(0).toUpperCase();
    const b = (nom || "").trim().charAt(0).toUpperCase();
    return (a + b) || "PT";
}

function prioBadge(prio) {
    if (prio === 1) return '<span class="badge badge-p1">Critique (P1)</span>';
    if (prio === 2) return '<span class="badge badge-p2">Urgent (P2)</span>';
    return '<span class="badge badge-p3">Standard (P3)</span>';
}

function updateClock() {
    const now = new Date();
    document.getElementById("live-clock").textContent = now.toLocaleTimeString("fr-FR");
}

function showToast(message, isOk = true) {
    const container = document.getElementById("toast-container");
    const toast = document.createElement("div");
    toast.className = `toast ${isOk ? "ok" : "err"}`;
    toast.textContent = message;
    container.appendChild(toast);
    setTimeout(() => toast.remove(), 3500);
}

async function apiRequest(url, options = {}) {
    const res = await fetch(url, {
        headers: { "Content-Type": "application/json" },
        ...options,
    });
    const data = await res.json();
    if (!res.ok || data.ok === false) {
        throw new Error(data.message || "Erreur serveur");
    }
    return data;
}

async function loadState() {
    try {
        const state = await fetch("/api/state").then((r) => r.json());
        currentState = state;
        document.getElementById("last-sync").textContent = new Date().toLocaleTimeString("fr-FR");
        renderState(state);
    } catch (err) {
        showToast("Impossible de charger l'état depuis le moteur C.", false);
    }
}

function switchView(view) {
    activeView = view;
    document.querySelectorAll(".nav-item").forEach((btn) => {
        btn.classList.toggle("active", btn.dataset.view === view);
    });

    const meta = VIEW_META[view] || VIEW_META.overview;
    document.getElementById("page-title").textContent = meta.title;
    document.getElementById("page-subtitle").textContent = meta.subtitle;

    const show = (id, visible) => document.getElementById(id).classList.toggle("hidden", !visible);
    if (view === "overview") {
        show("section-kpis", true);
        show("section-boxes", true);
        show("section-queue", true);
        show("section-archives", false);
        show("section-patients", false);
    } else if (view === "queue") {
        show("section-kpis", false);
        show("section-boxes", false);
        show("section-queue", true);
        show("section-archives", false);
        show("section-patients", false);
    } else if (view === "archives") {
        show("section-kpis", false);
        show("section-boxes", false);
        show("section-queue", false);
        show("section-archives", true);
        show("section-patients", false);
    } else if (view === "patients") {
        show("section-kpis", false);
        show("section-boxes", false);
        show("section-queue", false);
        show("section-archives", false);
        show("section-patients", true);
    }
}

function renderState(state) {
    const { stats, boxes, attente, traites, patients } = state;

    // KPIs & proportions
    document.getElementById("kpi-attente").textContent = stats.attente;
    document.getElementById("kpi-p1").textContent = stats.p1;
    document.getElementById("kpi-p2").textContent = stats.p2;
    document.getElementById("kpi-p3").textContent = stats.p3;

    const totalWait = stats.attente || 1;
    document.getElementById("bar-p1").style.width = `${(stats.p1 / totalWait) * 100}%`;
    document.getElementById("bar-p2").style.width = `${(stats.p2 / totalWait) * 100}%`;
    document.getElementById("bar-p3").style.width = `${(stats.p3 / totalWait) * 100}%`;

    const libres = boxes.length - stats.en_consultation;
    document.getElementById("kpi-box").textContent = `${stats.en_consultation} / ${boxes.length}`;
    document.getElementById("kpi-box-sub").textContent =
        libres > 0 ? `${libres} box disponible(s)` : "Tous les box sont occupés";

    document.getElementById("kpi-traites").textContent = stats.traites;
    document.getElementById("kpi-traites-sub").textContent =
        `P1 : ${stats.traites_p1} · P2 : ${stats.traites_p2} · P3 : ${stats.traites_p3}`;

    document.getElementById("kpi-patients").textContent = patients.length;
    document.getElementById("kpi-total").textContent = stats.total;

    // Sidebar badges
    document.getElementById("nav-count-queue").textContent = attente.length;
    document.getElementById("nav-count-abr").textContent = traites.length;
    document.getElementById("nav-count-patients").textContent = patients.length;
    document.getElementById("abr-summary").textContent = `${traites.length} dossier(s)`;

    // Call next button state
    const callBtn = document.getElementById("btn-call-next");
    callBtn.disabled = attente.length === 0 || libres === 0;

    // Boxes
    const boxesGrid = document.getElementById("boxes-grid");
    boxesGrid.innerHTML = boxes
        .map((b) => {
            if (b.occupe && b.dossier) {
                const d = b.dossier;
                return `
                    <div class="box-card occupe">
                        <div class="box-top">
                            <span class="box-title">Box ${b.num_box}</span>
                            <span class="badge badge-danger">OCCUPÉ · #${d.id_dossier}</span>
                        </div>
                        <div class="box-patient">
                            <div class="avatar">${esc(initials(d.prenom, d.nom))}</div>
                            <div class="box-meta">
                                <strong>${esc(d.prenom)} ${esc(d.nom)}</strong>
                                <span class="muted">Patient #${d.id_patient} · ${d.age} ans · ${prioBadge(d.priorite)}</span>
                            </div>
                        </div>
                        <div class="box-motif"><strong>Motif :</strong> ${esc(d.motif)}</div>
                        <button class="btn btn-danger-outline btn-sm" onclick="libererBox(${b.num_box})">
                            Terminer &amp; archiver le dossier
                        </button>
                    </div>
                `;
            }
            return `
                <div class="box-card libre">
                    <div class="box-top">
                        <span class="box-title">Box ${b.num_box}</span>
                        <span class="badge badge-ok">LIBRE</span>
                    </div>
                    <div class="muted">Salle prête pour accueillir le prochain patient.</div>
                </div>
            `;
        })
        .join("");

    renderQueueTable();
    renderAbrTable();
    renderPatientsTable();
}

function renderQueueTable() {
    if (!currentState) return;
    const query = document.getElementById("search-queue-input").value.trim().toLowerCase();
    const filtered = currentState.attente.filter((d) => {
        if (queuePrioFilter !== "all" && String(d.priorite) !== queuePrioFilter) return false;
        if (!query) return true;
        return (
            String(d.id_dossier).includes(query) ||
            String(d.id_patient).includes(query) ||
            d.nom.toLowerCase().includes(query) ||
            d.prenom.toLowerCase().includes(query) ||
            d.motif.toLowerCase().includes(query)
        );
    });

    const queueBody = document.getElementById("queue-body");
    if (filtered.length === 0) {
        queueBody.innerHTML = '<tr><td colspan="6" class="empty-cell">Aucun dossier en attente pour ce filtre.</td></tr>';
        return;
    }

    queueBody.innerHTML = filtered
        .map(
            (d) => `
            <tr>
                <td><strong class="mono">#${d.rang}</strong></td>
                <td><strong class="mono">#${d.id_dossier}</strong></td>
                <td>
                    <div class="patient-cell">
                        <div class="avatar avatar-sm">${esc(initials(d.prenom, d.nom))}</div>
                        <div>
                            <div><strong>${esc(d.prenom)} ${esc(d.nom)}</strong></div>
                            <div class="muted mono">ID ${d.id_patient} · ${d.age} ans</div>
                        </div>
                    </div>
                </td>
                <td>${esc(d.motif)}</td>
                <td>${prioBadge(d.priorite)}</td>
                <td class="text-right">
                    <div class="prio-actions">
                        <button class="btn btn-outline btn-sm ${d.priorite === 1 ? "current" : ""}" onclick="reclasser(${d.id_dossier}, 1)" ${d.priorite === 1 ? "disabled" : ""}>P1</button>
                        <button class="btn btn-outline btn-sm ${d.priorite === 2 ? "current" : ""}" onclick="reclasser(${d.id_dossier}, 2)" ${d.priorite === 2 ? "disabled" : ""}>P2</button>
                        <button class="btn btn-outline btn-sm ${d.priorite === 3 ? "current" : ""}" onclick="reclasser(${d.id_dossier}, 3)" ${d.priorite === 3 ? "disabled" : ""}>P3</button>
                    </div>
                </td>
            </tr>
        `
        )
        .join("");
}

function renderAbrTable() {
    if (!currentState) return;
    const abrBody = document.getElementById("abr-body");
    if (currentState.traites.length === 0) {
        abrBody.innerHTML = '<tr><td colspan="5" class="empty-cell">Aucun dossier archivé pour le moment.</td></tr>';
        return;
    }

    abrBody.innerHTML = currentState.traites
        .map(
            (d) => `
            <tr>
                <td><strong class="mono">#${d.id_dossier}</strong></td>
                <td>${esc(d.prenom)} ${esc(d.nom)} <span class="muted mono">(ID ${d.id_patient})</span></td>
                <td>${prioBadge(d.priorite)}</td>
                <td>${esc(d.motif)}</td>
                <td><span class="badge badge-info">Traité · Archivé</span></td>
            </tr>
        `
        )
        .join("");
}

function renderPatientsTable() {
    if (!currentState) return;
    const query = document.getElementById("search-patient-input").value.trim().toLowerCase();
    const filtered = currentState.patients.filter((p) => {
        if (!query) return true;
        return (
            String(p.id_patient).includes(query) ||
            p.nom.toLowerCase().includes(query) ||
            p.prenom.toLowerCase().includes(query)
        );
    });

    const body = document.getElementById("patients-body");
    if (filtered.length === 0) {
        body.innerHTML = '<tr><td colspan="5" class="empty-cell">Aucun patient correspondant.</td></tr>';
        return;
    }

    body.innerHTML = filtered
        .map(
            (p) => `
            <tr>
                <td><strong class="mono">#${p.id_patient}</strong></td>
                <td>
                    <div class="patient-cell">
                        <div class="avatar avatar-sm">${esc(initials(p.prenom, p.nom))}</div>
                        <strong>${esc(p.prenom)} ${esc(p.nom)}</strong>
                    </div>
                </td>
                <td class="mono">${p.age} ans</td>
                <td>${
                    p.actif
                        ? '<span class="badge badge-warn">Dossier actif</span>'
                        : '<span class="badge badge-ok">Disponible</span>'
                }</td>
                <td class="text-right">
                    <button class="btn btn-outline btn-sm" onclick="admitExistingPatient(${p.id_patient})" ${p.actif ? "disabled" : ""}>
                        + Admettre
                    </button>
                </td>
            </tr>
        `
        )
        .join("");
}

async function appelerProchain() {
    try {
        const res = await apiRequest("/api/appeler", { method: "POST" });
        showToast(res.message, true);
        await loadState();
    } catch (err) {
        showToast(err.message, false);
    }
}

async function libererBox(numBox) {
    try {
        const res = await apiRequest(`/api/box/${numBox}/liberer`, { method: "POST" });
        showToast(res.message, true);
        await loadState();
    } catch (err) {
        showToast(err.message, false);
    }
}

async function reclasser(idDossier, priorite) {
    try {
        const res = await apiRequest("/api/reclasser", {
            method: "POST",
            body: JSON.stringify({ id_dossier: idDossier, priorite }),
        });
        showToast(res.message, true);
        await loadState();
    } catch (err) {
        showToast(err.message, false);
    }
}

function trackDossier() {
    if (!currentState) return;
    const id = parseInt(document.getElementById("track-dossier-input").value, 10);
    const box = document.getElementById("track-result");
    if (!id) {
        box.classList.add("hidden");
        return;
    }

    const inQueue = currentState.attente.find((d) => d.id_dossier === id);
    const inBox = currentState.boxes.find((b) => b.occupe && b.dossier && b.dossier.id_dossier === id);
    const inAbr = currentState.traites.find((d) => d.id_dossier === id);

    box.classList.remove("hidden");
    if (inQueue) {
        box.innerHTML = `<strong>Dossier #${id}</strong> — En file d'attente (rang <strong>#${inQueue.rang}</strong>) · ${esc(inQueue.prenom)} ${esc(inQueue.nom)} · ${prioBadge(inQueue.priorite)} · Motif : ${esc(inQueue.motif)}`;
    } else if (inBox) {
        const d = inBox.dossier;
        box.innerHTML = `<strong>Dossier #${id}</strong> — En consultation dans le <strong>Box ${inBox.num_box}</strong> · ${esc(d.prenom)} ${esc(d.nom)} · ${prioBadge(d.priorite)} · Motif : ${esc(d.motif)}`;
    } else if (inAbr) {
        box.innerHTML = `<strong>Dossier #${id}</strong> — <span class="badge badge-info">Traité &amp; archivé (ABR)</span> · ${esc(inAbr.prenom)} ${esc(inAbr.nom)} · ${prioBadge(inAbr.priorite)} · Motif : ${esc(inAbr.motif)}`;
    } else {
        box.innerHTML = `<strong>Dossier #${id}</strong> introuvable dans le système.`;
    }
}

function suggestNextIds(prefillPatientId = null) {
    if (!currentState) return;
    const allIds = [
        ...currentState.attente.map((d) => d.id_dossier),
        ...currentState.traites.map((d) => d.id_dossier),
        ...currentState.boxes.filter((b) => b.dossier).map((b) => b.dossier.id_dossier),
    ];
    const maxD = allIds.length ? Math.max(...allIds) : 1000;
    const pIds = currentState.patients.map((p) => p.id_patient);
    const maxP = pIds.length ? Math.max(...pIds) : 100;

    document.getElementById("f-id-dossier").value = maxD + 1;
    document.getElementById("f-id-patient").value = prefillPatientId || (maxP + 1);
    checkExistingPatient();
}

function checkExistingPatient() {
    if (!currentState) return;
    const pid = parseInt(document.getElementById("f-id-patient").value, 10);
    const found = currentState.patients.find((p) => p.id_patient === pid);
    const banner = document.getElementById("existing-patient-banner");
    const fields = document.getElementById("new-patient-fields");

    if (found) {
        banner.textContent = `Patient existant identifié : ${found.prenom} ${found.nom} (${found.age} ans).`;
        banner.classList.remove("hidden");
        fields.classList.add("hidden");
    } else {
        banner.classList.add("hidden");
        fields.classList.remove("hidden");
    }
}

function openModal(prefillPatientId = null) {
    document.getElementById("form-arrival").reset();
    suggestNextIds(prefillPatientId);
    document.getElementById("modal-arrival").classList.remove("hidden");
    document.getElementById("f-motif").focus();
}

function closeModal() {
    document.getElementById("modal-arrival").classList.add("hidden");
}

function admitExistingPatient(idPatient) {
    openModal(idPatient);
}

// Navigation & Events
document.querySelectorAll(".nav-item").forEach((btn) => {
    btn.addEventListener("click", () => switchView(btn.dataset.view));
});

document.querySelectorAll(".pill-btn").forEach((btn) => {
    btn.addEventListener("click", () => {
        document.querySelectorAll(".pill-btn").forEach((b) => b.classList.remove("active"));
        btn.classList.add("active");
        queuePrioFilter = btn.dataset.prio;
        renderQueueTable();
    });
});

document.getElementById("btn-refresh").addEventListener("click", async () => {
    await loadState();
    showToast("État actualisé depuis le moteur C.", true);
});
document.getElementById("btn-call-next").addEventListener("click", appelerProchain);
document.getElementById("btn-save").addEventListener("click", async () => {
    try {
        const res = await apiRequest("/api/sauvegarder", { method: "POST" });
        showToast(res.message, true);
    } catch (err) {
        showToast(err.message, false);
    }
});

document.getElementById("btn-new-arrival").addEventListener("click", () => openModal());
document.getElementById("btn-close-modal").addEventListener("click", closeModal);
document.getElementById("btn-cancel-modal").addEventListener("click", closeModal);
document.getElementById("f-id-patient").addEventListener("input", checkExistingPatient);
document.getElementById("search-queue-input").addEventListener("input", renderQueueTable);
document.getElementById("search-patient-input").addEventListener("input", renderPatientsTable);
document.getElementById("btn-track-dossier").addEventListener("click", trackDossier);
document.getElementById("track-dossier-input").addEventListener("keydown", (e) => {
    if (e.key === "Enter") trackDossier();
});
document.addEventListener("keydown", (e) => {
    if (e.key === "Escape") closeModal();
});

document.getElementById("form-arrival").addEventListener("submit", async (e) => {
    e.preventDefault();
    const payload = {
        id_dossier: parseInt(document.getElementById("f-id-dossier").value, 10),
        id_patient: parseInt(document.getElementById("f-id-patient").value, 10),
        nom: document.getElementById("f-nom").value,
        prenom: document.getElementById("f-prenom").value,
        age: document.getElementById("f-age").value || 0,
        motif: document.getElementById("f-motif").value,
        priorite: parseInt(document.getElementById("f-priorite").value, 10),
    };

    try {
        const res = await apiRequest("/api/arrivee", {
            method: "POST",
            body: JSON.stringify(payload),
        });
        showToast(res.message, true);
        closeModal();
        await loadState();
    } catch (err) {
        showToast(err.message, false);
    }
});

window.libererBox = libererBox;
window.reclasser = reclasser;
window.admitExistingPatient = admitExistingPatient;

// Chatbot UrgencesOS
let chatInitialized = false;

function appendChatMessage(text, sender = "bot") {
    const list = document.getElementById("chat-messages");
    const bubble = document.createElement("div");
    bubble.className = `chat-bubble ${sender}`;
    bubble.textContent = text;
    list.appendChild(bubble);
    list.scrollTop = list.scrollHeight;
}

function toggleChat(open) {
    const widget = document.getElementById("chat-widget");
    const fab = document.getElementById("chat-toggle");
    widget.classList.toggle("hidden", !open);
    fab.classList.toggle("hidden", open);
    if (open) {
        if (!chatInitialized) {
            chatInitialized = true;
            appendChatMessage(
                "Bonjour ! Je suis l'assistant UrgencesOS.\n" +
                "Demandez-moi le bilan, le prochain patient, un dossier (#1001) ou une action (ex : « appeler prochain patient »).",
                "bot"
            );
        }
        document.getElementById("chat-input").focus();
    }
}

async function sendChatMessage(text) {
    const clean = (text || "").trim();
    if (!clean) return;
    appendChatMessage(clean, "user");
    try {
        const res = await fetch("/api/chat", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({ message: clean }),
        });
        const data = await res.json();
        appendChatMessage(data.reply || "Aucune réponse.", "bot");
        if (data.refresh) {
            await loadState();
        }
    } catch (err) {
        appendChatMessage("Erreur de communication avec le serveur Flask.", "bot");
    }
}

document.getElementById("chat-toggle").addEventListener("click", () => toggleChat(true));
document.getElementById("chat-close").addEventListener("click", () => toggleChat(false));
document.getElementById("chat-form").addEventListener("submit", (e) => {
    e.preventDefault();
    const input = document.getElementById("chat-input");
    const val = input.value;
    input.value = "";
    sendChatMessage(val);
});
document.querySelectorAll(".chat-chip").forEach((chip) => {
    chip.addEventListener("click", () => sendChatMessage(chip.dataset.msg));
});

updateClock();
setInterval(updateClock, 1000);
loadState();
