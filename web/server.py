"""Serveur Flask reliant le frontend HTML/CSS/JS a la bibliotheque C (liburgences.so)."""

import ctypes
import json
import os
import re
import threading
import unicodedata
from pathlib import Path
from flask import Flask, jsonify, request, send_from_directory

WEB_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = WEB_DIR.parent
STATIC_DIR = WEB_DIR / "static"
LIB_PATH = WEB_DIR / ("liburgences.dll" if os.name == "nt" else "liburgences.so")

os.chdir(PROJECT_ROOT)

lib = ctypes.CDLL(str(LIB_PATH))
lib.bridge_init.restype = None
lib.bridge_free.argtypes = [ctypes.c_void_p]
lib.bridge_free.restype = None

lib.bridge_get_state.restype = ctypes.c_void_p

lib.bridge_enregistrer_arrivee.argtypes = [
    ctypes.c_int,
    ctypes.c_int,
    ctypes.c_char_p,
    ctypes.c_char_p,
    ctypes.c_int,
    ctypes.c_char_p,
    ctypes.c_int,
]
lib.bridge_enregistrer_arrivee.restype = ctypes.c_void_p

lib.bridge_appeler_prochain.restype = ctypes.c_void_p

lib.bridge_liberer_box.argtypes = [ctypes.c_int]
lib.bridge_liberer_box.restype = ctypes.c_void_p

lib.bridge_reclasser_priorite.argtypes = [ctypes.c_int, ctypes.c_int]
lib.bridge_reclasser_priorite.restype = ctypes.c_void_p

lib.bridge_sauvegarder.restype = ctypes.c_void_p

c_lock = threading.Lock()
lib.bridge_init()


def call_c_json(fn, *args):
    """Execute une fonction C retournant un char* JSON alloue et le libere."""
    with c_lock:
        ptr = fn(*args)
        if not ptr:
            return {"ok": False, "message": "Erreur memoire interne C."}
        try:
            raw = ctypes.cast(ptr, ctypes.c_char_p).value.decode("utf-8", errors="replace")
            return json.loads(raw)
        finally:
            lib.bridge_free(ptr)


app = Flask(__name__, static_folder=str(STATIC_DIR))


@app.route("/")
def index():
    return send_from_directory(STATIC_DIR, "index.html")


@app.route("/static/<path:filename>")
def static_files(filename):
    return send_from_directory(STATIC_DIR, filename)


@app.route("/api/state", methods=["GET"])
def api_state():
    return jsonify(call_c_json(lib.bridge_get_state))


@app.route("/api/arrivee", methods=["POST"])
def api_arrivee():
    data = request.get_json(silent=True) or {}
    try:
        id_dossier = int(data.get("id_dossier", 0))
        id_patient = int(data.get("id_patient", 0))
        priorite = int(data.get("priorite", 3))
        age = int(data.get("age", 0) or 0)
    except (TypeError, ValueError):
        return jsonify({"ok": False, "message": "Champs numeriques invalides."}), 400

    nom = str(data.get("nom", "")).strip().encode("utf-8")
    prenom = str(data.get("prenom", "")).strip().encode("utf-8")
    motif = str(data.get("motif", "")).strip().encode("utf-8")

    res = call_c_json(
        lib.bridge_enregistrer_arrivee,
        id_dossier,
        id_patient,
        nom,
        prenom,
        age,
        motif,
        priorite,
    )
    return jsonify(res), (200 if res.get("ok") else 400)


@app.route("/api/appeler", methods=["POST"])
def api_appeler():
    res = call_c_json(lib.bridge_appeler_prochain)
    return jsonify(res), (200 if res.get("ok") else 400)


@app.route("/api/box/<int:num_box>/liberer", methods=["POST"])
def api_liberer_box(num_box):
    res = call_c_json(lib.bridge_liberer_box, num_box)
    return jsonify(res), (200 if res.get("ok") else 400)


@app.route("/api/reclasser", methods=["POST"])
def api_reclasser():
    data = request.get_json(silent=True) or {}
    try:
        id_dossier = int(data.get("id_dossier", 0))
        priorite = int(data.get("priorite", 0))
    except (TypeError, ValueError):
        return jsonify({"ok": False, "message": "Valeurs invalides."}), 400

    res = call_c_json(lib.bridge_reclasser_priorite, id_dossier, priorite)
    return jsonify(res), (200 if res.get("ok") else 400)


@app.route("/api/sauvegarder", methods=["POST"])
def api_sauvegarder():
    res = call_c_json(lib.bridge_sauvegarder)
    return jsonify(res), (200 if res.get("ok") else 500)


def _norm(text: str) -> str:
    """Normalise un texte en minuscules sans accents pour la detection d'intention."""
    decomposed = unicodedata.normalize("NFKD", text.lower())
    return "".join(ch for ch in decomposed if not unicodedata.combining(ch)).strip()


def _prio_label(p: int) -> str:
    return {1: "Critique (P1)", 2: "Urgent (P2)", 3: "Standard (P3)"}.get(p, "Standard (P3)")


def _handle_chat(message: str):
    q = _norm(message)
    if not q:
        return {"ok": False, "reply": "Posez une question ou tapez 'aide'.", "refresh": False}

    # 1. Salutations / Aide
    if any(w in q for w in ("bonjour", "salut", "hello", "hi", "coucou")):
        return {
            "ok": True,
            "refresh": False,
            "reply": (
                "Bonjour ! Je suis l'assistant UrgencesOS connecté au moteur C.\n"
                "Je peux consulter le service en direct ou exécuter des actions :\n"
                "• « bilan » / « stats » — résumé complet\n"
                "• « prochain » — prochain patient à appeler\n"
                "• « box » — état des 3 box\n"
                "• « dossier 1001 » — suivre un dossier\n"
                "• « appeler suivant » / « liberer box 1 » / « reclasser 1004 en P1 »"
            ),
        }

    if q in ("aide", "help", "?") or "que peux-tu" in q or "commandes" in q:
        return {
            "ok": True,
            "refresh": False,
            "reply": (
                "Commandes disponibles :\n"
                "1. Bilan & file : « bilan », « attente », « critiques », « prochain »\n"
                "2. Recherche : « dossier 1001 », « patient 101 », « patient Sami »\n"
                "3. Actions : « appeler prochain », « liberer box 1 », « reclasser 1004 en P1 », « sauvegarder »"
            ),
        }

    # 2. Actions mutantes via la bibliotheque C
    m_liberer = re.search(r"liberer(?:\s+le)?\s+box\s*(\d+)", q)
    if m_liberer:
        num = int(m_liberer.group(1))
        res = call_c_json(lib.bridge_liberer_box, num)
        return {"ok": True, "refresh": bool(res.get("ok")), "reply": res.get("message", "")}

    if any(k in q for k in ("appeler", "suivant", "next patient")) and any(
        v in q for v in ("appeler", "appelle", "faire entrer", "affecter")
    ):
        res = call_c_json(lib.bridge_appeler_prochain)
        return {"ok": True, "refresh": bool(res.get("ok")), "reply": res.get("message", "")}

    m_reclasser = re.search(r"reclasser(?:\s+dossier)?\s*#?(\d+).*?\bp?([123])\b", q)
    if m_reclasser:
        id_d = int(m_reclasser.group(1))
        prio = int(m_reclasser.group(2))
        res = call_c_json(lib.bridge_reclasser_priorite, id_d, prio)
        return {"ok": True, "refresh": bool(res.get("ok")), "reply": res.get("message", "")}

    if "sauvegard" in q or q == "save":
        res = call_c_json(lib.bridge_sauvegarder)
        return {"ok": True, "refresh": False, "reply": res.get("message", "")}

    # 3. Lectures en temps reel depuis le moteur C
    state = call_c_json(lib.bridge_get_state)
    stats = state.get("stats", {})
    boxes = state.get("boxes", [])
    attente = state.get("attente", [])
    traites = state.get("traites", [])
    patients = state.get("patients", [])

    # Suivi dossier par ID
    m_dossier = re.search(r"dossier\s*#?(\d+)", q) or re.fullmatch(r"#?(\d{4,6})", q)
    if m_dossier:
        id_d = int(m_dossier.group(1))
        in_q = next((d for d in attente if d["id_dossier"] == id_d), None)
        if in_q:
            return {
                "ok": True,
                "refresh": False,
                "reply": (
                    f"Dossier #{id_d} : En attente (rang #{in_q['rang']}/{len(attente)}).\n"
                    f"Patient : {in_q['prenom']} {in_q['nom']} (ID {in_q['id_patient']}, {in_q['age']} ans)\n"
                    f"Priorité : {_prio_label(in_q['priorite'])} | Motif : {in_q['motif']}"
                ),
            }
        for b in boxes:
            d = b.get("dossier")
            if b.get("occupe") and d and d["id_dossier"] == id_d:
                return {
                    "ok": True,
                    "refresh": False,
                    "reply": (
                        f"Dossier #{id_d} : En consultation dans le Box {b['num_box']}.\n"
                        f"Patient : {d['prenom']} {d['nom']} (ID {d['id_patient']})\n"
                        f"Priorité : {_prio_label(d['priorite'])} | Motif : {d['motif']}"
                    ),
                }
        in_abr = next((d for d in traites if d["id_dossier"] == id_d), None)
        if in_abr:
            return {
                "ok": True,
                "refresh": False,
                "reply": (
                    f"Dossier #{id_d} : Traité et archivé (ABR).\n"
                    f"Patient : {in_abr['prenom']} {in_abr['nom']} (ID {in_abr['id_patient']})\n"
                    f"Priorité : {_prio_label(in_abr['priorite'])} | Motif : {in_abr['motif']}"
                ),
            }
        return {"ok": True, "refresh": False, "reply": f"Aucun dossier trouvé avec l'ID #{id_d}."}

    # Recherche patient
    m_pat = re.search(r"patient\s+(.+)", q)
    if m_pat and "prochain" not in q and "attente" not in q:
        term = m_pat.group(1).strip()
        matches = [
            p for p in patients
            if term == str(p["id_patient"]) or term in _norm(f"{p['prenom']} {p['nom']}")
        ]
        if not matches:
            return {"ok": True, "refresh": False, "reply": f"Aucun patient trouvé pour « {m_pat.group(1).strip()} »."}
        lines = [
            f"• #{p['id_patient']} {p['prenom']} {p['nom']} ({p['age']} ans) — {'Dossier actif' if p['actif'] else 'Disponible'}"
            for p in matches[:5]
        ]
        return {"ok": True, "refresh": False, "reply": "Patient(s) trouvé(s) :\n" + "\n".join(lines)}

    # Prochain patient
    if "prochain" in q or "prioritaire" in q or "qui passe" in q:
        if not attente:
            return {"ok": True, "refresh": False, "reply": "La file d'attente est actuellement vide."}
        d = attente[0]
        return {
            "ok": True,
            "refresh": False,
            "reply": (
                f"Prochain patient à appeler : Dossier #{d['id_dossier']}\n"
                f"• {d['prenom']} {d['nom']} (ID {d['id_patient']}, {d['age']} ans)\n"
                f"• Priorité : {_prio_label(d['priorite'])}\n"
                f"• Motif : {d['motif']}"
            ),
        }

    # Etat des box
    if "box" in q:
        lines = []
        for b in boxes:
            if b.get("occupe") and b.get("dossier"):
                d = b["dossier"]
                lines.append(f"• Box {b['num_box']} : OCCUPÉ — Dossier #{d['id_dossier']} ({d['prenom']} {d['nom']})")
            else:
                lines.append(f"• Box {b['num_box']} : LIBRE")
        return {"ok": True, "refresh": False, "reply": "État des box :\n" + "\n".join(lines)}

    # Cas critiques
    if "critique" in q or "p1" in q or "grave" in q:
        p1_list = [d for d in attente if d["priorite"] == 1]
        if not p1_list:
            return {"ok": True, "refresh": False, "reply": "Aucun dossier Critique (P1) en attente actuellement."}
        lines = [f"• Dossier #{d['id_dossier']} — {d['prenom']} {d['nom']} ({d['motif']})" for d in p1_list]
        return {"ok": True, "refresh": False, "reply": f"{len(p1_list)} cas Critique(s) en attente :\n" + "\n".join(lines)}

    # Bilan / stats / attente
    if any(k in q for k in ("bilan", "stat", "resume", "attente", "combien", "etat", "service", "traite")):
        return {
            "ok": True,
            "refresh": False,
            "reply": (
                f"Bilan temps réel du service :\n"
                f"• En attente : {stats.get('attente', 0)} (P1: {stats.get('p1', 0)}, P2: {stats.get('p2', 0)}, P3: {stats.get('p3', 0)})\n"
                f"• En consultation (box) : {stats.get('en_consultation', 0)}/{len(boxes)}\n"
                f"• Traités (ABR) : {stats.get('traites', 0)}\n"
                f"• Patients enregistrés : {len(patients)}"
            ),
        }

    return {
        "ok": True,
        "refresh": False,
        "reply": (
            "Je n'ai pas compris cette demande. Essayez par exemple :\n"
            "« bilan », « prochain patient », « état des box », « dossier 1001 », ou « appeler prochain »."
        ),
    }


@app.route("/api/chat", methods=["POST"])
def api_chat():
    data = request.get_json(silent=True) or {}
    msg = str(data.get("message", "")).strip()
    return jsonify(_handle_chat(msg))


if __name__ == "__main__":
    print("Interface Web disponible sur http://127.0.0.1:5000")
    app.run(host="127.0.0.1", port=5000, debug=False)
