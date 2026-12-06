

#ifndef VIEW_H
#define VIEW_H

#include <stdio.h>

#define BUF_SIZE 512        // buffer size used for every text field we read
#define ID3_HEADER_SIZE 10  // an ID3v2 header is always exactly 10 bytes

/* Holds one frame's 4-character ID (e.g. "TIT2") and how many bytes
 * of data follow it. Filled in by readChunk(). */
typedef struct {
    char frameID[5];     // 4-byte ID + null terminator
    unsigned int size;   // size of the frame's data, in bytes
} ChunkHeader;

/* Holds the six tag values we care about, once extracted from the file. */
typedef struct {
    char title[BUF_SIZE];
    char artist[BUF_SIZE];
    char album[BUF_SIZE];
    char year[BUF_SIZE];
    char genre[BUF_SIZE];
    char composer[BUF_SIZE];
} SongInfo;

char parseArgs(int argc, char *argv[]);

int hasMp3Extension(const char *filename);

void resetSongInfo(SongInfo *info);

int hasID3Tag(FILE *fp);


unsigned int toFrameSize(unsigned char *bytes);

int readChunk(FILE *fp, ChunkHeader *chunk);


void readChunkValue(FILE *fp, unsigned int size, char *buffer, int bufLen);

void skipChunk(FILE *fp, unsigned int size);


int loadSongInfo(const char *filename, SongInfo *info);

void printSongInfo(const SongInfo *info);

#endif
