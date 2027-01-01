// macOS playback benchmark. Read Annex B on stdin, print one digest per frame.
#include <cstdio>
#include <CommonCrypto/CommonDigest.h>
#include <libde265/de265.h>

static bool drain(de265_decoder_context *decoder, bool eof) {
    int more = 1;
    while (more) {
        auto result = de265_decode(decoder, &more);
        if (!eof && result == DE265_ERROR_WAITING_FOR_INPUT_DATA) return true;
        if (result != DE265_OK) {
            fprintf(stderr, "%s\n", de265_get_error_text(result));
            return false;
        }
        while (auto image = de265_get_next_picture(decoder)) {
            if (de265_get_chroma_format(image) != de265_chroma_420) return false;
            CC_MD5_CTX digest;
            CC_MD5_Init(&digest);
            for (int c = 0; c < 3; ++c) {
                if (de265_get_bits_per_pixel(image, c) != 8) return false;
                int stride;
                auto row = de265_get_image_plane(image, c, &stride);
                int width = de265_get_image_width(image, c);
                for (int y = 0; y < de265_get_image_height(image, c); ++y) {
                    CC_MD5_Update(&digest, row, width);
                    row += stride;
                }
            }
            unsigned char hash[CC_MD5_DIGEST_LENGTH];
            CC_MD5_Final(hash, &digest);
            for (auto byte : hash) printf("%02x", byte);
            puts("");
        }
    }
    return true;
}

int main() {
    auto decoder = de265_new_decoder();
    if (!decoder) return 1;
    unsigned char buffer[32768];
    bool ok = true;
    while (auto n = fread(buffer, 1, sizeof buffer, stdin)) {
        if (de265_push_data(decoder, buffer, n, 0, nullptr) != DE265_OK ||
            !drain(decoder, false)) {
            ok = false;
            break;
        }
    }
    ok = ok && !ferror(stdin) && de265_flush_data(decoder) == DE265_OK && drain(decoder, true);
    de265_free_decoder(decoder);
    return ok ? 0 : 1;
}
