# src/install: the installer of fm1-base, for a web page

This directory has the code that writes a `.fwsc` package to an M-VAVE FM-1 from a browser, over USB
MIDI. It is the installer of [fm1-base](https://github.com/charlesvestal/fm1-base), the open platform
for FM-1 firmware. It also has the package of
[m-bootloader](https://github.com/jvitkauskas/m-bootloader), an open boot loader for the FM-1, which this
installer can install after a firmware. The files are copies, not changed: do not change them by hand.
They are the work of others, under their own licences. Not affiliated with M-VAVE or JieLi.

## Contents

| File | Size | What |
| --- | --- | --- |
| `fm1ota.js` | 29 KB | The update protocol: the class `Updater` finds an FM-1, sends a package, and checks the result |
| `fm1ports.js` | 6 KB | Finds the MIDI ports of an FM-1. `fm1ota.js` imports it |
| `fm1pkg.js` | 6 KB | Reads a `.fwsc` package: its identity, the image that the FM-1 reads, its checksums |
| `LICENSE` | 17 KB | The licence text of fm1-base (MPL-2.0) |
| `m-bootloader/fm1-uboot-2.4.fwsc` | 18 KB | The package of m-bootloader 2.4. It has no firmware, only an installer that writes the boot loader |
| `m-bootloader/LICENSE` | 1 KB | The licence text of m-bootloader (MIT) |

## Origins

The files of the installer come from fm1-base, commit `c8e05997ce970875038156d2bbd69e712eac1543`: the
commit that `src/fwsc/platform.json` has the platform sources of. A package thus has the update loader
that this installer is made for. The files of `m-bootloader/` come from m-bootloader.

| File | From | Licence |
| --- | --- | --- |
| `fm1ota.js`, `fm1ports.js`, `fm1pkg.js` | `web/` of fm1-base. Copyright Charles Vestal, Leo Kuroshita (Hügelton Instruments) and Chris Farrell: see the head of each file | MPL-2.0 |
| `LICENSE` | The root of fm1-base | |
| `m-bootloader/fm1-uboot-2.4.fwsc` | `fm1-uboot.fwsc` of release `v2.4` of m-bootloader, by Julius Vitkauskas. It is the build `2.4-395e6cc`. fm1-base has the same file in `web/m-bootloader` at its commit `0a31f39` (at the commit above: release 1.2) | MIT |
| `m-bootloader/LICENSE` | The root of m-bootloader, tag `v2.4` | |

The update protocol is the one of M-VAVE's own updater (M-UPGRADE). The head of `fm1ota.js` describes it.

## How an install goes

The FM-1 asks, and the computer answers: each message is a MIDI SysEx message.

1. The firmware that runs on the FM-1 gets the upgrade command. It reads the head of the package and
   the update loader that is in the package, and starts that loader.
2. The loader comes back as a MIDI device with a name that starts with `ota-`. It reads the package,
   checks it, and writes the program area of the flash memory. A loader of felucca-bsp can write only
   the parts that changed.
3. The FM-1 starts again. The installer asks its identity, and compares it with the one of the package.

An install that stops in step 2 leaves the FM-1 in update mode. A new install finishes it (`resume`).

### m-bootloader, after an install

The package of m-bootloader has the identity `FM-1_099`, and no flash image: in the place of the update
loader it has an installer.

1. The firmware that runs on the FM-1 gets the upgrade command. It reads the head of the package and the
   installer, stores the installer, and starts the FM-1 again. A firmware on fm1-base at the commit above
   does this (`ota_stage()` of felucca-bsp's `chip/ota.c`). A firmware with the older update code reads the
   head of the package and then stops, because the package has no flash image: nothing is written.
2. The boot loader that the FM-1 has runs the installer. The installer writes the boot area of the flash
   memory (the first 16 KiB), and there only the sectors that are different. It tells its result on the
   screen of the FM-1: INSTALLED, ALREADY INSTALLED, or an error. It does not talk to the computer.
3. The FM-1 starts the firmware again.

## Use the installer

The files are ES modules. A page needs a secure context (`https:` or `localhost`) and a browser with
Web MIDI: Chrome or Edge.

```js
const { Updater } = await import('./install/fm1ota.js');
const { productOf, logicalImage, checkUfw } = await import('./install/fm1pkg.js');

const fwsc = new Uint8Array(await (await fetch('demo.fwsc')).arrayBuffer());
const product = productOf(fwsc);       // the identity, for example "FM-1_58600"
const image = logicalImage(fwsc);      // the package as the FM-1 reads it
checkUfw(image);                       // throws an Error for a damaged package

const access = await navigator.requestMIDIAccess({ sysex: true });  // after a click
const updater = new Updater(access);
const step = (kind, a, bytes, percent) => console.log(kind, a, bytes, percent);

const waiting = await updater.find((id) => /^ota-/i.test(id.model));  // an FM-1 in update mode
if (waiting) {
  waiting.link.close();
  await updater.resume(image, step, product);   // false: the write did not finish
} else {
  await updater.install(image, product, step);  // throws an Error with a `code`
}
```

- `find(filter)` gives `{ link, id, name }` of the first port that answers, or `null`. `id.text` is the
  identity that the FM-1 tells. Close the `link` when you do not use it.
- `findAny(filter)` also asks ports with other names, with a message that only a firmware on fm1-base
  answers.
- The installer asks only ports with a usual name of an FM-1 (`PORT_NAMES` in `fm1ports.js`).
  `allow(name)` adds a port that the user selected. `ports()` gives the names of all ports.
- `step` gets `start`, `verify`, `loader`, `mode`, `write`, `reboot` and `done`.
- The codes of the errors: `notfound`, `model`, `open`, `foreign`, `stopped`, `lost`, `noloader`,
  `noreturn`, `mismatch`, `badreq`. The comments in `fm1ota.js` tell what each one means.

For M-VAVE's own firmware (the way back to the stock firmware), check the file first, and give
`install` the SHA-256 of the file as its fourth argument: M-VAVE's Open firmware asks for it.

```js
const { sha256hex, stockChecksum } = await import('./install/fm1pkg.js');
const sha256 = await sha256hex(fwsc);
stockChecksum(product, fwsc.length, sha256);   // throws for version 15 or 16 that is not M-VAVE's own file
await updater.install(image, product, step, sha256);
```

A package of M-VAVE's firmware has the identity `FM-1_0` and two digits. After its install, the FM-1
can tell another identity than the package: the error `mismatch` then means that the install is done.

For m-bootloader, after `install` or `resume` is done:

```js
const boot = new Uint8Array(await (await fetch('./install/m-bootloader/fm1-uboot-2.4.fwsc')).arrayBuffer());
(await updater.findAny((id) => id.text === product))?.link.close();
await updater.installBoot(logicalImage(boot), product, step);   // throws an Error with a `code`
```

- Check the SHA-256 of the file before you use it (`sha256hex`, and "Check the files" below).
- `installBoot` waits for the FM-1 with the identity `product`: the firmware that was installed. It asks
  only the ports that `find` asks. A new firmware can have a MIDI port with a name of its own: `findAny`
  finds a firmware on fm1-base on such a port, and the updater asks that port from then on.
- `step` gets `bootstart`, `bootwrite` and `bootdone`. The codes of the errors: `bootrefused` (the firmware
  did not take the installer: nothing was written), `lost` and `noreturn`.
- `bootdone` tells that the FM-1 took the installer and came back, not that the boot loader was written:
  the installer tells that on the screen of the FM-1 only.

`fm1ota.js` also has the install of the resources of a firmware.

## Make the files again

```bash
for f in web/fm1ota.js web/fm1ports.js web/fm1pkg.js LICENSE; do curl -L -O https://raw.githubusercontent.com/charlesvestal/fm1-base/c8e05997ce970875038156d2bbd69e712eac1543/$f; done
```

Run this in this directory. For another commit of fm1-base, change `src/fwsc/platform.json` to the same
commit ([firmware/web/README.md](../../firmware/web/README.md)), and put the new hashes in the table
below.

The files of m-bootloader:

```bash
curl -L -o m-bootloader/fm1-uboot-2.4.fwsc https://github.com/jvitkauskas/m-bootloader/releases/download/v2.4/fm1-uboot.fwsc
curl -L -o m-bootloader/LICENSE https://raw.githubusercontent.com/jvitkauskas/m-bootloader/v2.4/LICENSE
```

For another release of m-bootloader, give the file the name of that release, and put the new hashes in the
table below.

## Check the files

```
f3e001c39f65c34c3624f4dbf927bb2c5e17bc167e1aa7f90039f106f80a77b2  fm1ota.js
8a69f1533928f264526e51157f3606b949d79f6b77f1da5e83e0b31302b89b22  fm1ports.js
908ed3d0560dc9d279e343f189cb219f3017cda9fa8ae10550a5fb66949a8a86  fm1pkg.js
fab3dd6bdab226f1c08630b1dd917e11fcb4ec5e1e020e2c16f83a0a13863e85  LICENSE
28fb1336dbff22882f545169d57afbb5a732eeb6268331aaa444f1c657b286d3  m-bootloader/fm1-uboot-2.4.fwsc
6657fd9d14b94d7dbecc5a08d17453890a38d57f20916c3812d062073c3b28b5  m-bootloader/LICENSE
```

`sha256sum -c` with this text, in this directory, checks the six files. `.gitattributes` keeps Git from
a change of their line ends. The release of m-bootloader gives the hash of `fm1-uboot.fwsc` in its
`SHA256SUMS`.

fm1-base tests this code with a stand-in FM-1 (`tests/installer_*.mjs` in its repository): a stand-in
for Web MIDI that answers as the firmware, then as the update loader, then as the new firmware. A test of
that kind writes to no FM-1.

## Limits

- **Tested on one FM-1**: the newer flash chip (B36014), with m-bootloader 2.4-395e6cc (November 2026).
  Not tried on the first flash chip, or on an FM-1 without m-bootloader.
- **The install of m-bootloader was not tried on an FM-1.** It was tested with a stand-in for the FM-1
  (November 2026): a firmware that takes the installer and comes back, and one that refuses it. The README
  of m-bootloader tells what its author tested.
- **m-bootloader needs a firmware that takes its package.** fm1-base at the commit above does, and so does a
  firmware with the same `ota_stage()` in its `ota.c` (Felucca v1.8.2, FM-106 1.0). An older copy of that code
  refuses a package with no flash image (`return -3`): AURORA 0.9.1, CS-1 v0.3.4, FMINI-1 v2.5.12, GR!MM v2.0.2,
  SLOOP v2.8.5, SKIFF v2.5.1, JIANT v0.9.18 and X0X v1.3 have it. This is from the source code: it was not
  tried on an FM-1.
- **Chrome and Edge only.** Other browsers have no Web MIDI, or it was not tried.
- **A package without a Felucca update loader** (its marker `FELUCCA-LOADER-1`) gets the slow install of
  M-VAVE's protocol. Packages built on fm1-base have felucca-bsp's loader; Felucca and the firmwares made
  from it with their own loader have the marker too.

## Used by

The installer of [FM-1 Studio](https://github.com/TimSamshuijzen/fm1studiocom): the part "Install" of the
page script in `src/index.html`.
