#include "main/sound/SoundPlayer.hpp"

SoundPlayer g_SoundPlayer;

THUMB SoundPlayer::SoundPlayer() : enable_(0)
{
    bgmVolumeSys_ = 0x7f;
    bgmVolume_ = 0x7f;
    seVolumeSys_ = 0x7f;
    seVolume_ = 0x7f;
}

THUMB SoundPlayer::~SoundPlayer()
{
}

THUMB void SoundPlayer::init()
{
    enable_ = 1;
    strm_.init();
    for (int i = 0; i < 3; i++) {
        bgmHandle_[i].init(-1);
    }
    for (int i = 0; i < 8; i++) {
        seHandle_[i].init(-1);
    }
}

THUMB void SoundPlayer::loadBgm(int bgm, int sub)
{
    if (enable_) {
        g_NnsSound.loadBgm(bgm, sub);
    }
}

THUMB void SoundPlayer::preload(int a, int b)
{
    if (enable_) {
        g_NnsSound.preload(a, b);
    }
}

THUMB void SoundPlayer::playBgm(int player, int bgm, int sub)
{
    if (!enable_) {
        return;
    }
    if (isBgmPlaying(bgm)) {
        stopBgm(0, 30);
    }
    bgm_ = bgm;
    bgmHandle_[player].playBgm(bgm, sub);
}

THUMB void SoundPlayer::stopBgm(int player, int fade)
{
    if (enable_) {
        bgmHandle_[player].stopBgm(fade);
    }
}

THUMB void SoundPlayer::stopAllBgm(int player, int fade)
{
    if (enable_) {
        bgmHandle_[player].stopAll(fade);
    }
}

THUMB int SoundPlayer::isBgmPlaying(int player)
{
#ifdef DQV_NATIVE
    // playBgm passes the music number here: past the three players,
    // the DS reads whatever memory follows; nothing plays there on the PC.
    if (player < 0 || player >= 3) {
        return 0;
    }
#endif
    return bgmHandle_[player].isBgmPlaying();
}

THUMB int SoundPlayer::isBgmStopped(int player)
{
    return bgmHandle_[player].isBgmStopped();
}

THUMB void SoundPlayer::pauseBgm(int player, int pause)
{
    bgmHandle_[player].setPause(pause);
}

THUMB void SoundPlayer::setBgmVolumeSys(int volume)
{
    bgmVolumeSys_ = volume;
    applyBgmVolume();
}

THUMB void SoundPlayer::setBgmVolume(int volume)
{
    bgmVolume_ = volume;
    applyBgmVolume();
}

THUMB int SoundPlayer::getBgmVolume()
{
    return bgmVolume_;
}

THUMB void SoundPlayer::setSeVolumeSys(int volume)
{
    seVolumeSys_ = volume;
    applySeVolume();
}

THUMB void SoundPlayer::applyBgmVolume()
{
    int volume = bgmVolumeSys_ * bgmVolume_ / 127;
    for (int i = 0; i < 3; i++) {
        bgmHandle_[i].setVolume(volume);
    }
}

THUMB void SoundPlayer::applySeVolume()
{
    int volume = seVolumeSys_ * seVolume_ / 127;
    for (int i = 0; i < 8; i++) {
        seHandle_[i].setVolume(volume);
    }
}

THUMB void SoundPlayer::applySeHandleVolume(int index)
{
    seHandle_[index].setVolume(seVolumeSys_ * seVolume_ / 127);
}

THUMB int SoundPlayer::playSe(int seqArc, int index)
{
    if (!enable_) {
        return -1;
    }
    int ret = 0;
    for (int i = 0; i < 8; i++) {
        if (seHandle_[i].isSe(-1, -1)) {
            ret = i;
            seHandle_[i].playSe(seqArc, index);
            applySeHandleVolume(i);
            break;
        }
    }
    return ret;
}

THUMB void SoundPlayer::stopSeHandle(int index, int fade)
{
    if (enable_) {
        seHandle_[index].stopSe(fade);
    }
}

THUMB void SoundPlayer::stopSe(int seqArc, int index, int fade)
{
    if (!enable_) {
        return;
    }
    for (int i = 0; i < 8; i++) {
        if (seHandle_[i].isSe(seqArc, index)) {
            seHandle_[i].stopSe(fade);
        }
    }
}

THUMB void SoundPlayer::stopAllSe(int fade)
{
    if (!enable_) {
        return;
    }
    for (int i = 0; i < 8; i++) {
        seHandle_[i].stopSe(fade);
    }
}

THUMB void SoundPlayer::playStrm(int no)
{
    if (enable_) {
        strm_.play(no);
    }
}

THUMB void SoundPlayer::stopStrm(int value)
{
    if (enable_) {
        strm_.stop(value);
    }
}

THUMB int SoundPlayer::isStrmPlaying()
{
    return strm_.isPlaying();
}

THUMB void SoundPlayer::updateSe()
{
    for (int i = 0; i < 8; i++) {
        if (seHandle_[i].sePlaying_) {
            seHandle_[i].sePlaying_ = 0;
        } else if (!seHandle_[i].isSePlaying()) {
            seHandle_[i].stopSe(5);
        }
    }
}
