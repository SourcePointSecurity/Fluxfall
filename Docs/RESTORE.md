# Fluxfall 1.3.0 · Installation checks

[Project setup](BUILD_130.md) · [Gameplay and compatibility tests](Verification.md) · [Back to Fluxfall](../README.md)

Both checks used copies of the public setup scripts and the local release ZIPs on Windows. The ZIPs supplied the same bytes as the numbered downloads. This comparison covers installation, file integrity and compilation. It does not exercise the public download connection.

| Test | Observed result |
| --- | --- |
| Clean Windows folder | Installed 1,456 files and compared the result with the Windows archive. The runtime dependency check passed. |
| Fresh project checkout | The first restore added 22,154 files and kept 4,058 identical files. |
| Second restore | Added zero files. All 26,212 already matched. |
| Full source comparison | Checked the size and SHA-256 of every project file, including both original files under `Docs/Project`. The checkout retained the public README and ignore rules. |
| Rebuild | Compiled FluxEditor for Win64 Development with Unreal Engine 5.9 from that restored checkout. |

The test left the Windows game closed. It verified the editor module on disk after compiling the restored project.

## Archive identifiers

The installer verifies each numbered part and then the entire ZIP. These hashes are for the assembled ZIPs. Use the [release checksums](https://github.com/SourcePointSecurity/Fluxfall/releases/download/v1.3.0/SHA256SUMS.txt) for individual downloads.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| Fluxfall-1.3.0-Windows-x64.zip | 10,157,154,787 | `f37195956f97e20ee51423f1e2d97c81aafd956bdd5fa38bd3dffa70fb243cbf` |
| Fluxfall-1.3.0-Source.zip | 15,426,010,698 | `e34243f82b341021d27133799719d57ea603cd361b81810c5c6a0863c5a02363` |
| Install-Fluxfall.bat | 16,995 | `7f83a430e4ddfe34be4fe2af914bf0520ec1e754d266b636810bab3341e05eb2` |
| Get-Fluxfall-Project.bat | 17,728 | `6738e15c27f5a8a6c3251d128bb8bbf39c9dde82382ce6ba5247c39972d49356` |
