<!-- SPDX-License-Identifier: MIT -->
# Errata Ports

Package recipes, patches and regression tests for [Errata](https://github.com/Krakty/Errata). This is a development fork of [RenkuOSPorts](https://github.com/RenkuOS/RenkuOSPorts), based on [HaikuPorts](https://github.com/haikuports/haikuports).

[Bug and fix registry](https://github.com/Krakty/ErrataRegistry) · [Development reports](https://github.com/Krakty/ErrataRegistry/tree/main/reports) · [HaikuPorts build guide](https://github.com/haikuports/haikuports/wiki/)

## Three ways a package can build and still be wrong

| Package | Failure | Test |
|---|---|---|
| [GNU tar](https://github.com/Krakty/ErrataPorts/commit/394ef4431) | The archive lost typed Haiku attributes. Linking the compatibility library exposed a second failure during extraction. | [Round-trip attributes on BFS](app-arch/tar/additional-files/attr-roundtrip.sh) and compare names, types and bytes. |
| [PDFWriter](https://github.com/Krakty/ErrataPorts/commit/12dae4be7) | Child windows outlived the add-on that supplied their code. | [Close the parent first](haiku-misc/pdfwriter/additional-files/pdfwriter-child-windows-test.cpp) and check all three child dialogs. |
| [libusb](https://github.com/Krakty/ErrataPorts/commit/2ba264e78) | An unoptimized build concealed a second attempt to stop a destroyed looper. | [Exercise six exit paths](dev-libs/libusb/additional-files/libusb-exit-test.c) with optimization and the guarded heap. |

The [first report](https://github.com/Krakty/ErrataRegistry/blob/main/reports/2026-12-17.md) records the before-and-after results, including the checks that still fail.

## Branches and licences

`ports/integration` contains the integrated recipes. [main](https://github.com/Krakty/ErrataPorts/tree/main) tracks RenkuOSPorts. For a reproducible comparison, record the recipe revision, architecture, dependency versions and test output. Check the prepared sources when reusing a work directory. Yesterday’s source has an excellent record of reproducing yesterday’s results.

Read the [repository licence](LICENSE.md), each recipe’s licence declaration and any bundled component notices. The [publication record](https://github.com/Krakty/ErrataPorts/commit/101fa7b0a) identifies the SwiftShader archive and its component licences.
