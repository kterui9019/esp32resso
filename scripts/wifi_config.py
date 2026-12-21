"""Create a per-checkout AP password before PlatformIO builds the firmware."""
from pathlib import Path
import secrets

Import("env")

header = Path(env.subst("$PROJECT_DIR")) / "include" / "wifi_local.h"
if not header.exists():
    header.parent.mkdir(parents=True, exist_ok=True)
    with header.open("x", encoding="ascii") as out:
        out.write('#pragma once\n#define ESPRESSO_AP_PASSWORD "' + secrets.token_hex(12) + '"\n')
    header.chmod(0o600)
    print("Created include/wifi_local.h for the initial Wi-Fi password. Keep it private.")
