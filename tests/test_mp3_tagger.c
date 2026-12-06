#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "view.h"
#include "edit.h"

static void copy_file(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    FILE *out = fopen(dst, "wb");
    assert(in != NULL && out != NULL);

    unsigned char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
    {
        assert(fwrite(buf, 1, n, out) == n);
    }
    fclose(in);
    fclose(out);
}

static void test_helpers(void)
{
    assert(hasMp3Extension("song.mp3") == 1);
    assert(hasMp3Extension("SONG.MP3") == 1);
    assert(hasMp3Extension("song.wav") == 0);
    assert(hasMp3Extension("mp3") == 0);

    unsigned char raw[4] = {0x00, 0x00, 0x01, 0x2C};
    assert(toFrameSize(raw) == 300);

    char *argv_v[] = {"mp3_tag_reader", "-v", "test_song.mp3"};
    char *argv_e[] = {"mp3_tag_reader", "-e", "test_song.mp3"};
    char *argv_bad[] = {"mp3_tag_reader", "-x", "test_song.mp3"};
    assert(parseArgs(3, argv_v) == 'v');
    assert(parseArgs(3, argv_e) == 'e');
    assert(parseArgs(3, argv_bad) == 0);
    assert(parseArgs(2, argv_v) == 0);
}

static void test_view_and_edit_in_place(void)
{
    const char *tmp = "/tmp/mp3_unit_copy.mp3";
    copy_file("test_song.mp3", tmp);

    SongInfo info;
    resetSongInfo(&info);
    assert(loadSongInfo(tmp, &info) == 1);
    assert(strcmp(info.title, "something") == 0);
    assert(strcmp(info.album, "Evolve") == 0);

    SlotTable slots;
    resetSongInfo(&info);
    assert(findFrameSlots(tmp, &info, &slots) == 1);
    assert(slots.title.found == 1);
    assert(slots.artist.found == 1);

    /* Update Title within its slot size and verify persistence */
    assert(writeFrameSlot(tmp, &slots.title, "Believer") == 1);
    SongInfo updated;
    resetSongInfo(&updated);
    assert(loadSongInfo(tmp, &updated) == 1);
    assert(strcmp(updated.title, "Believer") == 0);
    assert(strcmp(updated.album, "Evolve") == 0);

    remove(tmp);
}

int main(void)
{
    test_helpers();
    test_view_and_edit_in_place();
    printf("\nAll unit tests passed!\n");
    return 0;
}
