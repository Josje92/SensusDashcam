// Desktop software decoder probe. Write one raw I420 picture for comparison.
#include <cstdio>
#include <vector>
#include <libde265/de265.h>

static bool decode(de265_decoder_context *decoder, const std::vector<unsigned char>& input) {
    if (de265_push_data(decoder, input.data(), input.size(), 0, nullptr) != DE265_OK ||
        de265_flush_data(decoder) != DE265_OK) return false;

    int more = 1;
    while (more) {
        if (de265_decode(decoder, &more) != DE265_OK) return false;
        const auto *picture = de265_get_next_picture(decoder);
        if (!picture) continue;
        if (de265_get_chroma_format(picture) != de265_chroma_420) return false;
        for (int channel = 0; channel < 3; ++channel) {
            if (de265_get_bits_per_pixel(picture, channel) != 8) return false;
            int stride;
            auto row = de265_get_image_plane(picture, channel, &stride);
            const size_t width = de265_get_image_width(picture, channel);
            for (int y = 0; y < de265_get_image_height(picture, channel); ++y) {
                if (fwrite(row, 1, width, stdout) != width) return false;
                row += stride;
            }
        }
        return fflush(stdout) == 0;
    }
    return false;
}

int main() {
    std::vector<unsigned char> input(2 * 1024 * 1024);
    input.resize(fread(input.data(), 1, input.size(), stdin));
    if (input.empty() || ferror(stdin) || getchar() != EOF) return 1;
    auto decoder = de265_new_decoder();
    if (!decoder) return 1;
    bool ok = decode(decoder, input);
    de265_free_decoder(decoder);
    return ok ? 0 : 1;
}
