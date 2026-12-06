/*
===============================================================================
                        Project 3: MP3 Tag Reader
===============================================================================
 
Title       : MP3 Tag Reader & Editor
 
Description :
    MP3 Tag Reader is a console-based metadata management application
    developed in C language. It allows users to view and edit the ID3v2.3
    tag information embedded in an MP3 file directly, by reading and
    writing the file in binary mode. Edited values are written back into
    the exact same location in the file, so no other part of the file is
    disturbed.
 
Features :
    1. View Mode (-v)
       - Reads and displays Title, Artist, Album, Year, Genre, and
         Composer from an MP3 file's ID3v2.3 tag.
 
    2. Edit Mode (-e)
       - Displays current tag values before editing.
       - Lets the user choose one tag at a time to update.
       - Writes the new value back into the file in place.
 
    3. ID3v2.3 Tag Parsing
       - Validates the "ID3" identifier and tag version.
       - Reads frame headers and walks each frame (TIT2, TPE1, TALB,
         TYER, TCON, TCOM) until the tag ends.
 
    4. Input Validation
       - Confirms the correct number of command-line arguments.
       - Confirms the mode flag is either -v or -e.
       - Confirms the filename ends in ".mp3" (case-insensitive).
 
    5. Safe In-Place Editing
       - Frame size on disk is never changed.
       - New values are truncated if too long, or null-padded if
         shorter, so surrounding frames are never shifted.
 
    6. File Handling
       - Reads and writes the target .mp3 file directly in binary mode.
       - Re-reads the file after an edit to confirm the change was saved.
 
 
Author  : Mahesh Sindam
===============================================================================
*/

#include <stdio.h>
#include <string.h>
#include "view.h"
#include "edit.h"

/* View mode: just load the tags from the file and print them. */
static int runViewMode(const char *filename)
{
    SongInfo info;
    resetSongInfo(&info);

    if (!loadSongInfo(filename, &info))
    {
        return 0; // loadSongInfo already printed the error
    }

    printSongInfo(&info);
    return 1;
}

/* Edit mode: show the current tags, ask which one to change, read
 * the new value, and write it back into the file. */
static int runEditMode(const char *filename)
{
    SongInfo info;
    SlotTable slots;
    resetSongInfo(&info);

    // Read the current values AND remember where each frame lives in the file
    if (!findFrameSlots(filename, &info, &slots))
    {
        return 0; // findFrameSlots already printed the error
    }

    printf("\nCurrent tag values:\n");
    printSongInfo(&info);

    // Only one tag can be edited at a time
    printf("\nWhich tag would you like to edit?\n");
    printf("1. Title\n");
    printf("2. Artist\n");
    printf("3. Album\n");
    printf("4. Year\n");
    printf("5. Genre\n");
    printf("6. Composer\n");
    printf("Enter your choice (1-6): ");

    int choice;
    if (scanf("%d", &choice) != 1)
    {
        printf("Error: that's not a valid number. Please enter a choice from 1 to 6.\n");
        return 0;
    }
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF); // consume leftover input on the line

    FrameSlot *target = NULL;   // which frame's location we'll edit
    const char *fieldName = NULL; // just for friendly messages

    switch (choice)
    {
    case 1:
        target = &slots.title;
        fieldName = "Title";
        break;
    case 2:
        target = &slots.artist;
        fieldName = "Artist";
        break;
    case 3:
        target = &slots.album;
        fieldName = "Album";
        break;
    case 4:
        target = &slots.year;
        fieldName = "Year";
        break;
    case 5:
        target = &slots.genre;
        fieldName = "Genre";
        break;
    case 6:
        target = &slots.composer;
        fieldName = "Composer";
        break;
    default:
        printf("Error: %d is not a valid choice. Please enter a number from 1 to 6.\n", choice);
        return 0;
    }

    // Some files might not have this frame at all -- can't edit what isn't there
    if (!target->found)
    {
        printf("Error: the '%s' tag does not exist in this file, so it can't be edited.\n", fieldName);
        return 0;
    }

    // Ask for the replacement value
    char newValue[BUF_SIZE];
    printf("Enter the new value for %s: ", fieldName);
    if (fgets(newValue, BUF_SIZE, stdin) == NULL)
    {
        printf("Error: failed to read new value.\n");
        return 0;
    }
    newValue[strcspn(newValue, "\n")] = '\0'; // strip the trailing newline fgets keeps

    // Write the new value back into the exact spot in the file
    if (!writeFrameSlot(filename, target, newValue))
    {
        printf("Error: could not update the '%s' tag.\n", fieldName);
        return 0;
    }

    printf("\n'%s' updated successfully!\n", fieldName);

    // Re-read the file fresh to prove the change was actually saved
    SongInfo updatedInfo;
    resetSongInfo(&updatedInfo);
    if (loadSongInfo(filename, &updatedInfo))
    {
        printf("\nUpdated tag values:\n");
        printSongInfo(&updatedInfo);
    }
    return 1;
}

int main(int argc, char *argv[])
{
    /*
    argc  3
    argv[0]  "./mp3_tag_reader"
    argv[1]  "-v" or "-e"   -- -v to view, -e to edit
    argv[2]  "song.mp3"     -- audio file name, .mp3 only
    */

    // Step 1: Validate argument count and check mode flag (-v / -e)
    char mode = parseArgs(argc, argv);
    if (mode == 0)
    {
        return 1; // parseArgs already printed the error
    }

    // Step 2: Validate that the file has a .mp3 extension
    if (!hasMp3Extension(argv[2]))
    {
        printf("Error: '%s' is not a valid .mp3 file.\n", argv[2]);
        printf("Please provide a filename that ends with '.mp3' (e.g. song.mp3).\n");
        return 1;
    }

    // Step 3: Branch based on mode
    if (mode == 'v')
    {
        if (!runViewMode(argv[2]))
            return 1;
    }
    else if (mode == 'e')
    {
        if (!runEditMode(argv[2]))
            return 1;
    }

    return 0;
}
