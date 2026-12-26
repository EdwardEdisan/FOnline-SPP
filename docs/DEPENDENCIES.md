# Windows dependencies

The [root build](../CMakeLists.txt) configures the engine and then Source/Extensions. [Dependencies.cmake](../cmake/Dependencies.cmake) checks the local archive digest before extraction. The repository and ref fields record provenance. A missing or changed archive fails configuration. Run Git LFS checkout before diagnosing missing binary content.

## Native inputs

| Archive under third_party/sources | Provenance | Use |
| --- | --- | --- |
| fltk-release-1.3.11.tar.gz | fltk/fltk | Windowing, OpenGL integration and case tables |
| libpng-v1.6.59.tar.gz | pnggroup/libpng | Client, mapper and server PNG paths |
| portaudio-v19.7.0.tar.gz | PortAudio/portaudio | Client audio devices |
| libjpeg-turbo-3.1.3.tar.gz | libjpeg-turbo/libjpeg-turbo | Static JPEG decoder, SIMD disabled |
| glew-2.3.1.tar.gz | nigels-com/glew | OpenGL extension loading |
| ogg-v1.3.6.tar.gz | xiph/ogg | Ogg containers |
| vorbis-v1.3.7.tar.gz | xiph/vorbis | Audio decoding and vorbisfile |
| zlib-v1.3.2.tar.gz | madler/zlib | In-memory compression and ZIP support |
| pthreads-2-9-1.tar.gz | sourceware | Static Windows threading compatibility |
| theora-v1.2.0.tar.gz | xiph/theora | Video decoder |
| devil-v1.8.0.tar.gz | DentonW/DevIL | Image loading with selected codecs disabled |
| assimp-v6.0.6-spp.tar.gz | assimp/assimp | Reduced SPP model import source archive |

AngelScript 2.39.0 also has an archived SDK in third_party/sources. The compiled implementation lives under [Source/Engine/AngelScript](../Source/Engine/AngelScript/), including project add-ons. Treat upstream sources, local changes and the public header as distinct inputs. Compare them before importing an update. Script extensions use the SDK generated from [Source/Extensions/SDK](../Source/Extensions/SDK/) and these engine headers.

[Source/Engine/Libs](../Source/Engine/Libs/) contains the script preprocessor, ACM, SHA-2 and MiniZip code. The Windows renderer uses OpenGL, GLU and GLEW. GLSL assets ship in Content/assets/base.zip. The x64 build omits Direct3D 9. The reduced Assimp input is tested with the X model fixture. Managed dependencies, Java launchers and per-tool versions are covered by [the integration map](TOOLS-INTEGRATION.md).

## Replacing an input

1. Identify the consumers, enabled formats, local patches and distribution license. Read [the review record](DEPENDENCY-SECURITY.md).
2. Record the exact upstream version and archive recipe. Preserve the original upstream digest and a distinct digest for a modified archive. Update the version and SHA-256 together in CMake.
3. Configure an empty build directory without relying on previous extraction. Rebuild native consumers, script DLLs and any tools that share the format.
4. Run the native suite plus relevant image, archive, audio, map or script fixtures. Compare the new package against the previous one, including sidecar libraries.

## Pinned SHA-256 values

~~~text
2378A965971EAA7325DECC7B48DEEF9AB666C7FDB4C244FCD95FCE0ECDDDC6C3  fltk-release-1.3.11.tar.gz
2540302A1844AD2B2B501977ABECFA850F265F97B78F065A712AB4074A89F5B5  libpng-v1.6.59.tar.gz
5AF29BA58BBDBB7BBCEFAAECC77EC8FC413F0DB6F4C4E286C40C3E1B83174FA0  portaudio-v19.7.0.tar.gz
3A13A5BA767DC8264BC40B185E41368A80D5D5F945944D1DBAA4B2FB0099F4E5  libjpeg-turbo-3.1.3.tar.gz
B64790F94B926ACD7E8F84C5D6000A86CB43967BD1E688B03089079799C9E889  glew-2.3.1.tar.gz
95B643DA661155D79DB9DE2FCA55DAED3A8D491039829DEF246AACB3D9201C81  ogg-v1.3.6.tar.gz
270C76933D0934E42C5EE0A54A36280E2D87AF1DE3CC3E584806357E237AFD13  vorbis-v1.3.7.tar.gz
B99A0B86C0BA9360EC7E78C4F1E43B1CBDF1E6936C8FA0F6835C0CD694A495A1  zlib-v1.3.2.tar.gz
E6ACA7AEA8DE33D9C8580BCB3A0EA3EC0A7ACE4BA3F4E263AC7C7B66BC95FB4D  pthreads-2-9-1.tar.gz
E0C35771B425C32A052FFB358A2AED14219340AB850B48DC85B01939C0513A31  theora-v1.2.0.tar.gz
52129F247B26FCB5554643C9E6BBEE75C4B9717735FDBF3C6EBFF08CEE38AD37  devil-v1.8.0.tar.gz
C419B5A77ADB072BA31CC3437DF43930B120C9855A27F8B01B04DD69D15C2370  assimp-v6.0.6-spp.tar.gz
F029BEA4E52C360C750D3A805B80F9317D177241FADBC8F93845E38355D11287  angelscript-2.39.0.zip
~~~
