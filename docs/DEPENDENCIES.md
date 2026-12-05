# Tested dependency inputs

| Input | Tested pin |
| --- | --- |
| libultraship and bundled Fast3D | `62e973aeb4a53ad4d22bb91e2d9373ecdfcd246c` plus the staged libultraship modifications |
| Torch, including its bundled StormLib | `2ab12fe9660aec04e02ee89fe81baed304a1a1d6` |
| dr_libs | `da35f9d6c7374a95353fd1df1d394d44ab66cf01` |
| imgui | `4806a1924ff6181180bf5e4b8b79ab4394118875` plus the tested cache overlay |
| libgfxd | `008f73dca8ebc9151b205959b17773a19c5bd0da` |
| Monocypher | `0d85f98c9d9b0227e42cf795cb527dff372b40a4` |
| Prism | `1de054450e7b3c5f777d2e3dfcb228ad120c329d` |
| spdlog checkout | `486b55554f11c9cccc913e11a87085b2a91f706f` |
| StormLib checkout | `28c9b4be3f23c6b3a5ff55cacac7dbe5b9cdc4fc` plus the tested cache overlay |
| threadpool | `097aa718f25d44315cadb80b407144ad455ee4f9` |
| tinyxml2 | `321ea883b7190d4e85cae5512a12e5eaa8f8731f` |
| yaml-cpp | `56e3bb550c91fd7005566f19c079cb7a503223cf` |
| zlib checkout | `51b7f2abdade71cd9bb0e7a373ef2610ec6f9daf` plus the tested cache overlay |
| stb_image | `0bc88af4de5fb022db643c2d8e549a0927749354` |
| SDL_GameControllerDB | SHA-256 `e0e58f7dc4f2416823519160b2d419eaace68bcfc8f670132a65d4684c14854b` |

The tested vcpkg set includes bzip2 1.0.8, fmt 12.2.0, GLEW 2.3.1, GLFW 3.5.1, libogg 1.3.6, libvorbis 1.3.7, libzip 1.11.4, Opus 1.6.1, opusfile 0.12+20221121, SDL2 2.32.10, SDL2_net 2.2.0, spdlog 1.17.0, zlib 1.3.2 and nlohmann-json 3.12.0. Portable instructions are in [Building](BUILDING.md). The clean Release test reused installed ports and audited local source checkouts. Pins alone do not express the local overlays.

The staged cache changes are supplied as [imgui](dependency-patches/imgui.patch), [StormLib](dependency-patches/stormlib.patch) and [zlib](dependency-patches/zlib.patch) patches. Apply each patch in the matching dependency checkout after verifying its revision. The H41 working copies passed a read-only reverse applicability check against these patches.
