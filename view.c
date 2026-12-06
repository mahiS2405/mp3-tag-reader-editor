

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "view.h"

/* Step 1 of validation: makes sure the user passed exactly
 * "program -v/-e filename" and that the flag is one we recognize. */
char parseArgs(int argc, char *argv[])
{
    if (argc != 3)
    {
        printf("Usage: %s -v/-e <filename.mp3>\n", argv[0]);
        printf("  -v  View the tags in the file\n");
        printf("  -e  Edit a tag in the file\n");
        return 0;
    }

    if (strcmp(argv[1], "-v") == 0)
    {
        return 'v';
    }
    else if (strcmp(argv[1], "-e") == 0)
    {
        return 'e';
    }
    else
    {
        printf("Error: '%s' is not a recognized option.\n", argv[1]);
        printf("Usage: %s -v/-e <filename.mp3>\n", argv[0]);
        return 0;
    }
}

/* Step 2 of validation: does the filename end in ".mp3"?
 * Compared case-insensitively so "Song.MP3" is accepted too. */
int hasMp3Extension(const char *filename)
{
    int len = strlen(filename);
    if (len < 4)
    {
        return 0;
    }

    // Point at the last 4 characters of the filename, e.g. ".mp3"
    const char *extension = filename + (len - 4);

    for (int i = 0; extension[i] != '\0'; i++)
    {
        if (tolower((unsigned char)extension[i]) != ".mp3"[i])
        {
            return 0;
        }
    }

    return 1;
}

/* Sets every tag field to "Not Found" as a default, so if a frame is
 * missing from the file we still have something sensible to print. */
void resetSongInfo(SongInfo *info)
{
    strcpy(info->title, "Not Found");
    strcpy(info->artist, "Not Found");
    strcpy(info->album, "Not Found");
    strcpy(info->year, "Not Found");
    strcpy(info->genre, "Not Found");
    strcpy(info->composer, "Not Found");
}

int hasID3Tag(FILE *fp)
{
    unsigned char header[5]; // "ID3" + major version + minor version
    fseek(fp, 0, SEEK_SET);
    if (fread(header, 1, 5, fp) != 5)
        return 0;
    if (memcmp(header, "ID3", 3) != 0)
        return 0;
    if (header[3] != 3)
    {
        printf("Warning: this file uses ID3v2.%d, but this tool expects ID3v2.3.\n", header[3]);
        printf("Some tag values may be read incorrectly.\n");
    }
    return 1;
}

unsigned int toFrameSize(unsigned char *bytes)
{
    return ((unsigned int)bytes[0] << 24) |
           ((unsigned int)bytes[1] << 16) |
           ((unsigned int)bytes[2] << 8)  |
           (unsigned int)bytes[3];
}


int readChunk(FILE *fp, ChunkHeader *chunk)
{
    unsigned char idBuf[4];
    unsigned char sizeBuf[4];
    unsigned char flagBuf[2];

    if (fread(idBuf, 1, 4, fp) != 4)
        return 0;

    memcpy(chunk->frameID, idBuf, 4);
    chunk->frameID[4] = '\0';

    if (fread(sizeBuf, 1, 4, fp) != 4)
        return 0;

    chunk->size = toFrameSize(sizeBuf);

    if (fread(flagBuf, 1, 2, fp) != 2) // flags aren't used, just read past them
        return 0;

    return 1;
}


void readChunkValue(FILE *fp, unsigned int size, char *buffer, int bufLen)
{
    unsigned int readSize = size;

    // Never let the frame size overflow our buffer
    if (readSize >= (unsigned int)bufLen)
        readSize = bufLen - 1;

    size_t actuallyRead = fread(buffer, 1, readSize, fp);
    buffer[actuallyRead] = '\0';

    if (actuallyRead > 0 && (buffer[0] == 0x00 || buffer[0] == 0x01))
    {
        memmove(buffer, buffer + 1, actuallyRead - 1);
        buffer[actuallyRead - 1] = '\0';
    }

    // If we capped the read short of the true frame size, skip the leftover bytes
    if (size > readSize)
    {
        fseek(fp, (long)(size - readSize), SEEK_CUR);
    }
}

/* Moves past a frame we're not interested in, without reading it
 * into memory at all. */
void skipChunk(FILE *fp, unsigned int size)
{
    fseek(fp, size, SEEK_CUR);
}


int loadSongInfo(const char *filename, SongInfo *info)
{
    ChunkHeader chunk;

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

    // Skip past the 10-byte ID3 header to reach the first frame
    fseek(fp, ID3_HEADER_SIZE, SEEK_SET);

    while (readChunk(fp, &chunk))
    {
        if (chunk.size == 0)
            break;

        // TIT2 = song title
        if (strcmp(chunk.frameID, "TIT2") == 0)
        {
            readChunkValue(fp, chunk.size, info->title, BUF_SIZE);
        }
        // TPE1 = lead artist/performer
        else if (strcmp(chunk.frameID, "TPE1") == 0)
        {
            readChunkValue(fp, chunk.size, info->artist, BUF_SIZE);
        }
        // TALB = album/movie/show title
        else if (strcmp(chunk.frameID, "TALB") == 0)
        {
            readChunkValue(fp, chunk.size, info->album, BUF_SIZE);
        }
        // TYER = year of release
        else if (strcmp(chunk.frameID, "TYER") == 0)
        {
            readChunkValue(fp, chunk.size, info->year, BUF_SIZE);
        }
        // TCON = content type / genre
        else if (strcmp(chunk.frameID, "TCON") == 0)
        {
            readChunkValue(fp, chunk.size, info->genre, BUF_SIZE);
        }
        // TCOM = composer
        else if (strcmp(chunk.frameID, "TCOM") == 0)
        {
            readChunkValue(fp, chunk.size, info->composer, BUF_SIZE);
        }
        // Any other frame (e.g. album art, comments) -- we don't need it
        else
        {
            skipChunk(fp, chunk.size);
        }
    }

    fclose(fp);

    return 1;
}

void printSongInfo(const SongInfo *info)
{
    printf("---------------- MP3 TAG DETAILS ----------------\n");
    printf("1.Title      : %s\n", info->title);
    printf("2.Artist     : %s\n", info->artist);
    printf("3.Album      : %s\n", info->album);
    printf("4.Year       : %s\n", info->year);
    printf("5.Genre      : %s\n", info->genre);
    printf("6.Composer   : %s\n", info->composer);
}
