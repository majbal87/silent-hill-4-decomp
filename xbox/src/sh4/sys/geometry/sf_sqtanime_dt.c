/* sh4/sys/geometry/sf_sqtanime_dt.c: cuts a demo's animation file, which comes from the disc in pieces, into its head and its frames
   (see sf_geometry.h). There is one set of buffers for all: only one file can be read at a time. */
#include <string.h>
#include "sf_geometry.h"

#define BUFFER_SIZE 0x2600
static int frames_buffer[SF_SQT_FRAME_MAX][BUFFER_SIZE / 4];
static int header_buffer[BUFFER_SIZE / 4];

// XBOX 0x0015c180 PC 0x00560aa0
void sfSqtAnimeDataControlConstruct(sfSqtAnimeDataControl *data_ctrl)
{
    data_ctrl->header_buffer = (sfSqtHeader *)header_buffer;
    data_ctrl->frames_buffer[0] = (sfSqtFrame *)frames_buffer[0];
    data_ctrl->frames_buffer[1] = (sfSqtFrame *)frames_buffer[1];
    data_ctrl->frames_buffer[2] = (sfSqtFrame *)frames_buffer[2];
}

/* the first piece holds the whole head */
// XBOX 0x0015c1a0 PC 0x00560ac0
static void sfSqtAnimeDataControlSetHeader(sfSqtAnimeDataControl *data_ctrl)
{
    sfSqtHeader *top_header = data_ctrl->current_ptr;
    int header_size = top_header->offset_to_frames;
    int i;

    data_ctrl->read_buffer = 0;
    data_ctrl->current_buffer = 0;
    for (i = 0; i < SF_SQT_FRAME_MAX; i++) data_ctrl->frame_ready[i] = 0;
    memcpy(data_ctrl->header_buffer, data_ctrl->current_ptr, header_size);
    data_ctrl->header_ready = 1;
    data_ctrl->current_ptr = (char *)data_ctrl->current_ptr + header_size;
    data_ctrl->left_data -= header_size;
    data_ctrl->left_to_read = top_header->frame_data_size;
}

/* fills frames until the piece is used up or all buffers are full */
// XBOX 0x0015c200 PC 0x00560b20
static void sfSqtAnimeDataControlSetFrames(sfSqtAnimeDataControl *data_ctrl)
{
    sfSqtHeader *top_header = data_ctrl->header_buffer;
    int read_data_size;
    int n;
    char *set_buffer;

    while (data_ctrl->left_data) {
        n = data_ctrl->read_buffer;
        set_buffer = (char *)data_ctrl->frames_buffer[n];
        if (data_ctrl->frame_ready[n]) break;
        if (data_ctrl->left_data >= data_ctrl->left_to_read) {
            set_buffer += data_ctrl->header_buffer->frame_data_size - data_ctrl->left_to_read;
            memcpy(set_buffer, data_ctrl->current_ptr, data_ctrl->left_to_read);
            data_ctrl->left_data -= data_ctrl->left_to_read;
            read_data_size = data_ctrl->left_to_read;
            data_ctrl->frame_ready[n] = 1;
            data_ctrl->left_to_read = top_header->frame_data_size;
            data_ctrl->read_buffer = (data_ctrl->read_buffer + 1) % SF_SQT_FRAME_MAX;
        } else {
            memcpy(set_buffer, data_ctrl->current_ptr, data_ctrl->left_data);
            data_ctrl->left_to_read -= data_ctrl->left_data;
            read_data_size = data_ctrl->left_to_read;        /* not what was read; it does no harm: the piece is used up */
            data_ctrl->left_data = 0;
        }
        data_ctrl->current_ptr = (char *)data_ctrl->current_ptr + read_data_size;
    }
}

// XBOX 0x0015c2b0 PC 0x00560bd0
int sfSqtAnimeDataControlSetData(sfSqtAnimeDataControl *data_ctrl, void *data_addr, int data_size)
{
    if (data_ctrl->left_data) return 0;
    data_ctrl->current_ptr = data_addr;
    data_ctrl->left_data = data_size;
    if (!data_ctrl->header_ready) sfSqtAnimeDataControlSetHeader(data_ctrl);
    sfSqtAnimeDataControlSetFrames(data_ctrl);
    return 1;
}

// XBOX 0x0015c2f0 PC 0x00560c10
int sfSqtAnimeDataControlNeedNext(sfSqtAnimeDataControl *data_ctrl) { return data_ctrl->left_data == 0; }

// XBOX 0x0015c300 PC 0x00560c20
sfSqtHeader *sfSqtAnimeDataControlGetHeader(sfSqtAnimeDataControl *data_ctrl)
{
    if (!data_ctrl->header_ready) return 0;
    return data_ctrl->header_buffer;
}

// XBOX 0x0015c320 PC 0x00560c40
sfSqtFrame *sfSqtAnimeDataControlGetFrame(sfSqtAnimeDataControl *data_ctrl, int offset)
{
    int n;
    if (offset >= SF_SQT_FRAME_MAX) return 0;
    n = (data_ctrl->current_buffer + offset) % SF_SQT_FRAME_MAX;
    if (!data_ctrl->frame_ready[n]) return 0;
    return data_ctrl->frames_buffer[n];
}

// XBOX 0x0015c350 PC 0x00560c70
void sfSqtAnimeDataControlDiscardCurrent(sfSqtAnimeDataControl *data_ctrl)
{
    int current = data_ctrl->current_buffer;
    data_ctrl->frame_ready[current] = 0;
    data_ctrl->current_buffer = (current + 1) % SF_SQT_FRAME_MAX;
    sfSqtAnimeDataControlSetFrames(data_ctrl);
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
