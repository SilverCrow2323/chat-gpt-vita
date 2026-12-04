# Localization

Interface strings belong in external UTF-8 locale files. Lua screens must use translation keys, never hardcoded user-facing text.

Initial locale targets:
- en, it, es, fr, de, pt, pt-BR
- ja, ko, zh-CN, zh-TW
- ru, ar

Fallback order: selected locale → English → visible key diagnostic in development builds.

The localization API must support interpolation, plural forms and missing-key reporting. Arabic RTL and CJK support require font coverage and layout/shaping verification; do not claim complete support until rendered on-device. English is the default locale.
