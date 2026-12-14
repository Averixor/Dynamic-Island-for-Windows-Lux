import re
from pathlib import Path

text = Path("app/settings_schema.h").read_text(encoding="utf-8")
keys = re.findall(r'\{L"([A-Za-z][A-Za-z0-9_.]*)"\s*,\s*SettingType::', text)
print(len(keys))
for k in keys:
    print(k)
