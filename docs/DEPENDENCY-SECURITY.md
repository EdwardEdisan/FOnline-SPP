# Dependency review record

This is an English restatement of the repository review dated 23 December 2026. It records the original review's scope and references. The regression run tested build behavior and did not independently revalidate advisories or upstream signatures.

| Component | Configuration examined |
| --- | --- |
| libpng | The project moved from 1.6.55 to 1.6.59. The build excludes pngimage and pnm2png. |
| DevIL 1.8.0 | IL_NO_GIF disables GIF decoding. Reassess the format if enabled later. |
| Vorbis 1.3.7 | Local vorbisfile.c changes cover time lookup bounds, nonpositive sample counts and zero-fill size during overlap. The original review listed direct regression coverage as outstanding. |
| zlib 1.3.2 | The selected build excludes the gzFile API and retains memory compression and MiniZip. |
| FLTK 1.3.11 | Window and OpenGL libraries are used without fltk_images. Review BMP handling if the image library is added. |
| Theora 1.2.0 | The project selects the decoder. The historical review distinguished the AVI handler. |
| libjpeg-turbo 3.1.3 | The static JPEG library is built without command-line utilities. |
| Ogg, PortAudio, diStorm and pthreads | The old review reported incomplete coverage. Use the current build graph to determine which components are present. |

## References retained from the historical review

- libpng — [1.6.59](https://libpng.org/pub/png/libpng.html), [CVE-2026-33416](https://github.com/pnggroup/libpng/security/advisories/GHSA-m4pc-p4q3-4c7j), [CVE-2026-46675](https://github.com/pnggroup/libpng/security/advisories/GHSA-qvg3-h654-xq3j)
- DevIL 1.8.0 — [CVE-2017-20286](https://osv.dev/vulnerability/CVE-2017-20286)
- Vorbis 1.3.7 — [CVE-2026-137078](https://osv.dev/vulnerability/CVE-2026-137078), [CVE-2026-137079](https://osv.dev/vulnerability/CVE-2026-137079)
- zlib 1.3.2 — [CVE-2026-85091](https://osv.dev/vulnerability/CVE-2026-85091)
- FLTK 1.3.11 — [CVE-2026-135433](https://osv.dev/vulnerability/CVE-2026-135433), [116723](https://security-tracker.debian.org/tracker/CVE-2026-116723), [116724](https://security-tracker.debian.org/tracker/CVE-2026-116724)
- Theora 1.2.0 — [CVE-2026-5673](https://security-tracker.debian.org/tracker/CVE-2026-5673)
- libjpeg-turbo 3.1.3 — [CVE-2026-75466](https://security-tracker.debian.org/tracker/CVE-2026-75466)

## Maintenance

Review the selected tag and license before replacing any archive. Obtain the archive from its recorded source and verify the available publisher signature or digest. Distinguish that evidence from a locally computed SHA-256. The old review recorded local hashes without independent signature verification. Keep source archives in third_party/sources. Inspect local FLTK, DevIL, zlib and Vorbis changes and follow the [rebuild checklist](DEPENDENCIES.md).
