#include "light/BaseLight.hpp"
#include "VU0Math/vec4.hpp"
#include "packet2.h"

namespace Light
{
BaseLight::BaseLight()
    : _color(1.0f, 1.0f, 1.0f, 1.0f), _direction(0.0f, -1.0f, 0.0f, 0.0f), _ambientIntensity(0.0f),
      _diffuseIntensity(0.0f), _specularIntensity(0.0f)
{
    packetInformation = packet2_create(8, P2_TYPE_NORMAL, P2_MODE_CHAIN, 1);
    UpdatePacketInformation();
}

void BaseLight::UpdatePacketInformation()
{
    packet2_reset(packetInformation, 0);
    // Breakpoint
    packet2_add_float(packetInformation, _direction.x);
    packet2_add_float(packetInformation, _direction.y);
    packet2_add_float(packetInformation, _direction.z);
    packet2_add_float(packetInformation, _direction.w);
    packet2_add_float(packetInformation, _ambientIntensity);
    packet2_add_float(packetInformation, _diffuseIntensity);
    packet2_add_float(packetInformation, _specularIntensity);
    packet2_add_float(packetInformation, 1.0f);
}

void BaseLight::TransformToModelSpace(const ps2math::Mat4 &modelRotationMatrixInverse) const
{
    ps2math::Vec4 localDir = _direction * modelRotationMatrixInverse;
    localDir.Normalize();

    packet2_reset(packetInformation, 0);
    // Breakpoint
    packet2_add_float(packetInformation, localDir.x);
    packet2_add_float(packetInformation, localDir.y);
    packet2_add_float(packetInformation, localDir.z);
    packet2_add_float(packetInformation, localDir.w);
    packet2_add_float(packetInformation, _ambientIntensity);
    packet2_add_float(packetInformation, _diffuseIntensity);
    packet2_add_float(packetInformation, _specularIntensity);
    packet2_add_float(packetInformation, 1.0f);
    
}

BaseLight::~BaseLight()
{
    packet2_free(packetInformation);
}
} // namespace Light
