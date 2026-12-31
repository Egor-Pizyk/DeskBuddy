# Passes OTA_PASSWORD from include/secrets.h to espota.
import re

Import("env")

with open("include/secrets.h", encoding="utf-8") as f:
    match = re.search(r'^#define\s+OTA_PASSWORD\s+"(.*)"', f.read(), re.M)
if match and match.group(1):
    env.Append(UPLOADERFLAGS=["--auth", match.group(1)])
else:
    print("OTA_PASSWORD in include/secrets.h is empty: the over-the-air update will not work")
