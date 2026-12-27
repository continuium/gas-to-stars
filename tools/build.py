"""Compile src/nursery.c to WebAssembly and inline it into index.html (needs: pip install ziglang)."""
import base64, pathlib, subprocess, sys

root = pathlib.Path(__file__).resolve().parent.parent
wasm = root / "build" / "nursery.wasm"
wasm.parent.mkdir(exist_ok=True)
subprocess.run([sys.executable, "-m", "ziglang", "cc", "-target", "wasm32-wasi", "-mexec-model=reactor",
                "-O3", "-s", str(root / "src" / "nursery.c"), "-o", str(wasm), "-lm"], check=True)
glue = (root / "web" / "glue.js").read_text().replace("@WASM@", base64.b64encode(wasm.read_bytes()).decode())
page = (root / "web" / "page.html").read_text(encoding="utf-8").replace("/*@SIM@*/", glue)
(root / "index.html").write_text(page, encoding="utf-8")
