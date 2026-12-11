const STORAGE_KEY = "urgencesos_state_v1";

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

function normText(str) {
    return (str || "")
        .toLowerCase()
        .normalize("NFKD")
        .replace(/[\u0300-\u036f]/g, "")
        .trim();
}

function prioLabel(p) {
    return { 1: "Critique (P1)", 2: "Urgent (P2)", 3: "Standard (P3)" }[p] || "Standard (P3)";
}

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

function recomputeState(state) {
    state.boxes = Array.isArray(state.boxes) ? state.boxes : [];
    state.attente = Array.isArray(state.attente) ? state.attente : [];
    state.traites = Array.isArray(state.traites) ? state.traites : [];
    state.patients = Array.isArray(state.patients) ? state.patients : [];

    state.attente.sort((a, b) => a.priorite - b.priorite || a.id_dossier - b.id_dossier);
    state.attente.forEach((d, idx) => {
        d.rang = idx + 1;
    });

    const p1 = state.attente.filter((d) => d.priorite === 1).length;
    const p2 = state.attente.filter((d) => d.priorite === 2).length;
    const p3 = state.attente.filter((d) => d.priorite === 3).length;
    const enConsult = state.boxes.filter((b) => b.occupe && b.dossier).length;
    const traitesP1 = state.traites.filter((d) => d.priorite === 1).length;
    const traitesP2 = state.traites.filter((d) => d.priorite === 2).length;
    const traitesP3 = state.traites.filter((d) => d.priorite === 3).length;

    const activeIds = new Set([
        ...state.attente.map((d) => d.id_patient),
        ...state.boxes.filter((b) => b.occupe && b.dossier).map((b) => b.dossier.id_patient),
    ]);
    state.patients.forEach((p) => {
        p.actif = activeIds.has(p.id_patient);
    });

    state.stats = {
        attente: state.attente.length,
        p1,
        p2,
        p3,
        en_consultation: enConsult,
        traites: state.traites.length,
        traites_p1: traitesP1,
        traites_p2: traitesP2,
        traites_p3: traitesP3,
        total: state.attente.length + enConsult + state.traites.length,
    };
}

function persistState() {
    recomputeState(currentState);
    try {
        localStorage.setItem(STORAGE_KEY, JSON.stringify(currentState));
    } catch (_) {
        // Ignore storage restrictions
    }
}

async function fetchSeedState() {
    const res = await fetch("./state.json", { cache: "no-store" });
    if (!res.ok) {
        throw new Error("Impossible de charger ./state.json");
    }
    return res.json();
}

async function loadState(forceSeed = false) {
    try {
        if (!currentState || forceSeed) {
            if (!forceSeed) {
                const saved = localStorage.getItem(STORAGE_KEY);
                if (saved) {
                    currentState = JSON.parse(saved);
                }
            }
            if (!currentState || forceSeed) {
                currentState = await fetchSeedState();
                if (forceSeed) {
                    localStorage.removeItem(STORAGE_KEY);
                }
            }
        }
        recomputeState(currentState);
        document.getElementById("last-sync").textContent = new Date().toLocaleTimeString("fr-FR");
        renderState(currentState);
    } catch (err) {
        showToast(err.message || "Erreur de chargement de l'état.", false);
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
    show("section-kpis", view === "overview");
    show("section-boxes", view === "overview");
    show("section-queue", view === "overview" || view === "queue");
    show("section-archives", view === "archives");
    show("section-patients", view === "patients");
}

function renderState(state) {
    const { stats, boxes, attente, traites, patients } = state;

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

    document.getElementById("nav-count-queue").textContent = attente.length;
    document.getElementById("nav-count-abr").textContent = traites.length;
    document.getElementById("nav-count-patients").textContent = patients.length;
    document.getElementById("abr-summary").textContent = `${traites.length} dossier(s)`;

    document.getElementById("btn-call-next").disabled = attente.length === 0 || libres === 0;

    document.getElementById("boxes-grid").innerHTML = boxes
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
    const query = normText(document.getElementById("search-queue-input").value);
    const filtered = currentState.attente.filter((d) => {
        if (queuePrioFilter !== "all" && String(d.priorite) !== queuePrioFilter) return false;
        if (!query) return true;
        return (
            String(d.id_dossier).includes(query) ||
            String(d.id_patient).includes(query) ||
            normText(d.nom).includes(query) ||
            normText(d.prenom).includes(query) ||
            normText(d.motif).includes(query)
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
    const query = normText(document.getElementById("search-patient-input").value);
    const filtered = currentState.patients.filter((p) => {
        if (!query) return true;
        return (
            String(p.id_patient).includes(query) ||
            normText(p.nom).includes(query) ||
            normText(p.prenom).includes(query)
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

function runAppelerProchain() {
    if (!currentState.attente.length) {
        return { ok: false, message: "La file d'attente est vide." };
    }
    const box = currentState.boxes.find((b) => !b.occupe);
    if (!box) {
        return { ok: false, message: "Aucun box disponible." };
    }
    const next = currentState.attente.shift();
    box.occupe = true;
    box.dossier = { ...next };
    persistState();
    return {
        ok: true,
        message: `Dossier #${next.id_dossier} (${next.prenom} ${next.nom}) affecté au Box ${box.num_box}.`,
    };
}

function runLibererBox(numBox) {
    const box = currentState.boxes.find((b) => b.num_box === numBox);
    if (!box || !box.occupe || !box.dossier) {
        return { ok: false, message: `Box ${numBox} déjà libre ou inexistant.` };
    }
    const done = box.dossier;
    currentState.traites.unshift(done);
    box.occupe = false;
    box.dossier = null;
    persistState();
    return { ok: true, message: `Box ${numBox} libéré · Dossier #${done.id_dossier} archivé.` };
}

function runReclasser(idDossier, priorite) {
    const item = currentState.attente.find((d) => d.id_dossier === idDossier);
    if (!item) {
        return { ok: false, message: `Dossier #${idDossier} introuvable en file d'attente.` };
    }
    item.priorite = priorite;
    persistState();
    return { ok: true, message: `Dossier #${idDossier} reclassé en P${priorite}.` };
}

async function appelerProchain() {
    const res = runAppelerProchain();
    showToast(res.message, res.ok);
    if (res.ok) await loadState();
}

async function libererBox(numBox) {
    const res = runLibererBox(numBox);
    showToast(res.message, res.ok);
    if (res.ok) await loadState();
}

async function reclasser(idDossier, priorite) {
    const res = runReclasser(idDossier, priorite);
    showToast(res.message, res.ok);
    if (res.ok) await loadState();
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

function exportJsonSnapshot() {
    persistState();
    const blob = new Blob([JSON.stringify(currentState, null, 2)], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = "urgences-state.json";
    a.click();
    URL.revokeObjectURL(url);
}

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
    await loadState(true);
    showToast("État réinitialisé depuis state.json.", true);
});
document.getElementById("btn-call-next").addEventListener("click", appelerProchain);
document.getElementById("btn-save").addEventListener("click", () => {
    exportJsonSnapshot();
    showToast("Sauvegarde locale mise à jour et exportée en JSON.", true);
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
    const idDossier = parseInt(document.getElementById("f-id-dossier").value, 10);
    const idPatient = parseInt(document.getElementById("f-id-patient").value, 10);
    const priorite = parseInt(document.getElementById("f-priorite").value, 10);
    const motif = document.getElementById("f-motif").value.trim();

    if (currentState.attente.some((d) => d.id_dossier === idDossier)) {
        showToast(`Le dossier #${idDossier} existe déjà en attente.`, false);
        return;
    }

    let patient = currentState.patients.find((p) => p.id_patient === idPatient);
    if (!patient) {
        patient = {
            id_patient: idPatient,
            prenom: document.getElementById("f-prenom").value.trim() || "Patient",
            nom: document.getElementById("f-nom").value.trim() || `#${idPatient}`,
            age: parseInt(document.getElementById("f-age").value, 10) || 0,
            actif: true,
        };
        currentState.patients.push(patient);
    }

    currentState.attente.push({
        rang: currentState.attente.length + 1,
        id_dossier: idDossier,
        id_patient: patient.id_patient,
        prenom: patient.prenom,
        nom: patient.nom,
        age: patient.age,
        motif,
        priorite,
    });

    persistState();
    showToast(`Dossier #${idDossier} ajouté à la file d'attente.`, true);
    closeModal();
    await loadState();
});

window.libererBox = libererBox;
window.reclasser = reclasser;
window.admitExistingPatient = admitExistingPatient;

// Assistant UrgencesOS (client-side)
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
                "Bonjour ! Assistant UrgencesOS (démo Vercel).\n" +
                "Commandes : « bilan », « prochain », « box », « dossier 1001 », « appeler suivant », « liberer box 1 », « reclasser 1004 en P1 ».",
                "bot"
            );
        }
        document.getElementById("chat-input").focus();
    }
}

function handleChatCommand(message) {
    const q = normText(message);
    if (!q) return { reply: "Posez une question ou tapez « aide ».", refresh: false };

    if (["bonjour", "salut", "hello", "hi", "coucou"].some((w) => q.includes(w))) {
        return {
            reply: "Bonjour ! Essayez : « bilan », « prochain », « box », « dossier 1001 » ou « appeler suivant ».",
            refresh: false,
        };
    }

    const mLiberer = q.match(/liberer(?:\s+le)?\s+box\s*(\d+)/);
    if (mLiberer) {
        const res = runLibererBox(parseInt(mLiberer[1], 10));
        return { reply: res.message, refresh: res.ok };
    }

    if (q.includes("appeler") || q.includes("suivant")) {
        const res = runAppelerProchain();
        return { reply: res.message, refresh: res.ok };
    }

    const mReclasser = q.match(/reclasser(?:\s+dossier)?\s*#?(\d+).*?\bp?([123])\b/);
    if (mReclasser) {
        const res = runReclasser(parseInt(mReclasser[1], 10), parseInt(mReclasser[2], 10));
        return { reply: res.message, refresh: res.ok };
    }

    const mDossier = q.match(/dossier\s*#?(\d+)/) || q.match(/^#?(\d{4,6})$/);
    if (mDossier) {
        const idD = parseInt(mDossier[1], 10);
        const inQ = currentState.attente.find((d) => d.id_dossier === idD);
        if (inQ) {
            return {
                reply: `Dossier #${idD} : En attente (#${inQ.rang}) — ${inQ.prenom} ${inQ.nom} (${prioLabel(inQ.priorite)}, ${inQ.motif})`,
                refresh: false,
            };
        }
        const inB = currentState.boxes.find((b) => b.occupe && b.dossier && b.dossier.id_dossier === idD);
        if (inB) {
            const d = inB.dossier;
            return {
                reply: `Dossier #${idD} : Box ${inB.num_box} — ${d.prenom} ${d.nom} (${prioLabel(d.priorite)}, ${d.motif})`,
                refresh: false,
            };
        }
        const inA = currentState.traites.find((d) => d.id_dossier === idD);
        if (inA) {
            return {
                reply: `Dossier #${idD} : Archivé — ${inA.prenom} ${inA.nom} (${prioLabel(inA.priorite)}, ${inA.motif})`,
                refresh: false,
            };
        }
        return { reply: `Aucun dossier #${idD} trouvé.`, refresh: false };
    }

    if (q.includes("prochain") || q.includes("prioritaire")) {
        if (!currentState.attente.length) return { reply: "Aucun patient en attente.", refresh: false };
        const d = currentState.attente[0];
        return {
            reply: `Prochain : Dossier #${d.id_dossier} — ${d.prenom} ${d.nom} (${prioLabel(d.priorite)}, ${d.motif})`,
            refresh: false,
        };
    }

    if (q.includes("box")) {
        const lines = currentState.boxes.map((b) =>
            b.occupe && b.dossier
                ? `• Box ${b.num_box} : OCCUPÉ (#${b.dossier.id_dossier} ${b.dossier.prenom} ${b.dossier.nom})`
                : `• Box ${b.num_box} : LIBRE`
        );
        return { reply: "État des box :\n" + lines.join("\n"), refresh: false };
    }

    const s = currentState.stats;
    return {
        reply: `Bilan : ${s.attente} en attente (P1: ${s.p1}, P2: ${s.p2}, P3: ${s.p3}) · Box: ${s.en_consultation}/${currentState.boxes.length} · Traités: ${s.traites} · Patients: ${currentState.patients.length}.`,
        refresh: false,
    };
}

async function sendChatMessage(text) {
    const clean = (text || "").trim();
    if (!clean) return;
    appendChatMessage(clean, "user");
    const data = handleChatCommand(clean);
    appendChatMessage(data.reply, "bot");
    if (data.refresh) {
        await loadState();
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