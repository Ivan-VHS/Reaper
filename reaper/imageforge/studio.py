"""Compact native Tk interface for Reaper ImageForge."""
from __future__ import annotations
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, ttk
from .engine import ImageForge, ImageForgeError, ImageRequest

class ImageForgeStudio(ttk.Frame):
    def __init__(self, parent: tk.Misc, engine: ImageForge, *, host: tk.Misc | None = None):
        super().__init__(parent)
        self.root = host or parent
        self.engine = engine
        self._closing = False
        style = ttk.Style(self.root)
        style.configure("ImageForge.TFrame", background="#101010")
        style.configure("ImageForge.Panel.TFrame", background="#1A1A1A")
        style.configure("ImageForge.TLabel", background="#101010", foreground="#EEEEEE", font=("Segoe UI", 10))
        style.configure("ImageForge.Panel.TLabel", background="#1A1A1A", foreground="#AAAAAA", font=("Segoe UI", 9))
        style.configure("ImageForge.Title.TLabel", background="#101010", foreground="#E7C83A", font=("Segoe UI Semibold", 19))
        style.configure("ImageForge.TButton", background="#E7C83A", foreground="#101010", padding=(12, 8))
        style.configure("ImageForge.TEntry", fieldbackground="#252525", foreground="#EEEEEE", insertcolor="#EEEEEE")
        style.configure("ImageForge.TCombobox", fieldbackground="#252525", foreground="#EEEEEE", arrowcolor="#E7C83A")
        shell = ttk.Frame(self, padding=18, style="ImageForge.TFrame")
        shell.pack(fill="both", expand=True)
        header = ttk.Frame(shell, style="ImageForge.TFrame")
        header.pack(fill="x", pady=(0, 16))
        ttk.Label(header, text="IMAGEFORGE", style="ImageForge.Title.TLabel").pack(side="left")
        ttk.Label(header, text="LOCAL GENERATIVE IMAGE STUDIO", style="ImageForge.TLabel").pack(side="left", padx=14)
        body = ttk.Frame(shell, style="ImageForge.TFrame")
        body.pack(fill="both", expand=True)
        left = ttk.Frame(body, style="ImageForge.Panel.TFrame", padding=15)
        left.pack(side="left", fill="y", padx=(0, 14))
        right = ttk.Frame(body, style="ImageForge.Panel.TFrame", padding=14)
        right.pack(side="left", fill="both", expand=True)
        ttk.Label(left, text="MODEL", style="ImageForge.Panel.TLabel").pack(anchor="w")
        self.model_var = tk.StringVar()
        self.models = ttk.Combobox(left, textvariable=self.model_var, state="readonly", width=34, style="ImageForge.TCombobox")
        self.models.pack(fill="x", pady=(4, 12))
        ttk.Label(left, text="TASK", style="ImageForge.Panel.TLabel").pack(anchor="w")
        self.task_var = tk.StringVar(value="text2img")
        ttk.Combobox(left, textvariable=self.task_var, state="readonly", style="ImageForge.TCombobox",
                     values=("text2img", "img2img", "inpaint", "outpaint", "upscale", "controlnet")).pack(fill="x", pady=(4, 12))
        ttk.Label(left, text="PROMPT", style="ImageForge.Panel.TLabel").pack(anchor="w")
        self.prompt = tk.Text(left, width=38, height=7, wrap="word", bg="#252525", fg="#EEEEEE",
                              insertbackground="#EEEEEE", relief="flat", padx=8, pady=8)
        self.prompt.pack(fill="x", pady=(4, 10))
        self.prompt.insert("1.0", "Cinematic, highly detailed image, coherent composition, natural lighting")
        ttk.Label(left, text="NEGATIVE PROMPT", style="ImageForge.Panel.TLabel").pack(anchor="w")
        self.negative = tk.Text(left, width=38, height=3, wrap="word", bg="#252525", fg="#EEEEEE",
                                insertbackground="#EEEEEE", relief="flat", padx=8, pady=8)
        self.negative.pack(fill="x", pady=(4, 10))
        self.vars = {}
        for label, default in (("WIDTH", "1024"), ("HEIGHT", "1024"), ("STEPS", "30"),
                               ("GUIDANCE SCALE", "7.0"), ("SEED (-1 RANDOM)", "-1"),
                               ("STRENGTH", "0.65"), ("CONTROLNET SCALE", "1.0"), ("IMAGES (1–8)", "1")):
            ttk.Label(left, text=label, style="ImageForge.Panel.TLabel").pack(anchor="w")
            var = tk.StringVar(value=default)
            ttk.Entry(left, textvariable=var, style="ImageForge.TEntry").pack(fill="x", pady=(3, 7))
            self.vars[label] = var
        ttk.Label(left, text="SCHEDULER", style="ImageForge.Panel.TLabel").pack(anchor="w")
        self.scheduler_var = tk.StringVar(value="dpmpp")
        ttk.Combobox(left, textvariable=self.scheduler_var, state="readonly", style="ImageForge.TCombobox",
                     values=("default", "dpmpp", "euler", "ddim", "unipc")).pack(fill="x", pady=(3, 8))
        self.image_var, self.mask_var, self.lora_var = tk.StringVar(), tk.StringVar(), tk.StringVar()
        self._file_row(left, "SOURCE / CONTROL IMAGE", self.image_var, self._choose_image)
        self._file_row(left, "INPAINT MASK (WHITE = REGENERATE)", self.mask_var, self._choose_mask)
        self._file_row(left, "OPTIONAL LoRA WEIGHTS", self.lora_var, self._choose_lora)
        self.run_button = ttk.Button(left, text="GENERATE", command=self._generate, style="ImageForge.TButton")
        self.run_button.pack(fill="x", pady=(8, 7))
        self.status = tk.StringVar(value="Ready · local inference")
        ttk.Label(left, textvariable=self.status, style="ImageForge.Panel.TLabel", wraplength=280).pack(anchor="w")
        ttk.Label(right, text="OUTPUT PREVIEW", style="ImageForge.Panel.TLabel").pack(anchor="w")
        self.preview = tk.Label(right, text="Generated image appears here", bg="#0D0D0D", fg="#777777")
        self.preview.pack(fill="both", expand=True, pady=(8, 10))
        self.result_text = tk.StringVar(value="No image generated yet")
        ttk.Label(right, textvariable=self.result_text, style="ImageForge.Panel.TLabel", wraplength=680).pack(anchor="w")
        self._model_map = {}
        self._refresh_models()

    def _file_row(self, parent, label, variable, callback):
        ttk.Label(parent, text=label, style="ImageForge.Panel.TLabel").pack(anchor="w")
        row = ttk.Frame(parent, style="ImageForge.Panel.TFrame")
        row.pack(fill="x", pady=(3, 10))
        ttk.Entry(row, textvariable=variable, style="ImageForge.TEntry").pack(side="left", fill="x", expand=True)
        ttk.Button(row, text="…", width=3, command=callback, style="ImageForge.TButton").pack(side="left", padx=(5, 0))

    def _refresh_models(self):
        try:
            models = self.engine.list_models()
            self._model_map = {item["name"]: item["id"] for item in models}
            self.models["values"] = list(self._model_map)
            if models:
                self.model_var.set(models[0]["name"])
            else:
                self.status.set(f"No local models found: {self.engine.models_dir}")
        except Exception as exc:
            self.status.set(str(exc))

    def _choose_image(self):
        path = filedialog.askopenfilename(parent=self, filetypes=(("Images", "*.png *.jpg *.jpeg *.webp"), ("All files", "*.*")))
        if path:
            self.image_var.set(path)

    def _choose_mask(self):
        path = filedialog.askopenfilename(parent=self, filetypes=(("Images", "*.png *.jpg *.jpeg *.webp"), ("All files", "*.*")))
        if path:
            self.mask_var.set(path)

    def _choose_lora(self):
        path = filedialog.askopenfilename(parent=self, filetypes=(("LoRA weights", "*.safetensors *.bin"), ("All files", "*.*")))
        if path:
            self.lora_var.set(path)

    def _generate(self):
        model = self._model_map.get(self.model_var.get())
        if not model:
            messagebox.showerror("ImageForge", "No local model is registered. See the model installation guide.", parent=self)
            return
        try:
            source, task = self.image_var.get().strip() or None, self.task_var.get()
            data = {"model": model, "task": task, "prompt": self.prompt.get("1.0", "end").strip(),
                    "negative_prompt": self.negative.get("1.0", "end").strip(),
                    "width": int(self.vars["WIDTH"].get()), "height": int(self.vars["HEIGHT"].get()),
                    "steps": int(self.vars["STEPS"].get()), "guidance_scale": float(self.vars["GUIDANCE SCALE"].get()),
                    "seed": int(self.vars["SEED (-1 RANDOM)"].get()),
                    "strength": float(self.vars["STRENGTH"].get()),
                    "controlnet_scale": float(self.vars["CONTROLNET SCALE"].get()),
                    "scheduler": self.scheduler_var.get(),
                    "lora": self.lora_var.get().strip() or None,
                    "num_images": int(self.vars["IMAGES (1–8)"].get())}
            if task == "controlnet":
                data["control_image"] = source
            elif task != "text2img":
                data["image"] = source
            if task == "inpaint":
                data["mask"] = self.mask_var.get().strip() or None
            request = ImageRequest.from_payload(data)
        except (ValueError, ImageForgeError) as exc:
            messagebox.showerror("Invalid request", str(exc), parent=self)
            return
        self.run_button.configure(state="disabled")
        self.status.set("Generating · local model is running…")
        threading.Thread(target=self._run, args=(request,), daemon=True).start()

    def _run(self, request):
        try:
            result = self.engine.generate(request)
            if not self._closing:
                try:
                    self.root.after(0, self._show_result, result)
                except tk.TclError:
                    pass
        except Exception as exc:
            if not self._closing:
                try:
                    self.root.after(0, self._show_error, str(exc))
                except tk.TclError:
                    pass

    def close_for_host_shutdown(self) -> None:
        self._closing = True

    def _show_result(self, result):
        try:
            from PIL import Image, ImageTk
            image = Image.open(result.image_path).convert("RGB")
            image.thumbnail((720, 560), getattr(Image, "Resampling", Image).LANCZOS)
            self._photo = ImageTk.PhotoImage(image)
            self.preview.configure(image=self._photo, text="")
            self.result_text.set(f"{len(result.image_paths)} file(s) · seed {result.seed} · {result.elapsed_seconds:.1f}s · {result.image_path}")
            self.status.set("Completed · saved locally")
        except Exception as exc:
            self._show_error(f"Generated, but preview failed: {exc}")
        finally:
            self.run_button.configure(state="normal")

    def _show_error(self, error):
        self.status.set("Generation failed")
        self.run_button.configure(state="normal")
        messagebox.showerror("ImageForge", error, parent=self)

def main() -> int:
    import argparse
    parser = argparse.ArgumentParser(prog="reaper-imageforge-studio")
    parser.add_argument("--models-dir", default="models/image")
    parser.add_argument("--output-dir", default="output/image")
    parser.add_argument("--device", choices=("auto", "cuda", "mps", "cpu"), default="auto")
    parser.add_argument("--low-vram", action="store_true")
    args = parser.parse_args()
    from reaper.desktop import ReaperStudio

    root = ReaperStudio()
    root.after_idle(lambda: root.show_imageforge_studio(
        args.models_dir, args.output_dir, args.device, args.low_vram
    ))
    root.mainloop()
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
