#!/usr/bin/env python3
"""Create or update a GitHub Pre-Release (TEST release) from the development branch
with both 7-inch (800x480) and 4-inch (480x480) CamperUI binaries."""

import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REPO = "NiklasJester/CamperUI"


def get_token() -> str:
    p = subprocess.Popen(
        ["git", "credential", "fill"],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        text=True,
    )
    out, _ = p.communicate("protocol=https\nhost=github.com\n\n")
    creds = dict(line.split("=", 1) for line in out.splitlines() if "=" in line)
    return creds.get("password", "")


def get_version() -> str:
    with open(ROOT / "ui_main.h", "r", encoding="utf-8") as f:
        for line in f:
            if "#define CAMPERUI_VERSION" in line:
                m = re.search(r'"([^"]+)"', line)
                if m:
                    ver = m.group(1).lstrip("vV")
                    return f"V{ver}"
    raise RuntimeError("Could not find CAMPERUI_VERSION in ui_main.h")


def create_test_release() -> None:
    token = get_token()
    if not token:
        print("ERROR: Could not retrieve GitHub token from git credential manager.")
        sys.exit(1)

    version = get_version()
    tag = version
    title = f"CamperUI {version} (TEST / 7-Zoll Preview)"

    body = f"""# 🧪 CamperUI Test-Release {version} (Waveshare 7" Support + UI-Updates)

> [!WARNING]
> Dies ist ein **Pre-Release / Test-Build** vom `development`-Branch – insbesondere zum ersten Hardware-Test auf dem **Waveshare ESP32-S3-Touch-LCD-7 (800×480, 16 MB Flash, 8 MB PSRAM, CH422G, GT911)**.
> Die stabile Version für das 4"-Display bleibt weiterhin `V1.9.2` auf `master`.

---

## 📦 Welche Datei flashen?

| Display | Erst-Installation über USB (ab Offset `0x0`) | Web-OTA Update (`/update`) |
| :--- | :--- | :--- |
| **Waveshare 7" (800×480)** | `CamperUI-{version}-7inch-merged.bin` | `CamperUI-{version}-7inch.bin` |
| **Waveshare 4" (480×480)** | `CamperUI-{version}-4inch-merged.bin` | `CamperUI-{version}-4inch.bin` |

### Erst-Installation (Waveshare 7")
1. **`CamperUI-{version}-7inch-merged.bin`** herunterladen.
2. Per **[ESP Web Tool (esptool-js)](https://espressif.github.io/esptool-js/)** im Chrome/Edge-Browser oder lokal per `esptool` an Adresse **`0x0`** flashen:
   ```bash
   esptool --chip esp32s3 write_flash 0x0 CamperUI-{version}-7inch-merged.bin
   ```

---

## ✨ Neu in diesem Test-Release

### 🖥️ Waveshare ESP32-S3-Touch-LCD-7 (800×480)
* **Eigener CH422G-IO-Expander-Treiber** (`0x24` / `0x38`): LCD-Reset, GT911-Touch-Reset (Adress-Latching `0x5D` über `GPIO 4`) und Backlight Ein/Aus (`EXIO2`).
* **800×480 RGB565-Panel-Support** (`ST7262`, 14 MHz PCLK, `num_fbs = 2` Hardware-Double-Buffering gegen Tearing, 10-Zeilen Bounce-Buffer).
* **Volle Widescreen-Layouts (800×480):**
  * **Nav-Leiste:** bis zu 11 Tabs nebeneinander ohne Scrollen
  * **Relais:** 4 Spalten → bis zu 16 Relais ohne Scrollen
  * **Dimmer:** 2 Spalten → alle 10 Dimmy-Pro-Kanäle auf einer Seite
  * **Klima (Autoterm / Webasto / Truma):** 2-Spalten-Cockpit (Thermostat-Arc + Glow links, Bedienung rechts)
  * **Temperaturen:** alle Sensorkarten in 1 oberen Reihe + breiter `706×222 px` Chart
  * **Home, Wasser, Power, Victron, Level, Kühlschrank, Maxxfan, Einstellungen & Screensaver** vollständig auf `800×480` skaliert.

### 🎨 UI-Verbesserungen (beide Displays)
* **Home-Assistant-Thermostat-Glow** im Autoterm- und Truma-Tab (weicher radialer Glow in Rot-Orange beim Heizen / Blau beim Lüften).
* **Aufgeräumter Wasser-Tab** (frei stehende Tanks ohne äußere Kachel).
* **Vertikales Scrollen auf Dimmer-Balken** ohne versehentliches Verstellen des Dimmer-Werts.
* **Neu strukturierter Allgemein-Tab** in den Einstellungen (scrollbar, 4 klare Kategorien untereinander).
* **Soft-Tinted Active-States** für Relais, Favoriten, Wasser-Buttons und Nav-Leiste + neue Web-Theme-Presets (*Home Assistant Dark*, *OLED Midnight*).

---

## 🛠️ Debug-Log für Rückmeldungen (falls etwas nicht klappt)

Falls Bild, Backlight oder Touch auf dem 7"-Display noch angepasst werden müssen, bitte kurz das **Diagnose-Log** schicken:

1. **Per USB-Serial (115200 Baud):**
   * Boot-Ausgabe kopieren, **oder** im laufenden Betrieb einfach die Taste **`i`** senden → gibt den kompletten `[DIAG]`-Hardwarebericht + I2C-Scan aus.
   * Taste **`v`** schaltet Live-Touch-Koordinaten (`[TOUCH-DBG] raw=(x,y) -> mapped=(tx,ty)`) ein/aus. *(Die ersten 5 Berührungen nach dem Boot werden automatisch geloggt!)*
2. **Per Browser (sobald im WLAN):**
   * `http://<IP-des-Displays>/debug` öffnen und die `[DIAG]`-, `[CH422G]`-, `[I2C]`- und `[TOUCH-DBG]`-Zeilen kopieren.
"""

    headers = {
        "Authorization": f"token {token}",
        "Accept": "application/vnd.github+json",
        "User-Agent": "CamperUI-Test-Release-Script",
    }

    release_url = f"https://api.github.com/repos/{REPO}/releases/tags/{tag}"
    req = urllib.request.Request(release_url, headers=headers)
    release = None
    try:
        with urllib.request.urlopen(req) as resp:
            release = json.loads(resp.read().decode("utf-8"))
            print(f"Release {tag} already exists (id: {release['id']}), updating body...")
            patch_url = f"https://api.github.com/repos/{REPO}/releases/{release['id']}"
            patch_payload = json.dumps(
                {"name": title, "body": body, "prerelease": True}
            ).encode("utf-8")
            patch_req = urllib.request.Request(
                patch_url,
                data=patch_payload,
                headers={"Content-Type": "application/json", **headers},
                method="PATCH",
            )
            with urllib.request.urlopen(patch_req) as presp:
                release = json.loads(presp.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        if e.code == 404:
            print(f"Creating new TEST pre-release {tag} on development...")
        else:
            print(f"HTTP error checking release: {e.code} {e.reason}")
            sys.exit(1)

    if not release:
        create_url = f"https://api.github.com/repos/{REPO}/releases"
        payload = json.dumps(
            {
                "tag_name": tag,
                "target_commitish": "development",
                "name": title,
                "body": body,
                "draft": False,
                "prerelease": True,
            }
        ).encode("utf-8")
        req = urllib.request.Request(
            create_url,
            data=payload,
            headers={"Content-Type": "application/json", **headers},
        )
        with urllib.request.urlopen(req) as resp:
            release = json.loads(resp.read().decode("utf-8"))
            print(f"Test pre-release created (id: {release['id']})")

    upload_url_template = release["upload_url"].split("{")[0]
    files_to_upload = [
        (f"CamperUI-{version}-7inch-merged.bin", ROOT / "build" / "7inch" / "CamperUI-7inch-merged.bin"),
        (f"CamperUI-{version}-7inch.bin",        ROOT / "build" / "7inch" / "CamperUI-7inch.bin"),
        (f"CamperUI-{version}-4inch-merged.bin", ROOT / "build" / "4inch" / "CamperUI-4inch-merged.bin"),
        (f"CamperUI-{version}-4inch.bin",        ROOT / "build" / "4inch" / "CamperUI-4inch.bin"),
    ]

    existing_assets = {a["name"]: a["id"] for a in release.get("assets", [])}
    for name, path in files_to_upload:
        if not path.is_file():
            print(f"ERROR: Expected binary not found: {path}")
            sys.exit(1)

        if name in existing_assets:
            print(f"Deleting existing asset {name} (id: {existing_assets[name]})...")
            del_url = f"https://api.github.com/repos/{REPO}/releases/assets/{existing_assets[name]}"
            del_req = urllib.request.Request(del_url, headers=headers, method="DELETE")
            urllib.request.urlopen(del_req)

        data = path.read_bytes()
        print(f"Uploading {name} ({len(data):,} bytes)...")
        up_url = f"{upload_url_template}?name={name}"
        up_headers = {
            **headers,
            "Content-Type": "application/octet-stream",
            "Content-Length": str(len(data)),
        }
        up_req = urllib.request.Request(up_url, data=data, headers=up_headers, method="POST")
        with urllib.request.urlopen(up_req):
            print(f"Uploaded {name} successfully.")

    print(f"\nTEST Pre-Release live at: {release['html_url']}")


if __name__ == "__main__":
    create_test_release()
