//
// Created by Jedrzej on 12/15/2020.
//

#ifndef OCULUSTELEOP_BUTTONS_H
#define OCULUSTELEOP_BUTTONS_H

#include <openxr/openxr.h>
#include "XrApp.h"
#include <cstdio>
#include <string>

struct RemoteState {
    bool triggerTouchL_ = false;
    bool triggerTouchR_ = false;
    bool buttonA = false;
    bool buttonB = false;
    bool buttonX = false;
    bool buttonY = false;
    OVR::Matrix4f LeftRemoteTransform;
    OVR::Matrix4f RightRemoteTransform;
    // Position measured by the headset cameras (XR_SPACE_LOCATION_POSITION_TRACKED_BIT), not
    // estimated: *RemoteTracked only means POSITION_VALID, still set on the arm-model fallback.
    bool leftPositionTracked = false;
    bool rightPositionTracked = false;
    // Grip velocity in the same space and at the same time as the transforms, from the controller IMU.
    XrSpaceVelocity leftVelocity{XR_TYPE_SPACE_VELOCITY};
    XrSpaceVelocity rightVelocity{XR_TYPE_SPACE_VELOCITY};
};

// ",<name> vx vy vz wx wy wz" (m/s, rad/s), or nothing if the runtime has no valid velocity.
std::string VelocityToString(const char* name, const XrSpaceVelocity& v) {
    const XrSpaceVelocityFlags valid = XR_SPACE_VELOCITY_LINEAR_VALID_BIT | XR_SPACE_VELOCITY_ANGULAR_VALID_BIT;
    if ((v.velocityFlags & valid) != valid) {
        return "";
    }
    char buffer[160];
    snprintf(buffer, sizeof(buffer), ",%s %.4f %.4f %.4f %.4f %.4f %.4f", name, v.linearVelocity.x,
             v.linearVelocity.y, v.linearVelocity.z, v.angularVelocity.x, v.angularVelocity.y, v.angularVelocity.z);
    return buffer;
}

std::string TransformationMatrixToString(const OVR::Matrix4f& transformationMatrix) {
    const size_t size = 512;
    char buffer[size];
    transformationMatrix.ToString(buffer, size);
    return std::string(buffer);
}

std::string remotes_to_string(const RemoteState& state_, const OVRFW::ovrApplFrameIn& frame_) {
        std::string text;
        // Each transform is sent when its own controller has a valid pose.
        if (frame_.LeftRemoteTracked) {
            text += "l:";
            text += TransformationMatrixToString(state_.LeftRemoteTransform);
        }
        if (frame_.LeftRemoteTracked && frame_.RightRemoteTracked) {
            text += "|";
        }
        if (frame_.RightRemoteTracked) {
            text += "r:";
            text += TransformationMatrixToString(state_.RightRemoteTransform);
        }
        text += "&";
        if (frame_.RightRemoteTracked) {
            text += "R,"; // tell that right hand is available
            if (state_.buttonA)
                text += "A,";
            if (state_.buttonB)
                text += "B,";
            if (frame_.RightRemoteIndexTrigger > 0.25f)
                text += "RTr,";
            if (frame_.RightRemoteGripTrigger > 0.25f)
                text += "RG,";
            if (state_.triggerTouchR_)
                text += "RT,";
            text += "rightJS " + std::to_string(frame_.RightRemoteJoystick.x) + " " +
                    std::to_string(frame_.RightRemoteJoystick.y) + ",";
            text += "rightTrig " + std::to_string(frame_.RightRemoteIndexTrigger) + ",";
            text += "rightGrip " + std::to_string(frame_.RightRemoteGripTrigger) + ",";
            text += std::string("rightPosTracked ") + (state_.rightPositionTracked ? "1" : "0");
            text += VelocityToString("rightVel", state_.rightVelocity);
        }
        if (frame_.RightRemoteTracked && frame_.LeftRemoteTracked) {
            text += ",";
        }
        // left hand
        if (frame_.LeftRemoteTracked) {
            text += "L,"; // tell that left hand is available
            if (state_.buttonX)
                text += "X,";
            if (state_.buttonY)
                text += "Y,";
            if (frame_.LeftRemoteIndexTrigger > 0.25f)
                text += "LTr,";
            if (frame_.LeftRemoteGripTrigger > 0.25f)
                text += "LG,";
            if (state_.triggerTouchL_)
                text += "LT,";
            text += "leftJS " + std::to_string(frame_.LeftRemoteJoystick.x) + " " +
                    std::to_string(frame_.LeftRemoteJoystick.y) + ",";
            text += "leftTrig " + std::to_string(frame_.LeftRemoteIndexTrigger) + ",";
            text += "leftGrip " + std::to_string(frame_.LeftRemoteGripTrigger) + ",";
            text += std::string("leftPosTracked ") + (state_.leftPositionTracked ? "1" : "0");
            text += VelocityToString("leftVel", state_.leftVelocity);
        }
        return text;
}

#endif //OCULUSTELEOP_BUTTONS_H
