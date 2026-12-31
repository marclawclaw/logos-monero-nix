# logos-monero-nix

> This is a fork of [logos-co/logos-monero-nix](https://github.com/logos-co/logos-monero-nix),
> used by [zXMR](https://github.com/marclawclaw/zxmr). It adds two functions to the wallet
> library. [Why we use forks](https://github.com/marclawclaw/zxmr#why-we-use-forks) says what we
> added and when we can drop it.

One source-built Monero tree, two C-ABI shared libraries.

```
packages.<target>.monero-src   # monero v0.18.5.4 + monero_c v0.18.5.3-RC1's 21 patches + ours
packages.<target>.monerod-c    # libmonerod_c — the daemon (monerod) as a library
packages.<target>.monero-c     # libmonero_wallet2_api_c — monero_c's wallet2 C ABI, + LOGOS_* calls
```

Targets: `aarch64-darwin`, `x86_64-darwin`, `aarch64-linux`, `x86_64-linux`,
`x86_64-windows` (the Windows set comes from `logos-nix`'s mingw/UCRT cross pkgs).

## Why this exists

`logos-monero-wallet-core-module` is written against `monero_c`'s 354-symbol wallet2 C
ABI, which it consumed as a **prebuilt** `release-bundle.zip`. Building the same tree
from source retires that prebuilt, and once the tree is building, the Monero *daemon*
comes nearly free from it — the daemon links static archives the wallet2 build already
has to produce. That is what makes a local node affordable.

Upstream ships `src/daemon` only as the `monerod` executable, and nobody publishes
Monero's daemon as a shared library, so `libmonerod_c` is new work. Its C ABI is in
`shim/monerod_c.h`; every `const char*` it returns is owned by the caller and released
with `MONEROD_free`.

## The patched tree is vanilla where it counts

`monero_c`'s series is 21 patches, ~280 KB, overwhelmingly wallet-side (62 files in
`src/wallet`, plus polyseed, device/trezor and build files). It does **not** touch
`cryptonote_core`, `blockchain_db`, `hardforks`, `ringct`, `crypto`, `p2p`,
`cryptonote_protocol`, `rpc` or `daemon` — so a node built here validates blocks with
code identical to vanilla Monero. `nix/monero-src.nix` asserts that at build time
rather than trusting this paragraph, and holds our own patches to a named allowlist.

## Beyond monero_c: `LOGOS_*` calls

`libmonero_wallet2_api_c` also exports calls `monero_c` lacks, declared in
`shim-wallet2/logos_wallet2_ext.h` (installed beside `monero_c`'s header) and built from
`shim-wallet2/logos_wallet2_ext.cpp`, apart from `monero_c`'s shim so that stays verbatim:

* `LOGOS_Wallet_exportSignedKeyImages(wallet, all, separator, &offset)`: each received
  output's key image with its signature, `"<key image>:<signature>"` in hex, in transfer
  order, as wallet RPC `export_key_images` returns them. `monero_c` exports key images only
  encrypted (a file or UR for a wallet with the same view key). It wraps
  `Monero::Wallet::exportSignedKeyImages`, which `patches/monero/0004` adds to the wallet
  API over wallet2's own `export_key_images`.
* `LOGOS_Wallet_setAllowMismatchedDaemonVersion(wallet, allow)`: wallet2's
  `--allow-mismatched-daemon-version`, so a wallet refreshes from a regtest chain (whose forks
  all come at height 1). `patches/monero/0005` adds `Monero::Wallet::setAllowMismatchedDaemonVersion`.

`ci/check-native.sh` and `ci/check-windows.sh` count them apart from the `MONERO_*` ones.

`external/randomx` is pinned to **tevador's upstream 1.2.3**, Monero's own pin, not to
`monero_c`'s iOS fork — see the comment in `nix/monero-src.nix`.

## Verified

On `aarch64-darwin`, via `shim/`'s C ABI: three start/stop cycles in one process, all
clean; and a live stagenet node that connected to 2 peers and synced height 1 → 3981 in
about 40 seconds before stopping cleanly.
