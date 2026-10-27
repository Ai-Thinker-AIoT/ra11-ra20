[![中文](https://img.shields.io/badge/中文-文档-blue)](VALIDATION.zh.md)

# Validation and reproducibility

## Static check

```bash
python tools/validate_repository.py
```

The check binds documentation to the CMake target, startup/dispatcher/application entry chain, RAC symbols, all CMake source paths, three embedded toolchains, optional AXK target guard, bilingual document pairs, language badges, local links, and root license files.

## Isolated build

Requirements: CMake 3.25+, Ninja, and an `arm-none-eabi` GNU toolchain.

```bash
bash tools/build_ping_pong.sh
# or target the STM32F103CBT6 + LR2012 configuration:
RADIO=lr2012 bash tools/build_ping_pong.sh
```

The script copies source to a unique temporary directory, excludes historical build outputs, configures STM32F103CB + LR1121 (or the radio selected by `RADIO`), builds `ping_pong`, verifies ELF/BIN/HEX/MAP, prints versions, diagnostics, memory size, entry point and SHA-256 values, then removes the temporary directory.

## Findings and recorded evidence

The original tree could not configure on a standard Ubuntu ARM toolchain because pure C/ASM toolchain files unnecessarily linked unavailable nano C++ libraries. After removing those libraries and making CMake try-compiles static, generation exposed an absent optional AXK source set. The target is now conditionally registered rather than fabricating sources.

Two isolated builds of the reviewed tree completed with CMake 3.31.10, Ninja 1.10.1, and ARM GNU Toolchain 10.3.1:

- Both runs: 2 warning lines from one intentional LR11xx compatibility diagnostic, 0 errors.
- Memory: FLASH 47,020 / 131,072 bytes (35.87%); RAM 7,904 / 20,480 bytes (38.59%).
- Sections: text 46,476; data 544; bss 7,368; total 54,388 bytes.
- ELF: ELF32 for ARM, entry point `0x8005d61`.
- ELF SHA-256 (both runs): `40a0c1195bec7c9b7875a71e51f60320783b31f7f11ad207be80462afd954a16`.
- BIN SHA-256 (both runs): `97e83e14df8b227868d1573b88ade724b6c68eb15e95248f14dc581e5d0f870a`.
- HEX SHA-256 (both runs): `3c9c268805dae7db0328cdf8cf6c4b7dd14efcb03da303aa662800832c4e3f40`.

All three artifacts were byte-identical between runs and also match the corresponding historical artifacts committed in `build/`. The portability fixes therefore changed configuration behavior without changing this firmware image.

The push and pull-request workflows independently repeated the build with CMake 3.31.6 and ARM GNU Toolchain 13.2.1 ([run 32363630202](https://github.com/Ai-Thinker-Open/ra11-ra20/actions/runs/32363630202), [run 32363644586](https://github.com/Ai-Thinker-Open/ra11-ra20/actions/runs/32363644586)). Both CI runs reported the same 2 warning lines and 0 errors, text/data/bss of 45,740/524/7,688 bytes, entry `0x8005cf5`, and identical ELF/BIN/HEX hashes `f16edb6c3c294422ba9315550ad5997481c8adddab4216d022d9c8992bf7f63b`, `ead490c1e2fb5d813f5940c81ef635fcb526e2760f939a6acde8ea38ceff57d6`, and `54c53d8a4d5f8f1b1bf7faa5627821334ee98b927e5da71fe9f308cc297e313f`. GCC 13 output differs from GCC 10 output as expected; reproducibility is asserted only within the same documented toolchain.

The LR11xx driver intentionally emits a compatibility diagnostic: the newer LoRa sync-word API requires radio firmware 0x303 or newer. Validation keeps this visible. Define `LR11XX_DISABLE_WARNINGS` only after checking the actual module firmware.

No flashing, boot, pin-map, RF, range, interoperability, power, stress, or regulatory test is claimed.
