# Item Lock — credits and licenses

Item Lock is distributed under GNU GPL version 3. See LICENSE. Preserve the applicable upstream notices and provide corresponding source when distributing compiled versions.

## Inspiration

- Mattiewagg — [Keepsakes - Item Protection](https://www.nexusmods.com/skyrim/mods/67831).
- Duckzilla — [Keepsakes - Item Protection - Unofficial SSE Port](https://www.nexusmods.com/skyrimspecialedition/mods/17824).

The original scripts were examined to understand behavior. Item Lock is a newly written native implementation; it does not distribute the original ESP, scripts, textures, screenshots, or artwork. This is an independent project and does not imply endorsement by those authors.

## CommonLibSSE-NG

- Project: https://github.com/alandtse/CommonLibSSE-NG
- Source revision used for this build: `94faaed0c60eddd8347767f2d4d29a97c93bde8c`
- License: GNU GPL version 3 with the additional permissions in upstream EXCEPTIONS.md. Copies are in licenses/CommonLibSSE-NG/.
- The library is statically linked into the DLL. The exact source archive is pinned by SHA256 in CMakeLists.txt. Obtain the matching dependency source, project source, build scripts and client header to reproduce the build.
- The constructor compatibility shim is based on the upstream ng implementation at revision `47fdd271887ae41b3e1d78ddbf1368c73a6070a9`, previously published under the same project licensing. Its relocation is cached locally. The shim does not modify the shared checkout.

## SKSE Menu Framework

- Project: https://github.com/QTR-Modding/SKSE-Menu-Framework-3
- Client header: `resources/SKSEMenuFramework.h`, Git blob `70684655a94fe642a2317b534d18d35b2d9bdda2`.
- The vendored header is in extern/. Its license copy is in extern/SKSEMenuFramework-LICENSE.txt and licenses/SKSEMenuFramework/.
- License: GNU GPL version 3. The framework DLL is a separate runtime requirement and is not redistributed here.

## Other build dependencies

The vcpkg dependency closure includes spdlog, fmt, rapidcsv, DirectXMath and DirectXTK. Their copyright/license texts are reproduced under licenses/ from the exact installed package metadata. These dependencies retain their original authorship and license terms. Microsoft runtime redistributables are not bundled.

## SkyUI

The implementation interfaces with SkyUI-compatible menus. SkyUI's ActionScript was consulted as an integration reference; those reference files are excluded from this repository and runtime packages. SkyUI assets and SWFs are not bundled. https://github.com/schlangster/skyui
