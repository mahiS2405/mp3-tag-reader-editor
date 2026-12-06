
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "edit.h"

/* Marks every slot as "not found" before we scan the file, so any
 * frame that genuinely isn't present stays correctly flagged. */
static void resetSlots(SlotTable *slots)
{
    slots->title.found    = 0;
    slots->artist.found   = 0;
    slots->album.found    = 0;
    slots->year.found     = 0;
    slots->genre.found    = 0;
    slots->composer.found = 0;
}


int findFrameSlots(const char *filename, SongInfo *info, SlotTable *slots)
{
    ChunkHeader chunk;

    resetSlots(slots);

    FILE *fp = fopen(filename, "rb");
    if (fp == NULL)
    {
        printf("Error: could not open file '%s'.\n", filename);
        return 0;
    }

    if (!hasID3Tag(fp))
    {
        printf("Error: no valid ID3v2.3 tag found in '%s'.\n", filename);
        fclose(fp);
        return 0;
    }

    fseek(fp, ID3_HEADER_SIZE, SEEK_SET);

    while (readChunk(fp, &chunk))
    {
        if (chunk.size == 0)
            break;

        // Right after the 10-byte frame header, the file pointer sits
        // exactly at the start of this frame's data -- remember that spot
        long dataOffset = ftell(fp);

        if (strcmp(chunk.frameID, "TIT2") == 0)
        {
            slots->title.dataOffset = dataOffset;
            slots->title.size = chunk.size;
            slots->title.found = 1;
            readChunkValue(fp, chunk.size, info->title, BUF_SIZE);
        }
        else if (strcmp(chunk.frameID, "TPE1") == 0)
        {
            slots->artist.dataOffset = dataOffset;
            slots->artist.size = chunk.size;
            slots->artist.found = 1;
            readChunkValue(fp, chunk.size, info->artist, BUF_SIZE);
        }
        else if (strcmp(chunk.frameID, "TALB") == 0)
        {
            slots->album.dataOffset = dataOffset;
            slots->album.size = chunk.size;
            slots->album.found = 1;
            readChunkValue(fp, chunk.size, info->album, BUF_SIZE);
        }
        else if (strcmp(chunk.frameID, "TYER") == 0)
        {
            slots->year.dataOffset = dataOffset;
            slots->year.size = chunk.size;
            slots->year.found = 1;
            readChunkValue(fp, chunk.size, info->year, BUF_SIZE);
        }
        else if (strcmp(chunk.frameID, "TCON") == 0)
        {
            slots->genre.dataOffset = dataOffset;
            slots->genre.size = chunk.size;
            slots->genre.found = 1;
            readChunkValue(fp, chunk.size, info->genre, BUF_SIZE);
        }
        else if (strcmp(chunk.frameID, "TCOM") == 0)
        {
            slots->composer.dataOffset = dataOffset;
            slots->composer.size = chunk.size;
            slots->composer.found = 1;
            readChunkValue(fp, chunk.size, info->composer, BUF_SIZE);
        }
        else
        {
            skipChunk(fp, chunk.size);
        }
    }

    fclose(fp);

    return 1;
}

int writeFrameSlot(const char *filename, FrameSlot *slot, const char *newValue)
{
    // Can't edit a frame that was never found in the file
    if (slot == NULL || !slot->found)
        return 0;

    // A frame with zero data size has no room to store anything
    if (slot->size == 0)
        return 0;

    // Open in "rb+" -- read AND write, without erasing the existing file
    FILE *fp = fopen(filename, "rb+");
    if (fp == NULL)
    {
        printf("Error: could not open '%s' for editing.\n", filename);
        return 0;
    }

    // Build the replacement frame data in memory first, exactly slot->size bytes
    unsigned char *buffer = (unsigned char *)malloc(slot->size);
    if (buffer == NULL)
    {
        printf("Error: not enough memory to prepare the update.\n");
        fclose(fp);
        return 0;
    }

    // Keep the same text-encoding byte as before (0x00 = ISO-8859-1)
    buffer[0] = 0x00;

    unsigned int maxTextLen = slot->size - 1;
    unsigned int newLen = (unsigned int)strlen(newValue);

    if (newLen > maxTextLen)
    {
        printf("Note: the new value is too long for this tag (max %u characters) and will be truncated.\n", maxTextLen);
        newLen = maxTextLen;
    }

    memcpy(buffer + 1, newValue, newLen);

    // Fill any leftover space with null bytes so the string ends cleanly
    // and no old characters are left behind after a shorter replacement
    for (unsigned int i = 1 + newLen; i < slot->size; i++)
    {
        buffer[i] = '\0';
    }

    // Jump straight to this frame's data and overwrite it
    int writeOk = 1;
    if (fseek(fp, slot->dataOffset, SEEK_SET) != 0 ||
        fwrite(buffer, 1, slot->size, fp) != slot->size)
    {
        writeOk = 0;
    }

    free(buffer);
    fclose(fp);

    return writeOk;
}
