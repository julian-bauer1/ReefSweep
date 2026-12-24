# Rekonstruierte Git-Historie – ReefSweep

Die Git-Historie in diesem Projekt wurde **nachträglich aus archivierten Projekt-ZIP-Dateien** zusammengesetzt.
Die einzelnen Commits bilden die jeweils gelieferten vollständigen Projektstände ab; sie sind **keine originalen Entwicklungscommits**.
Die Commit-Daten sind synthetische, chronologisch sortierte Zeitstempel vom 26.10.2026, keine belegten Zeitpunkte einzelner Änderungen.
Die Autoridentität `ReefSweep History Reconstruction <snapshot@reefsweep.invalid>` bezeichnet ausschließlich den Importvorgang.

- Branch: `main` (aktueller Stand v0.6.1-dev)
- Historische Stände über Tags `snapshot/...` erreichbar; **keine** Produkt-Releases.
- Kein Git-Remote konfiguriert; kein Push ausgeführt.
- `.pio/`, lokale Build-Artefakte und `dist/` sind ausgeschlossen.
- Das Projekt enthält bewusst noch Entwicklungs- und Prototypcode; Git-Historie ersetzt keine Hardwarefreigabe.

## Quellen und Zuordnung

| Zustand | Archivdatei | Commit | Tag | Archiv-SHA256 |
|---|---|---|---|---|
| M0 scaffold | `reefsweep-m0.zip` | `30b7c10` | `snapshot/m0-scaffold` | `7843966dfca00bc92c45712ed9a11c72a51f0a39b22b2c11d67f6511ed93c0c4` |
| M0 C CLI | `reefsweep-m0-c-cli.zip` | `74cd7e0` | `snapshot/m0-c-cli` | `6c2e455bb81d31fd8dadb49e4532ee022083b6509b70e6daa325ea99d585a980` |
| M1 servo CLI | `reefsweep-m1-servo-cli.zip` | `6c65120` | `snapshot/m1-servo-cli` | `c5fcc9e527e6e6ba43c838b3894c49018c23ab5d7045f9926d6f059ff08d11ab` |
| M2/M3 web | `reefsweep-m2-m3-web.zip` | `00febdd` | `snapshot/m2-m3-web` | `6acdd02d47b3220a02b19e2fbfd77d1743828c67c51daf65d793fdf72ab31a8f` |
| v0.3.1 | `reefsweep-v0.3.1-fix-wlan-ota.zip` | `3d09d53` | `snapshot/v0.3.1` | `b1b82b48eac5e62635cc6e473a18365f1e636fca3ce58722b19d96c0bbf3d948` |
| v0.3.2 | `reefsweep-v0.3.2-private-ota-web.zip` | `d3d2291` | `snapshot/v0.3.2` | `8f48b4a0efe98a61e65dbcf9e77456eb2bd3f9d49b922ad4cb9f6d2b3acb4edf` |
| v0.4.0 | `reefsweep-v0.4.0-mit-P0-beschaffung.zip` | `6171c49` | `snapshot/v0.4.0` | `430d2c288fc154280ed849f112979e8a3b690c8fd3a9b6958cd676f84636572b` |
| v0.4.1 | `reefsweep-v0.4.1-open-setup-no-login.zip` | `9fbb724` | `snapshot/v0.4.1` | `561f36460818c53d57ea7493f844974cadabb4ee33330826c0f562306acdec9e` |
| v0.5.0 | `ReefSweep-v0.5.0-mit-Build-Flash.zip` | `b0128bf` | `snapshot/v0.5.0` | `c0edd4741748e20433263f1c5ed1f5383ba08de75bf5e71cbda8cfff4f0881e3` |
| v0.5.1 | `reefsweep-v0.5.1-ap10min.zip` | `c3f878f` | `snapshot/v0.5.1` | `7b93edd55d4bbc004ea5347386a00f76e99323200293d3c62ce9b885657a01ea` |
| v0.5.2 | `reefsweep-v0.5.2-stackfix.zip` | `1172b90` | `snapshot/v0.5.2` | `f538a07061d9095f706fb64faee3d50ca3bd8268fd50ab08c2c17b7a5bdda9e0` |
| v0.5.3 | `reefsweep-v0.5.3-kunde-debug.zip` | `4cdfa4e` | `snapshot/v0.5.3` | `0d88f0d46cbe0953b50cd33057cfc8d0f74c96ab87e29089a49952e4b25fce27` |
| v0.5.4 | `reefsweep-v0.5.4-live-tuning.zip` | `2eeece0` | `snapshot/v0.5.4` | `8930f4bbe46c05f97c14cf2d990ca82ad996c4fff0d363eb48e02a912176dfd5` |
| v0.5.5 | `reefsweep-v0.5.5-live-sectors-led.zip` | `f95b51a` | `snapshot/v0.5.5` | `3322e4afadf79dfcc5043456dce2295aaa028b3df34fe27d8e93090f38853d6b` |
| v0.5.6 | `reefsweep-v0.5.6-zonen.zip` | `122b376` | `snapshot/v0.5.6` | `4d7fd631751fdbdde468dedeae6d2965469617698df4b5f29e8696203852d15a` |
| v0.5.7 | `reefsweep-v0.5.7-halbkreis.zip` | `7c8b06f` | `snapshot/v0.5.7` | `c050819dc01c0f08bb552fa57e6334646ed9c07f76081b9be4d2842acb7cdfbc` |
| v0.5.8 | `reefsweep-v0.5.8-vollwinkel.zip` | `0c9cdb5` | `snapshot/v0.5.8` | `9d7a0a6bc327d3ca4b3691aceadef2ae0942f8fa22dfc3625e0371fb4f124165` |
| v0.5.9 | `reefsweep-v0.5.9-ui-cleanup.zip` | `0de3be1` | `snapshot/v0.5.9` | `ced4343a6d51727fd92ceab0a9ce78932385f946b0f35b086d6f9f9664b79ed7` |
| v0.6.0-dev | `reefsweep-m6-0.6.0-dev.zip` | `d3d42d3` | `snapshot/v0.6.0-dev` | `298baa631aefc4297463c459952fbc651ca0c3f5009fb11b00c269c152e0c64c` |
| v0.6.1-dev | `reefsweep-m6-0.6.1-open-setup.zip` | `4cd0dc9` | `snapshot/v0.6.1-dev` | `2aede01c51af34f3660b224093b92f653801e4ceca505469d09308a526e90ed7` |

## GitHub-Übernahme (nur nach deinem lokalen Test)

1. ZIP vollständig entpacken **einschließlich verstecktem `.git`-Ordner**.
2. Im Projektordner `git status` und `git log --oneline --decorate -25` prüfen.
3. Bei Bedarf Git-Autor für **neue** Commits setzen: `git config user.name "Dein Name"` und `git config user.email "deine-adresse@example.com"`.
4. Auf GitHub ein **privates, leeres** Repository erstellen (ohne GitHub-README und `.gitignore`).
5. `git remote add origin git@github.com:DEIN-ACCOUNT/reefsweep.git`
6. `git push -u origin main`
7. Optional Snapshot-Tags übertragen: `git push origin 'refs/tags/snapshot/*'` (je nach Shell/Git-Version stattdessen `git push origin --tags`).

**Nicht** `git init` erneut ausführen. Wenn du die erste Commit-Autorenadresse nachträglich anpassen willst,
verwende eine bewusst geplante Umschreibung der synthetischen Historie; die ursprünglichen Autoren sind nicht bekannt.
