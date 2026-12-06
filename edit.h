
#ifndef EDIT_H
#define EDIT_H

#include "view.h"

/* Remembers WHERE one frame's data lives in the file, so we can
 * write a new value back to that exact spot later. */
typedef struct {
    long dataOffset;    // byte offset where this frame's data begins
    unsigned int size;  // original size of the frame's data (never resized)
    int found;          // 1 if this frame exists in the file, 0 otherwise
} FrameSlot;

/* One FrameSlot per editable tag field. */
typedef struct {
    FrameSlot title;
    FrameSlot artist;
    FrameSlot album;
    FrameSlot year;
    FrameSlot genre;
    FrameSlot composer;
} SlotTable;


int findFrameSlots(const char *filename, SongInfo *info, SlotTable *slots);


int writeFrameSlot(const char *filename, FrameSlot *slot, const char *newValue);

#endif
