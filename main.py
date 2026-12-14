import math
import random
import struct
import tkinter as tk
from tkinter import ttk, filedialog, messagebox

APP = "FUNKYSOUNDSS Producer Studio"
PPQ = 480
NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
SCALES = {
    "Major": [0, 2, 4, 5, 7, 9, 11],
    "Natural Minor": [0, 2, 3, 5, 7, 8, 10],
    "Harmonic Minor": [0, 2, 3, 5, 7, 8, 11],
    "Pentatonic": [0, 3, 5, 7, 10],
}
STYLES = ["Afrobeats", "Amapiano", "Trap", "Dancehall", "Gospel Trap"]

def vlq(value):
    value = max(0, int(value))
    buffer = value & 0x7F
    out = bytearray()
    while value >> 7:
        value >>= 7
        buffer <<= 8
        buffer |= ((value & 0x7F) | 0x80)
    while True:
        out.append(buffer & 0xFF)
        if buffer & 0x80:
            buffer >>= 8
        else:
            break
    return bytes(out)

def make_track(name, events, channel=0, tempo=None):
    raw = bytearray()
    raw += b"\x00\xff\x03" + vlq(len(name.encode("utf-8"))) + name.encode("utf-8")
    if tempo is not None:
        raw += b"\x00\xff\x51\x03" + int(tempo).to_bytes(3, "big")
        raw += b"\x00\xff\x58\x04\x04\x02\x18\x08"
    last = 0
    for tick, priority, kind, pitch, velocity in sorted(events, key=lambda e: (e[0], e[1])):
        raw += vlq(tick - last)
        last = tick
        raw += bytes([kind | channel, pitch, velocity])
    raw += b"\x00\xff\x2f\x00"
    return b"MTrk" + struct.pack(">I", len(raw)) + raw

def build_midi(style, key, scale, bpm, bars, seed):
    rng = random.Random(seed)
    root = NOTES.index(key)
    steps = SCALES[scale]
    def pitch(degree, octave=0):
        return 60 + root + steps[degree % len(steps)] + 12 * octave
    total = bars * 4 * PPQ
    tracks = []
    tempo = round(60_000_000 / bpm)
    tracks.append(make_track("Conductor", [], tempo=tempo))

    chord_events, melody_events, bass_events, drum_events = [], [], [], []
    progressions = [0, 3, 4, 0] if scale == "Major" else [0, 5, 3, 4]
    for bar in range(bars):
        start = bar * 4 * PPQ
        degree = progressions[bar % len(progressions)]
        chord_notes = [pitch(degree, -1), pitch(degree + 2, -1), pitch(degree + 4, -1)]
        if style in ("Gospel Trap", "Afrobeats"):
            chord_notes.append(pitch(degree + 6, -1))
        for n in chord_notes:
            chord_events.extend([(start, 1, 0x90, n, 66), (start + 3 * PPQ + 240, 0, 0x80, n, 0)])

        # Style-specific melodic rhythms; notes are newly generated from the selected scale.
        if style == "Amapiano":
            positions = [0, 480, 960, 1440, 1920, 2400, 2880]
        elif style == "Trap":
            positions = [0, 720, 960, 1680, 1920, 2640, 3120]
        elif style == "Dancehall":
            positions = [0, 720, 1440, 2160, 2880]
        else:
            positions = [0, 480, 1200, 1920, 2400, 3360]
        for pos in positions:
            if rng.random() < 0.16:
                continue
            deg = rng.choice([0, 1, 2, 4, 5, 6])
            octave = rng.choice([0, 0, 1])
            n = pitch(degree + deg, octave)
            dur = rng.choice([180, 240, 360])
            t = start + pos
            if t < total:
                melody_events.extend([(t, 1, 0x90, n, rng.randint(72, 105)),
                                      (min(total, t + dur), 0, 0x80, n, 0)])

        # Bass follows the root with genre-appropriate syncopation.
        bass_positions = [0, 960, 1920, 2880]
        if style in ("Trap", "Gospel Trap"):
            bass_positions = [0, 1440, 1920, 2640]
        elif style == "Amapiano":
            bass_positions = [0, 720, 1920, 2640, 3360]
        for pos in bass_positions:
            t = start + pos
            if t < total:
                n = pitch(degree, -2)
                length = 420 if style in ("Trap", "Gospel Trap") else 300
                bass_events.extend([(t, 1, 0x90, n, 100),
                                    (min(total, t + length), 0, 0x80, n, 0)])

        # GM drum channel 10 (zero-based channel 9): kick 36, snare 38, closed hat 42.
        kick = [0, 960, 1920, 2880]
        snare = [960, 2880]
        hats = list(range(0, 3840, 480))
        if style in ("Trap", "Gospel Trap"):
            kick = [0, 1440, 1920, 2640]
            hats = list(range(0, 3840, 240))
        elif style == "Amapiano":
            kick = [0, 1440, 2400]
            snare = [960, 2880]
        elif style == "Dancehall":
            kick = [0, 1440, 2400]
            hats = [0, 480, 960, 1440, 1920, 2400, 2880, 3360]
        for pos in kick:
            drum_events.extend([(start + pos, 1, 0x99, 36, 110),
                                (start + pos + 90, 0, 0x89, 36, 0)])
        for pos in snare:
            drum_events.extend([(start + pos, 1, 0x99, 38, 96),
                                (start + pos + 90, 0, 0x89, 38, 0)])
        for pos in hats:
            if rng.random() > 0.12:
                drum_events.extend([(start + pos, 1, 0x99, 42, rng.randint(45, 78)),
                                    (start + pos + 55, 0, 0x89, 42, 0)])

    tracks += [make_track("Chords", chord_events, 0),
               make_track("Melody", melody_events, 1),
               make_track("Bass", bass_events, 2),
               make_track("Drums", drum_events, 9)]
    header = b"MThd" + struct.pack(">IHHH", 6, 1, len(tracks), PPQ)
    return header + b"".join(tracks)

class Studio(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title(APP)
        self.geometry("720x540")
        self.minsize(620, 480)
        self.configure(bg="#111827")
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure("TFrame", background="#111827")
        style.configure("TLabel", background="#111827", foreground="#f3f4f6", font=("Segoe UI", 10))
        style.configure("Title.TLabel", font=("Segoe UI", 20, "bold"), foreground="#7dd3fc")
        style.configure("TButton", font=("Segoe UI", 10, "bold"), padding=9)
        style.configure("TCombobox", padding=6)
        self.style_var = tk.StringVar(value=STYLES[0])
        self.key_var = tk.StringVar(value="C")
        self.scale_var = tk.StringVar(value="Natural Minor")
        self.bpm_var = tk.IntVar(value=100)
        self.bars_var = tk.IntVar(value=4)
        self.seed_var = tk.IntVar(value=random.randint(1, 999999))
        self._ui()

    def _ui(self):
        root = ttk.Frame(self, padding=26)
        root.pack(fill="both", expand=True)
        ttk.Label(root, text="FUNKYSOUNDSS", style="Title.TLabel").pack(anchor="w")
        ttk.Label(root, text="PRODUCER STUDIO  •  OFFLINE MIDI GENERATOR").pack(anchor="w", pady=(2, 22))
        ttk.Label(root, text="Create an editable MIDI idea for FL Studio. Choose a style and musical settings.").pack(anchor="w", pady=(0, 18))
        grid = ttk.Frame(root)
        grid.pack(fill="x")
        fields = [
            ("Genre / Style", self.style_var, STYLES),
            ("Key", self.key_var, NOTES),
            ("Scale", self.scale_var, list(SCALES.keys())),
        ]
        for i, (label, var, values) in enumerate(fields):
            ttk.Label(grid, text=label).grid(row=i, column=0, sticky="w", pady=9)
            ttk.Combobox(grid, textvariable=var, values=values, state="readonly", width=28).grid(row=i, column=1, sticky="ew", padx=14, pady=9)
        grid.columnconfigure(1, weight=1)
        ttk.Label(grid, text="Tempo (BPM)").grid(row=3, column=0, sticky="w", pady=9)
        ttk.Spinbox(grid, from_=50, to=220, textvariable=self.bpm_var, width=10).grid(row=3, column=1, sticky="w", padx=14)
        ttk.Label(grid, text="Length (bars)").grid(row=4, column=0, sticky="w", pady=9)
        ttk.Spinbox(grid, from_=1, to=16, textvariable=self.bars_var, width=10).grid(row=4, column=1, sticky="w", padx=14)
        ttk.Label(grid, text="Variation seed").grid(row=5, column=0, sticky="w", pady=9)
        ttk.Entry(grid, textvariable=self.seed_var, width=14).grid(row=5, column=1, sticky="w", padx=14)
        ttk.Button(root, text="↻  New variation", command=self.new_seed).pack(anchor="w", pady=(18, 8))
        ttk.Button(root, text="EXPORT MIDI FOR FL STUDIO", command=self.export).pack(fill="x", pady=8)
        self.status = ttk.Label(root, text="Ready. Export creates separate Chords, Melody, Bass and Drums tracks.")
        self.status.pack(anchor="w", pady=(16, 0))
        ttk.Label(root, text="Tip: Import the .mid file into FL Studio, then assign your own instruments and sounds.", wraplength=630).pack(anchor="w", pady=(16, 0))

    def new_seed(self):
        self.seed_var.set(random.randint(1, 999999))
        self.status.configure(text="New variation seed selected. Export again to create a different pattern.")

    def export(self):
        try:
            bpm, bars, seed = int(self.bpm_var.get()), int(self.bars_var.get()), int(self.seed_var.get())
            if not 50 <= bpm <= 220 or not 1 <= bars <= 16:
                raise ValueError("BPM must be 50–220 and bars must be 1–16.")
            data = build_midi(self.style_var.get(), self.key_var.get(), self.scale_var.get(), bpm, bars, seed)
            path = filedialog.asksaveasfilename(defaultextension=".mid", filetypes=[("MIDI file", "*.mid")],
                                                initialfile=f"{self.style_var.get().replace(' ', '-')}_{self.key_var.get()}_{bpm}BPM.mid")
            if not path:
                return
            with open(path, "wb") as f:
                f.write(data)
            self.status.configure(text=f"Exported successfully: {path}")
            messagebox.showinfo(APP, "MIDI exported. Open or drag the .mid file into FL Studio.")
        except Exception as exc:
            messagebox.showerror("Could not export MIDI", str(exc))

if __name__ == "__main__":
    Studio().mainloop()
