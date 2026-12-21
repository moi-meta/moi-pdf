/* Build-time only. Record HarfBuzz forms for the reviewed Vazirmatn font.
   No native runtime dependency or system font lookup in the application. */
#include <stdio.h>
#include <stdlib.h>
#include <hb.h>
#include <hb-ot.h>
#include <unicode/uchar.h>

static void u16(FILE *f, int n) {
    if (n < 0 || n > 65535) abort();
    fputc(n >> 8, f);
    fputc(n & 255, f);
}

int main(int argc, char **argv) {
    if (argc != 3) return 1;
    hb_blob_t *blob = hb_blob_create_from_file_or_fail(argv[1]);
    if (!blob) return 1;
    hb_face_t *face = hb_face_create(blob, 0);
    hb_font_t *font = hb_font_create(face);
    hb_ot_font_set_funcs(font);
    hb_font_set_scale(font, 1000, 1000);
    FILE *out = fopen(argv[2], "wb");
    if (!out) return 1;
    fwrite("VM01", 1, 4, out);
    u16(out, hb_face_get_glyph_count(face));
    for (unsigned c = 32; c <= 0x22ff; c++) {
        if (c > 255 && !(c >= 0x600 && c <= 0x6ff) &&
            !(c >= 0x2000 && c <= 0x22ff) && c != 0x3a9 && c != 0x3bc) continue;
        hb_codepoint_t gid;
        unsigned source = c == 0x3a9 ? 0x2126 : c == 0x3bc ? 0xb5 : c;
        if (c == 0x200c) {
            /* Preserve a non-joining boundary without advancing the pen. */
            if (!hb_font_get_nominal_glyph(font, 32, &gid)) return 1;
            u16(out, c);
            u16(out, 1);
            for (int i = 0; i < 4; i++) { u16(out, gid); u16(out, 0); }
            continue;
        }
        if (!hb_font_get_nominal_glyph(font, source, &gid)) continue;
        int jt = u_getIntPropertyValue(c, UCHAR_JOINING_TYPE);
        int dir = u_charDirection(c);
        if (!u_isprint(c) || jt == U_JT_TRANSPARENT ||
            dir == U_DIR_NON_SPACING_MARK || u_charType(c) == U_FORMAT_CHAR) continue;
        int join = (jt == U_JT_DUAL_JOINING || jt == U_JT_JOIN_CAUSING) ? 3 :
                   jt == U_JT_RIGHT_JOINING ? 1 : jt == U_JT_LEFT_JOINING ? 2 : 0;
        int rtl = dir == U_RIGHT_TO_LEFT_ARABIC || dir == U_RIGHT_TO_LEFT;
        int type = rtl ? 1 : dir == U_LEFT_TO_RIGHT ? 2 :
                   dir == U_EUROPEAN_NUMBER || dir == U_ARABIC_NUMBER ? 3 : 0;
        u16(out, c);
        fputc(join, out);
        fputc(type, out);
        for (int form = 0; form < 4; form++) {
            hb_buffer_t *b = hb_buffer_create();
            hb_buffer_set_direction(b, rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
            hb_buffer_set_script(b, rtl ? HB_SCRIPT_ARABIC : HB_SCRIPT_LATIN);
            hb_buffer_set_language(b, hb_language_from_string(rtl ? "fa" : "en", -1));
            hb_buffer_set_flags(b, HB_BUFFER_FLAG_REMOVE_DEFAULT_IGNORABLES);
            hb_buffer_set_content_type(b, HB_BUFFER_CONTENT_TYPE_UNICODE);
            if (form & join & 1) hb_buffer_add(b, 0x200d, 0);
            hb_buffer_add(b, source, 1);
            if (form & join & 2) hb_buffer_add(b, 0x200d, 2);
            hb_shape(font, b, NULL, 0);
            unsigned n;
            hb_glyph_info_t *g = hb_buffer_get_glyph_infos(b, &n);
            if (n != 1 || !g[0].codepoint) {
                fprintf(stderr, "Unexpected glyph count for U+%04X\n", c);
                return 1;
            }
            u16(out, g[0].codepoint);
            u16(out, hb_font_get_glyph_h_advance(font, g[0].codepoint));
            hb_buffer_destroy(b);
        }
    }
    hb_font_destroy(font);
    hb_face_destroy(face);
    hb_blob_destroy(blob);
    return fclose(out) != 0;
}
