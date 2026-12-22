the target is this : 

az3166_zephyr/
├── west.yml
├── boards/mxchip/my_az3166/    ← Step 2: your board definition
├── apps/leds_buttons/          ← Steps 3–4: your applications
├── drivers/ + dts/bindings/    ← Step 5+: your own sensor drivers
├── Dockerfile.az3166
└── .devcontainer/
