#pragma ipa file
#include "ov005/fld/FieldCamera.hpp"
#include "ov005/fld/FieldPlayerManager.hpp"

namespace dq5 {
    const float TOWN_CAMERA_DISTANCE = 39.55f;
}

static const dss::Fix32Vector3 position(0, 0, 0);
static dss::Vector3<short> default_angle(0xde94, 0, 0);
static dss::Fix32 distance(dq5::TOWN_CAMERA_DISTANCE);
static dss::Fix32 offset(2L);
static short dir_offset = 0x5b0;
static short fov = 10;

inline void dss::DualCamera::setup()
{
    m_camera0.setup();
    m_camera1.setup();
}

inline void dss::DualCamera::setDistance(Fix32 distance)
{
    m_camera0.setDistance(distance);
    m_camera1.setDistance(distance);
}

inline void dss::DualCamera::setAngle(Vector3<short> angle)
{
    m_camera0.setAngle(angle);
}

inline void dss::DualCamera::setOffset(Fix32 offset)
{
    m_offset = offset;
}

inline void dss::DualCamera::setFOV2(int fovy)
{
    m_camera0.setFOV2(fovy);
    m_camera1.setFOV2(fovy);
}

inline void dss::DualCamera::setScaleW(Fix32 scaleW)
{
    m_camera0.setScaleW(Fix32(scaleW));
    m_camera1.setScaleW(Fix32(scaleW));
}

THUMB fld::FieldCamera::FieldCamera()
{
}

THUMB fld::FieldCamera::~FieldCamera()
{
}

THUMB fld::FieldCamera& fld::FieldCamera::getSingleton()
{
    static FieldCamera camera_;
    return camera_;
}

THUMB void fld::FieldCamera::initialize()
{
    camera_.setup();
    camera_.setTarget(position, 0);
    camera_.setDistance(distance);
    camera_.setAngle(default_angle);
    camera_.setOffset(offset);
    camera_.m_dirOffset = dir_offset;
    camera_.m_cameraNo = 1;
    camera_.unused_0e8 = 0;
    camera_.unused_0ec = 0;
    camera_.setFOV2(fov);
    dss::Fix32 scalew;
    scalew.value = 0x100;
    camera_.setScaleW(scalew);
}

THUMB void fld::FieldCamera::terminate()
{
}

THUMB void fld::FieldCamera::execute()
{
}

THUMB void fld::FieldCamera::draw()
{
    dss::Fix32Vector3 target;
    target = FieldPlayerManager::getSingleton().getPosition();
    target.vx.value = target.vx.value / 32;
    target.vz.value = target.vy.value / 32;
    target.vy.value = 0;
    camera_.m_camera0.setTarget(target);
    camera_.applyCamera();
    camera_.m_camera1.calcLookDirection();
}
