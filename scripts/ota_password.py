# Передаёт в espota пароль OTA_PASSWORD из include/secrets.h.
import re

Import("env")

with open("include/secrets.h", encoding="utf-8") as f:
    match = re.search(r'^#define\s+OTA_PASSWORD\s+"(.*)"', f.read(), re.M)
if match and match.group(1):
    env.Append(UPLOADERFLAGS=["--auth", match.group(1)])
else:
    print("OTA_PASSWORD в include/secrets.h пустой: прошивка по воздуху не сработает")
