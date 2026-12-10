#pragma once

#include "renderer/RenderThread.h"

#include <android/native_window.h>

#include <memory>
#include <string>

namespace pae {

// Thin facade used by the JNI boundary. Owns the render thread and command queue.
class EngineRuntime {
public:
    bool start(std::string* error);
    void surfaceCreated(ANativeWindow* window, int width, int height);
    void surfaceChanged(int width, int height);
    void surfaceDestroyed();
    void setAppearance(const std::array<Vec3, 5>& palette);
    void setBackground(int mode, const Vec3& colorA, const Vec3& colorB);
    void setPoseMode(int mode);
    void pushPose(const PoseFrame& pose);
    void resetMotion();
    void setQuality(int level);
    void setAnatomyPreview(bool on);
    void setPreviewMode(int mode);
    void setCameraPreset(int preset);
    void setDebugView(int view);
    // VR-1B WP2.1: .paht bytes read from APK assets (additive JNI entry).
    void setTemplateBytes(std::string bytes);
    // F1/M2 (additive): Stage1 .paht bytes read from APK assets.
    void setStage1Bytes(std::string bytes);
    // F1/M4 (additive): stage1-eyes.bin sidecar bytes read from APK assets.
    void setStage1EyesBytes(std::string bytes);
    void setSkinTextureBytes(std::string bytes);
    // Interactive camera: op is a CameraOp value, delta carries the gesture.
    void cameraCommand(int op, const Vec3& delta);
    std::string stats() const;
    void shutdown();

private:
    std::unique_ptr<RenderThread> renderThread_;
};

} // namespace pae
