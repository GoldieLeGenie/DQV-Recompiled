#include "main/dss/ModelFile.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "main/dss/PaletteEffect.hpp"
#include "nitro/os.hpp"

NNSG3dResTex* g_lastModelTexture;
int g_skipTextureLoad;

ARM ModelFile::ModelFile()
{
    modelFile_ = NULL;
    model_ = NULL;
}

ARM void ModelFile::setModelFile(void* data)
{
    bindModelFile(data);
}

ARM void ModelFile::release()
{
    releaseModelFile();
}

ARM void ModelFile::reloadTextures()
{
    releaseTextures();
    loadTextures();
}

ARM void ModelFile::bindModelFile(void* data)
{
    modelFile_ = data;
    if (g_skipTextureLoad != 0) {
        g_skipTextureLoad = 0;
    } else {
        loadTextures();
    }
    model_ = NNS_G3dGetMdlByIdx(func_02083268(modelFile_), 0);
    NNSG3dResMdlSet* mdlSet = func_02083268(modelFile_);
    for (int i = 0; i < mdlSet->dict.numEntry; i++) {
        model_ = NNS_G3dGetMdlByIdx(func_02083268(modelFile_), i);
        func_020803d0(0, 0, 2, 0, 0x1f, 0x8000);
        func_02082e1c(model_, 0, 0x8000);
    }
}

ARM void ModelFile::releaseModelFile()
{
    releaseTextures();
}

ARM void ModelFile::loadTextures()
{
    NNSG3dResMdlSet* mdlSet = func_02083268(modelFile_);
    NNSG3dResTex* tex = func_02083270(modelFile_);
    if (tex == NULL) {
        return;
    }
    g_lastModelTexture = tex;
    texture_ = tex;
    int texSize = func_0207fc2c(tex);
    func_0207fc3c(tex);
    int plttSize = func_0207fd08(tex);
    int texKey = g_VramTransferManager.allocTexVram(texSize);
    int plttKey = g_VramTransferManager.allocPlttVram(plttSize);
    setPaletteEffectTexture(tex);
    if (!(tex->texInfo.flag & 1)) {
        func_0207fc4c(tex, texKey, 0);
        func_0207fd18(tex, plttKey);
        OS_Wait();
        func_0207fc5c(tex, 1);
        func_0207fd1c(tex, 1);
    }
    func_0208012c(mdlSet, tex);
}

ARM void ModelFile::releaseTextures()
{
    NNSG3dResMdlSet* mdlSet = func_02083268(modelFile_);
    NNSG3dResTex* tex = func_02083270(modelFile_);
    if (tex == NULL) {
        return;
    }
    func_02080194(mdlSet);
    int plttKey = func_0207fd4c(tex);
    int texKey;
    int tex4x4Key;
    func_0207fcd8(tex, &texKey, &tex4x4Key);
    if (plttKey != 0) {
        g_VramTransferManager.freePlttVram(plttKey);
    }
    if (texKey != 0) {
        g_VramTransferManager.freeTexVram(texKey);
    }
    g_lastModelTexture = NULL;
    texture_ = NULL;
}

ARM void* ModelFile::getModelFile()
{
    return modelFile_;
}

ARM NNSG3dResMdl* ModelFile::getModel()
{
    return model_;
}

ARM NNSG3dResTex* getLastModelTexture()
{
    return g_lastModelTexture;
}
