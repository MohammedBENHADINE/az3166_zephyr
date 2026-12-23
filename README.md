# az3166_zephyr

Zephyr RTOS applications, board support and drivers for the **MXChip AZ3166 IoT DevKit**, with a reproducible, containerized build environment.

The whole toolchain (Zephyr, the STM32 HAL, the Zephyr SDK and west) is pinned and lives in one Docker image. Clone the repo, open it in VS Code, and you build exactly what everyone else builds, with nothing to install on your machine except Docker.

| | Version |
|---|---|
| Zephyr | v4.5.0 |
| Zephyr SDK | 1.0.1 (`arm-zephyr-eabi` toolchain only) |
| Base image | Ubuntu 26.04 |
| Modules | `cmsis_6`, `hal_stm32` |

---

## Contents

- [Quick start (VS Code)](#quick-start-vs-code)
- [Quick start (Docker CLI only)](#quick-start-docker-cli-only)
- [Build, flash and monitor](#build-flash-and-monitor)
- [The hardware in 60 seconds](#the-hardware-in-60-seconds)
- [How the project is put together](#how-the-project-is-put-together)
- [Repository layout](#repository-layout)
- [Adding a new application](#adding-a-new-application)
- [Upgrading Zephyr](#upgrading-zephyr)
- [Troubleshooting](#troubleshooting)
- [Roadmap](#roadmap)

---

## Quick start (VS Code)

This is the recommended way. VS Code builds the image, starts a container with this repo mounted inside, and runs the editor, terminal and extensions in the container.

**Prerequisites**

- Linux with **Docker Engine**, and your user in the `docker` group (`docker ps` works without `sudo`)
- **Visual Studio Code**, Microsoft's build. Code - OSS (the default `code` package on Arch-based distros) cannot run the extension below; on Arch use `visual-studio-code-bin`.
- The **Dev Containers** extension: `ms-vscode-remote.remote-containers`
- An AZ3166 board and a micro-USB cable

**Steps**

1. Clone the repo:
   ```bash
   git clone <your-git-url> az3166_zephyr
   ```
2. Open the `az3166_zephyr` folder in VS Code.
3. Press `F1` → **Dev Containers: Reopen in Container**.
   The first time, this builds the image: expect several minutes, most of it spent cloning Zephyr.
4. When the bottom-left corner shows `Dev Container: az3166-zephyr`, open a terminal (`` Ctrl+` ``) and check:
   ```bash
   id          # uid=1000(med) ...
   west list   # manifest, zephyr, cmsis_6, hal_stm32
   ```

The Explorer shows the whole west workspace: this repo (`az3166_zephyr/`) next to `zephyr/` and `modules/`, so you can read Zephyr's sources directly.

> **Your files stay on your machine.** Only this repo is mounted into the container. Everything you write here, including build output, belongs to your host user. Anything you install by hand inside the container is lost when the container is rebuilt: put permanent changes in the Dockerfile.

## Quick start (Docker CLI only)

Without VS Code, build the image and start a shell with the repo mounted at the path west expects:

```bash
docker build -f Dockerfile.az3166 \
  --build-arg USER_UID=$(id -u) --build-arg USER_GID=$(id -g) \
  -t az3166-dev .

docker run -it --rm \
  -v "$PWD":/home/med/zephyrproject/az3166_zephyr \
  az3166-dev bash
```

The mount target must be exactly `/home/med/zephyrproject/az3166_zephyr`. That is where west looks for `west.yml`, and mounting anywhere higher would hide the Zephyr workspace baked into the image.

---

## Build, flash and monitor

Building happens **inside the container**. Flashing and the serial monitor happen **on your host**, because the board's USB port is not passed into the container yet.

### Build (container)

```bash
cd ~/zephyrproject/az3166_zephyr/apps/hello_world
west build -b az3166_iotdevkit          # incremental build
west build -b az3166_iotdevkit -p       # pristine (clean) build
```

Output lands in `apps/hello_world/build/` (ignored by git). The firmware image is `build/zephyr/zephyr.bin`.

Useful files in `build/` when something does not behave as expected:

| File | What it tells you |
|---|---|
| `build/zephyr/.config` | Every Kconfig option as finally resolved: "is this option actually on?" |
| `build/zephyr/zephyr.dts` | The final devicetree after all overlays: which pins, which nodes, which aliases |
| `build/compile_commands.json` | The exact compiler command for every file: feed it to your C/C++ extension for accurate code navigation |

### Flash with drag-and-drop (host)

When the board is plugged in, it shows up as a USB drive named **AZ3166**. Copy the `.bin` onto it **from your host** and the board reprograms itself and reboots:

```bash
cp apps/hello_world/build/zephyr/zephyr.bin /run/media/$USER/AZ3166/
```

The mount point depends on your desktop; dragging the file in a file manager works just as well.

### Monitor the console (host)

The console is on **USART6 at 115200 baud, 8N1**, which appears on the host as `/dev/ttyACM0`. Use any serial terminal, for example:

```bash
picocom -b 115200 /dev/ttyACM0      # exit with Ctrl-A Ctrl-X
```

Only one program can open the port at a time. If you get `Permission denied`, your user needs access to serial devices (on Arch-based systems, the `uucp` group).

---

## The hardware in 60 seconds

The AZ3166 has **two** microcontrollers. Knowing which is which saves a lot of confusion.

```mermaid
flowchart LR
    PC["Your PC<br/>USB drive AZ3166<br/>/dev/ttyACM0"]
    subgraph Board["AZ3166 board"]
        DAP["DAP Link chip<br/>ST-LINK/V2.1 firmware"]
        subgraph EMW["EMW3166 module (shielded can)"]
            F412["STM32F412RG<br/>Cortex-M4F<br/><b>runs our firmware</b>"]
            WIFI["CYW43362 Wi-Fi"]
        end
        PER["LEDs, buttons A/B, OLED,<br/>HTS221, LPS22HB, LSM6DSL,<br/>magnetometer"]
    end
    PC <-- micro-USB --> DAP
    DAP -- SWD --> F412
    DAP <-- "UART (USART6)" --> F412
    F412 <-- SDIO --> WIFI
    F412 -- "GPIO, I2C" --> PER
```

- **STM32F412RG** (inside the EMW3166 module): the target. Our firmware runs here, from `0x08000000`.
- **DAP Link chip**: an on-board debug probe running ST-LINK/V2.1 firmware (`lsusb` shows `0483:374b`). It owns the USB port and provides the AZ3166 drive, the serial port and SWD flashing/debugging.

**Safe to know**

- Erasing the F412's flash completely is **safe**: the USB drive, serial port and debugger live on the DAP Link chip and keep working. You only lose MXChip's demo firmware, which you can restore by dragging their `.bin` onto the drive.
- **Never** enable read-out protection **Level 2** in the option bytes. It permanently locks the F412, and no erase can undo it.
- Wi-Fi needs Cypress's closed firmware blob, so it is the one peripheral this project does not write from scratch.

---

## How the project is put together

This repo is a **west manifest repository** (Zephyr's "T2" workspace topology): our application repo lists Zephyr as a dependency, and imports only the modules we need.

```yaml
# west.yml
manifest:
  projects:
    - name: zephyr
      url: https://github.com/zephyrproject-rtos/zephyr
      revision: v4.5.0
      import:
        name-allowlist:
          - cmsis_6
          - hal_stm32
```

Zephyr v4.5.0's own manifest lists 81 projects; the allowlist keeps 2. Their exact revisions come from Zephyr's manifest, so pinning Zephyr pins everything under it.

Inside the image, the workspace looks like this:

```text
/home/med/zephyrproject/          ← west workspace
├── .venv/                        ← Python venv with west (on PATH)
├── .west/config                  ← points west at az3166_zephyr/west.yml
├── az3166_zephyr/                ← THIS repo, mounted from your machine
├── zephyr/                       ← Zephyr v4.5.0 (detached HEAD, do not commit here)
└── modules/hal/{cmsis_6,stm32}
```

The tools stack up like this:

```mermaid
flowchart TB
    WEST["west"]
    WEST -- "west update" --> GIT["git: clone/fetch/checkout"]
    WEST -- "west build" --> CMAKE["CMake<br/>CMakeLists.txt + Kconfig + devicetree"]
    CMAKE --> NINJA["Ninja"]
    NINJA --> GCC["arm-zephyr-eabi-gcc<br/>(Zephyr SDK)"]
    GCC --> BIN["build/zephyr/zephyr.bin"]
    BIN -. "drag-and-drop" .-> DAP["DAP Link chip"]
    WEST -- "west flash (later)" --> OCD["OpenOCD"]
    OCD --> DAP
    DAP -- SWD --> F412["STM32F412RG"]
```

---

## Repository layout

```text
az3166_zephyr/
├── .devcontainer/
│   └── devcontainer.json   # how VS Code builds, starts and connects to the container
├── apps/
│   └── hello_world/        # one folder per application
│       ├── CMakeLists.txt
│       ├── prj.conf
│       └── src/main.c
├── Dockerfile.az3166       # the toolchain image
├── west.yml                # Zephyr version + modules
├── .gitignore              # build/
└── README.md
```

Coming next (see [Roadmap](#roadmap)): `boards/` for our own board definition, and `drivers/` + `dts/bindings/` for our own sensor drivers.

---

## Adding a new application

1. Copy an existing app as a starting point:
   ```bash
   cp -r apps/hello_world apps/my_app
   rm -rf apps/my_app/build
   ```
2. Change the `project(...)` name in `apps/my_app/CMakeLists.txt`.
3. Write your code in `src/main.c` and your Kconfig options in `prj.conf`.
4. Build it:
   ```bash
   cd apps/my_app && west build -b az3166_iotdevkit
   ```

Refer to hardware through devicetree aliases (`DT_ALIAS(led0)`, `DT_ALIAS(sw0)`) rather than pin numbers. To see what the board provides, open `build/zephyr/zephyr.dts` after a build.

---

## Upgrading Zephyr

1. Change `revision:` in `west.yml` to the new release tag.
2. Check which SDK that release expects: it is in the `SDK_VERSION` file at the root of Zephyr at that tag. Update `ZEPHYR_SDK_VERSION` in `Dockerfile.az3166` to match.
3. Rebuild the image: **Dev Containers: Rebuild Container** in VS Code, or `docker build` again.
4. Rebuild your apps with `-p` (pristine).

Any change to `west.yml` (a new module, a new version) needs an image rebuild, because the Zephyr workspace is baked into the image.

---

## Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `west: command not found` | Repo mounted at the wrong path, hiding the workspace | Mount at exactly `/home/med/zephyrproject/az3166_zephyr` |
| Build output owned by another user; `Permission denied` on `build/` | Container UID differs from yours | Rebuild the image with `--build-arg USER_UID=$(id -u) --build-arg USER_GID=$(id -g)` |
| Edits on the host not visible in the container | You are in a different container (`docker run` creates a new one) | Use the VS Code terminal, or `docker exec -it <name> bash` (`docker ps` lists names) |
| Go to Definition does nothing on Zephyr functions | No C/C++ extension inside the container, or it does not know the build flags | Install the extension in the container and point it at `build/compile_commands.json`, after one build |
| `Device or resource busy` on `/dev/ttyACM0` | Another program has the port open | Close the other serial monitor |
| `west sdk install` fails with a rate-limit error | Anonymous GitHub API limit | Retry later, or pass `--personal-access-token` |
| Image keeps growing on disk | Old images and build cache | `docker system df`, then `docker image prune` / `docker builder prune` |

---

## Roadmap

| Step | Goal | Status |
|---|---|---|
| 0 | Pinned toolchain image | Done |
| 1 | West workspace with our own manifest | Done |
| 1b | Dev container + Hello World on the board | Done |
| 2 | Our own board definition `my_az3166` (clocks + console) | Next |
| 3 | LEDs | Blinky running on the upstream board |
| 4 | Buttons A/B: interrupts, debouncing | Planned |
| 5+ | Sensors one by one, each with our own out-of-tree driver | Planned |

---

## References

- [Zephyr: AZ3166 board documentation](https://docs.zephyrproject.org/latest/boards/mxchip/az3166_iotdevkit/doc/index.html)
- [Zephyr Getting Started Guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html)
- [West: workspaces and topologies](https://docs.zephyrproject.org/west/latest/workspaces.html)
- [West: manifest files](https://docs.zephyrproject.org/west/latest/manifest.html)
- [devcontainer.json reference](https://containers.dev/implementors/json_reference/)
- [MXChip AZ3166 specification](https://docs.mxchip.com/en/nr6ggk/blyezpv6gkqicywi.html)