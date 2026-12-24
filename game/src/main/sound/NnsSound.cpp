#include "main/sound/NnsSound.hpp"
#include "nnsys/snd.hpp"
#ifdef DQV_NATIVE
#include "MobileSound.hpp"

extern unsigned char* g_bgmVolumeTable;

// HD sound (optional): the smartphone recordings stand in for the DS
// sequences and stream. Every NNS call this file makes on a handle also
// reaches the recording playing there; without recordings (or with the DS
// sound chosen) the calls go to the DS sound unchanged.
namespace {
int pcBgmReference(int seqNo)
{
    // The music's own level (Sound's table, set as the BGM volume before it starts).
    return seqNo >= 0 && seqNo < 55 ? g_bgmVolumeTable[seqNo] : 0x7f;
}
int pcStartSeq(void* handle, int seqNo)
{
    if (pc::mobileSoundStart(handle, pc::mobileBgm, seqNo, 0x7f, pcBgmReference(seqNo))) {
        func_0207b504(handle, 0);
        return 1;
    }
    return func_0207ceac(handle, seqNo);
}
int pcStartSeqArc(void* handle, int seqArcNo, int index)
{
    if (seqArcNo == 0 && pc::mobileSoundStart(handle, pc::mobileEffect, index, 0x7f, 0x7f)) {
        func_0207b504(handle, 0);
        return 1;
    }
    return func_0207ced8(handle, seqArcNo, index);
}
int pcStartSeqArcEx(void* handle, int playerNo, int bankNo, int playerPrio, int seqArcNo, int index)
{
    if (seqArcNo == 0 && pc::mobileSoundStart(handle, pc::mobileEffect, index, 0x7f, 0x7f)) {
        func_0207b504(handle, 0);
        return 1;
    }
    return func_0207cf2c(handle, playerNo, bankNo, playerPrio, seqArcNo, index);
}
void pcStopSeq(void* handle, int fadeFrame)
{
    pc::mobileSoundStop(handle, fadeFrame);
    func_0207b504(handle, fadeFrame);
}
void pcPauseSeq(void* handle, int flag)
{
    pc::mobileSoundPause(handle, flag != 0);
    func_0207b510(handle, flag);
}
void pcInitHandle(void* handle)
{
    pc::mobileSoundRelease(handle);
    func_0207b51c(handle);
}
int pcCountPlayingSeq(int seqNo)
{
    return func_0207b534(seqNo) + pc::mobileSoundCount(pc::mobileBgm, seqNo);
}
void pcSetVolume(void* handle, int volume)
{
    pc::mobileSoundVolume(handle, volume);
    func_0207b568(handle, volume);
}
int pcHandlePlaying(void* handle)
{
    return pc::mobileSoundPlaying(handle) || func_0207b5e0(handle);
}
void pcStrmStart(void* handle, int no, int flag)
{
    if (pc::mobileSoundStart(handle, pc::mobileStream, no, 0x7f, 0x7f)) {
        func_0207d260(handle, 0);
        return;
    }
    func_0207d244(handle, no, flag);
}
void pcStrmStop(void* handle, int fadeFrame)
{
    pc::mobileSoundStop(handle, fadeFrame);
    func_0207d260(handle, fadeFrame);
}
void pcStrmVolume(void* handle, int volume)
{
    pc::mobileSoundVolume(handle, volume);
    func_0207d270(handle, volume);
}
void pcStrmInit(void* handle)
{
    pc::mobileSoundRelease(handle);
    func_0207d280(handle);
}
int pcStrmPosition(void* handle)
{
    if (pc::mobileSoundOwns(handle)) {
        return (int)pc::mobileSoundPosition(handle);
    }
    return func_0207d29c(handle);
}
}
#define func_0207ceac pcStartSeq
#define func_0207ced8 pcStartSeqArc
#define func_0207cf2c pcStartSeqArcEx
#define func_0207b504 pcStopSeq
#define func_0207b510 pcPauseSeq
#define func_0207b51c pcInitHandle
#define func_0207b534 pcCountPlayingSeq
#define func_0207b568 pcSetVolume
#define func_0207b5e0 pcHandlePlaying
#define func_0207d244 pcStrmStart
#define func_0207d260 pcStrmStop
#define func_0207d270 pcStrmVolume
#define func_0207d280 pcStrmInit
#define func_0207d29c pcStrmPosition
#endif

int g_NnsSoundUnused[2];
int g_BgmInitVolume = 0x7f;

THUMB SoundHandle::SoundHandle()
{
    volumeSys_ = 0x7f;
    volume_ = 0x7f;
    seArc_ = 0;
    seIndex_ = 0;
    sePlaying_ = 0;
    bgm_[0] = 0;
    bgm_[1] = 0;
    active_[0] = 0;
    active_[1] = 0;
}

THUMB SoundHandle::~SoundHandle()
{
}

THUMB void SoundHandle::init(int a)
{
    current_ = 0;
    pause_ = 0;
    func_0207b51c(&handle_[0]);
    func_0207b51c(&handle_[1]);
    playerNo_ = a;
}

THUMB void SoundHandle::playBgm(int bgm, int sub)
{
    if (pause_ != 0 && sub == 0) {
        if (active_[0] == 0) {
            bgm_[0] = -1;
        }
        if (active_[1] == 0) {
            bgm_[1] = -1;
        }
        if (bgm != bgm_[0]) {
            stopAll(15);
            func_0207b384();
        }
    }
    prev_ = current_;
    if (sub == 0) {
        current_ = 0;
        if (pause_ != 0) {
            setPause(0);
            applyVolume();
            return;
        }
        func_0207ceac(&handle_[current_], bgm);
    } else {
        if (sub != 0) {
            setPause(1);
        }
        current_ = 1;
        func_0207ceac(&handle_[current_], bgm);
    }
    bgm_[current_] = bgm;
    active_[current_] = 1;
    func_0207b578(&handle_[current_], g_BgmInitVolume);
    applyVolume();
}

THUMB void SoundHandle::stopBgm(int fade)
{
    if (current_ == 0) {
        pause_ = 0;
    }
    func_0207b504(&handle_[current_], fade);
    active_[current_] = 0;
}

THUMB int SoundHandle::isBgmPlaying()
{
    if (isPaused()) {
        if (func_0207b534(bgm_[1])) {
            return 1;
        }
    } else {
        int playing0 = func_0207b534(bgm_[0]);
        int playing1 = func_0207b534(bgm_[1]);
        if (playing0 || playing1) {
            return 1;
        }
    }
    return 0;
}

THUMB int SoundHandle::isBgmStopped()
{
    if (isPaused()) {
        if (func_0207b534(bgm_[1]) == 0) {
            return 1;
        }
    }
    if (func_0207b534(bgm_[0]) == 0 && func_0207b534(bgm_[1]) == 0) {
        return 1;
    }
    return 0;
}

THUMB void SoundHandle::setPause(int pause)
{
    pause_ = pause;
    func_0207b510(&handle_[current_], pause);
}

THUMB int SoundHandle::isPaused()
{
    return pause_;
}

THUMB void SoundHandle::stopAll(int fade)
{
    func_0207b504(&handle_[0], 0);
    func_0207b504(&handle_[1], 0);
    active_[0] = 0;
    active_[1] = 0;
    pause_ = 0;
    current_ = 0;
}

THUMB void SoundHandle::playSe(int seqArc, int index)
{
    func_0207b504(&handle_[current_], 0);
    int mode = 0;
    int player = 9;
    int priority = -1;
    int mute = 0xff00;
    if (index == 300) {
        mode = 1;
        priority = 50;
    }
    if (index == 402) {
        player = 9;
        mode = 1;
        priority = 127;
        mute = 0xc000;
    }
    if (index == 404) {
        player = 9;
        mode = 1;
        priority = 100;
    }
    if (index == 405) {
        player = 9;
        mode = 1;
        priority = 100;
    }
    if (index == 406) {
        player = 9;
        mode = 1;
        priority = 120;
    }
    if (index == 407) {
        player = 9;
        mode = 1;
        priority = 120;
    }
    if (index == 520) {
        player = 9;
        mode = 1;
        priority = 120;
    }
    if (index == 521) {
        player = 9;
        mode = 1;
        priority = 120;
    }
    if (index == 306) {
        player = 9;
        mode = 1;
        priority = 127;
    }
    if (index == 501) {
        player = 9;
        mode = 1;
        priority = 127;
    }
    if (index == 1100) {
        player = 10;
        mode = 2;
        priority = 127;
    }
    if (mode == 0) {
        func_0207ced8(&handle_[current_], seqArc, index);
    }
    if (mode == 1) {
        func_0207cf2c(&handle_[current_], player, -1, priority, seqArc, index);
        func_0207b59c(&handle_[current_], 0xffff, mute);
    }
    if (mode == 2) {
        func_0207cf2c(&handle_[current_], player, -1, priority, seqArc, index);
    }
    seArc_ = seqArc;
    seIndex_ = index;
    sePlaying_ = 1;
}

THUMB int SoundHandle::isSe(int seqArc, int index)
{
    if (seArc_ != seqArc) {
        return 0;
    }
    return seIndex_ == index;
}

THUMB void SoundHandle::stopSe(int fade)
{
    func_0207b504(&handle_[current_], fade);
    seArc_ = -1;
    seIndex_ = -1;
    sePlaying_ = 0;
}

THUMB int SoundHandle::isSePlaying()
{
    if (func_0207b5e0(&handle_[current_]) != 0) {
        return 1;
    }
    return sePlaying_ == 1;
}

THUMB void SoundHandle::setVolume(int volume)
{
    volume_ = volume;
    func_0207b568(&handle_[current_], volume);
}

THUMB void SoundHandle::applyVolume()
{
    func_0207b568(&handle_[current_], volumeSys_ * volume_ / 127);
}

THUMB NnsSound::NnsSound()
{
    unused_a8 = 0;
}

THUMB NnsSound::~NnsSound()
{
}

THUMB void NnsSound::init(void* file, void* memory, int size, int group)
{
    subBgmLoaded_ = 0;
    bgm_ = 0;
    subBgm_ = -1;
    file_ = file;
    group_ = group;
    memory_ = memory;
    size_ = size - 0x3e800;
    heap_[0] = func_0207c5fc(memory_, size_);
    heap_[1] = func_0207c5fc((unsigned char*)memory_ + size_, 0xc800);
    heap_[2] = func_0207c5fc((unsigned char*)memory_ + (size_ + 0xc800), 0x32000);
    loadArchive();
}

THUMB void NnsSound::loadArchive()
{
    func_0207c658(heap_[0]);
    func_0207c658(heap_[1]);
    func_0207c658(heap_[2]);
    func_0207c0c8(arc_, file_, heap_[0], 0);
    func_0207ce50(0);
    if (group_ != 0) {
        func_0207d0a0(20, heap_[0]);
    }
    func_0207be8c(3);
    func_0207b480(0, 5);
    func_0207b480(1, 5);
    func_0207b480(2, 1);
    func_0207b480(3, 1);
    func_0207b480(4, 5);
    func_0207b480(5, 5);
    func_0207b480(6, 5);
    func_0207b480(7, 2);
    func_0207b480(8, 5);
    func_0207b480(9, 2);
    func_0207b494(9, 0xff00);
    func_0207b480(10, 1);
    func_0207b494(10, 0x3c00);
    saved_ = 0;
}

THUMB void NnsSound::update()
{
    func_0207b384();
}

THUMB void NnsSound::loadBgm(int bgm, int sub)
{
    if (saved_ == 0) {
        heapState_[0] = func_0207c70c(heap_[0]);
        heapState_[1] = func_0207c70c(heap_[1]);
        heapState_[2] = func_0207c70c(heap_[2]);
        saved_ = 1;
    }
    if (sub == 0) {
        if (bgm != bgm_) {
            subBgmLoaded_ = 0;
        }
        if (subBgmLoaded_ != 0) {
            func_0207c740(heap_[0], state_);
            func_0207c740(heap_[2], heapState_[2]);
            loadBank(bgm, heap_[0]);
            loadWaveArc(bgm, heap_[2]);
            subBgmLoaded_ = 0;
            bgm_ = bgm;
            return;
        }
        int main = (bgm < 101 || bgm > 120);
        if (main) {
            func_0207c740(heap_[0], heapState_[0]);
            func_0207c740(heap_[2], heapState_[2]);
            loadSeq(bgm, heap_[0]);
            loadBank(bgm, heap_[0]);
            state_ = func_0207c70c(heap_[0]);
            loadWaveArc(bgm, heap_[2]);
            subBgmLoaded_ = 0;
            bgm_ = bgm;
            return;
        }
        loadSeq(bgm, heap_[1]);
        loadBank(bgm, heap_[1]);
        loadWaveArc(bgm, heap_[1]);
        subBgm_ = bgm;
        return;
    }
    func_0207c740(heap_[1], heapState_[1]);
    func_0207c740(heap_[2], heapState_[2]);
    loadSeq(bgm, heap_[1]);
    loadBank(bgm, heap_[1]);
    state_ = func_0207c70c(heap_[1]);
    loadWaveArc(bgm, heap_[2]);
    subBgmLoaded_ = 1;
    subBgm_ = -1;
}

THUMB void NnsSound::preload(int a, int b)
{
    func_0207c844(a, heap_[0]);
    func_0207c860(b, heap_[0]);
}

THUMB int NnsSound::loadSeq(int no, void* heap)
{
    return func_0207c87c(no, 1, heap);
}

THUMB int NnsSound::loadBank(int no, void* heap)
{
    return func_0207c87c(no, 2, heap);
}

THUMB int NnsSound::loadWaveArc(int no, void* heap)
{
    return func_0207c87c(no, 4, heap);
}

THUMB SoundStream::SoundStream()
{
}

THUMB SoundStream::~SoundStream()
{
}

THUMB void SoundStream::init()
{
    func_0207d280(this);
}

THUMB void SoundStream::play(int no)
{
    func_0207d244(this, no, 0);
    func_0207d270(this, g_StreamVolume);
}

THUMB void SoundStream::stop(int value)
{
    func_0207d260(this, value);
}

THUMB int SoundStream::isPlaying()
{
    if (func_0207d29c(this) != 0) {
        return 1;
    }
    return 0;
}

NnsSound g_NnsSound;
int g_StreamVolume = 0x7f;
