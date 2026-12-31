#ifndef FACE_VIEW_H
#define FACE_VIEW_H

#include <lvgl.h>

// Draws the robot face for every XiaoZhi emotion. Depends on LVGL only, so it can be
// previewed on a PC. The caller holds the display lock.
class FaceView {
public:
    void Create(lv_obj_t* parent);
    void SetVisible(bool visible);
    void SetEmotion(const char* emotion);
    void SetSpeaking(bool speaking);
    void Tick();  // Call every 120 ms: blinking and mouth movement.

private:
    lv_obj_t* obj_ = nullptr;
    int emotion_ = 0;
    bool speaking_ = false;
    bool blink_ = false;
    int tick_ = 0;

    void Draw(lv_layer_t* layer);
};

#endif  // FACE_VIEW_H
