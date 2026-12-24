#ifndef DQV_VORBIS_DECODER_H
#define DQV_VORBIS_DECODER_H
/* Ogg Vorbis decoding (stb_vorbis) for the smartphone recordings. */
typedef struct DqivVorbis DqivVorbis;
/* The data must stay alive while the decoder is open. */
DqivVorbis* dqv_vorbis_open(const unsigned char* data, int length);
void dqv_vorbis_close(DqivVorbis* decoder);
/* Decodes up to `frames` stereo frames (interleaved floats); 0 at the end. */
int dqv_vorbis_read(DqivVorbis* decoder, float* stereo, int frames);
void dqv_vorbis_seek(DqivVorbis* decoder, unsigned frame);
#endif
