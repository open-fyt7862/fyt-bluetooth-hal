# fyt-bluetooth-hal

AIDL Bluetooth HAL for FYT 6315 (UIS7862) head units over the SC2355 UART. Early foundation: H4 framing only.

Part of [open-fyt7862](https://github.com/open-fyt7862); developed in
[UIS7862_Headunit_Project](https://github.com/open-fyt7862/UIS7862_Headunit_Project), whose `kernel-5.15/specs/`
holds the specs linked below. Community project, not affiliated with FYT. Apache-2.0 (see `LICENSE`). No FYT code,
decompiler output or FYT binaries.

## Supported targets

| Target | Android | Kernel | Status |
|---|---|---|---|
| FYT 6315, LineageOS 22.2 and later | 15+ | Unisoc 5.15 | Foundation; host test passes |

## FYT Bluetooth HAL foundation

Host-testable transport code for the future `android.hardware.bluetooth-service.fyt` vendor HAL.
The contract is [`bluetooth.md`](https://github.com/open-fyt7862/UIS7862_Headunit_Project/blob/main/kernel-5.15/specs/bluetooth.md).

Implemented now:

- streaming H4 framing for command, ACL, SCO, event and ISO packets;
- arbitrary read-boundary reassembly;
- AIDL-ready packet payloads with the H4 type byte removed;
- fail-closed rejection on an unknown packet type, with a sticky error until the transport explicitly resets;
- direction-specific validation that rejects controller-to-host command packets;
- an AIDL V1 service shell that registers `IBluetoothHci/default` and returns
  `HARDWARE_INITIALIZATION_ERROR` without opening hardware.

Not implemented yet:

- `/dev/ttyBT0` transport;
- tty-515 rfkill control;
- Marlin3 PSKey/RF initialization and `btmac.txt` parser;
- path B. The RTL8761 fallback remains gated and unbuildable.

The pinned LineageOS 22.2 source (`android_hardware_interfaces` `722793b7c318`) uses
`android.hardware.bluetooth-V1-ndk`. `IBluetoothHciCallbacks` has no `hardwareError` method; runtime
transport failure must be delivered as the standard HCI Hardware Error event through
`hciEventReceived`, followed by transport close and process exit.

Host test:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```
