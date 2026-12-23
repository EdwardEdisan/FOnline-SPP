#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <theora/theoraenc.h>
#include <theora/theoradec.h>
#include <vorbis/vorbisfile.h>
#include <cstdio>
#include <cstring>

static bool model()
{
    const char mesh[] = "xof 0303txt 0032\nMesh Triangle {\n3;\n0;0;0;,1;0;0;,0;1;0;;\n1;\n3;0,1,2;;\n}\n";
    const aiScene* scene = aiImportFileFromMemory(mesh, sizeof(mesh)-1,
        aiProcess_Triangulate | aiProcess_GenNormals, "x");
    if (!scene) {
        std::puts(aiGetErrorString());
        return false;
    }
    bool ok = scene->mNumMeshes == 1 && scene->mMeshes[0]->mNumVertices == 3 &&
              scene->mMeshes[0]->mNumFaces == 1 && scene->mMeshes[0]->HasNormals();
    aiReleaseImport(scene);
    return ok;
}

static bool audio(const char* path)
{
    OggVorbis_File stream = {};
    if (ov_fopen(path, &stream) < 0) return false;
    char pcm[4096];
    int link = 0;
    long bytes = ov_read(&stream, pcm, sizeof(pcm), 0, 2, 1, &link);
    ov_clear(&stream);
    return bytes > 0;
}

static bool video()
{
    th_info info, decoded;
    th_info_init(&info);
    th_info_init(&decoded);
    info.frame_width = info.pic_width = info.frame_height = info.pic_height = 16;
    info.fps_numerator = 25;
    info.fps_denominator = 1;
    info.pixel_fmt = TH_PF_420;
    info.quality = 40;
    th_enc_ctx* enc = th_encode_alloc(&info);
    th_comment comment, received;
    th_comment_init(&comment);
    th_comment_init(&received);
    th_setup_info* setup = nullptr;
    ogg_packet packet = {};
    int headers = 0;
    while (enc && th_encode_flushheader(enc, &comment, &packet) > 0) {
        if (th_decode_headerin(&decoded, &received, &setup, &packet) <= 0) break;
        ++headers;
    }
    th_dec_ctx* dec = headers == 3 ? th_decode_alloc(&decoded, setup) : nullptr;
    unsigned char y[256], uv[64];
    std::memset(y, 80, sizeof(y));
    std::memset(uv, 128, sizeof(uv));
    th_ycbcr_buffer frame = {{16,16,16,y},{8,8,8,uv},{8,8,8,uv}}, output = {};
    bool ok = dec && th_encode_ycbcr_in(enc, frame) == 0 &&
              th_encode_packetout(enc, 1, &packet) > 0 &&
              th_decode_packetin(dec, &packet, nullptr) == 0 &&
              th_decode_ycbcr_out(dec, output) == 0 && output[0].width == 16 &&
              output[0].data[0] >= 76 && output[0].data[0] <= 84;
    if (dec) th_decode_free(dec);
    if (setup) th_setup_free(setup);
    if (enc) th_encode_free(enc);
    th_comment_clear(&comment);
    th_comment_clear(&received);
    th_info_clear(&info);
    th_info_clear(&decoded);
    return ok;
}

int main(int argc, char** argv)
{
    bool m = model(), a = argc == 2 && audio(argv[1]), v = video();
    std::printf("Assimp X=%d, Vorbis PCM=%d, Theora frame=%d\n", m, a, v);
    return m && a && v ? 0 : 1;
}
