#ifndef FACE_DISPLAY_H
#define FACE_DISPLAY_H

#include "display/lcd_display.h"

#include <string>

// Qazrobot: a full-screen robot face drawn over the normal text UI.
class FaceDisplay : public SpiLcdDisplay {
public:
    FaceDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel, int width,
                int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y,
                bool swap_xy);

    void SetupUI() override;
    void SetStatus(const char* status) override;
    bool SetEmotion(const char* emotion) override;
    void SetFaceEnabled(bool enabled);

private:
    enum class Mood { kNormal, kHappy, kSurprised, kSleep, kSad, kThink };

    lv_obj_t* face_ = nullptr;
    lv_obj_t* eyes_[2] = {};
    lv_obj_t* cheeks_[2] = {};
    lv_obj_t* lids_[2] = {};
    lv_obj_t* mouth_ = nullptr;
    lv_obj_t* arc_ = nullptr;
    lv_point_precise_t lid_points_[2][2] = {};
    lv_timer_t* timer_ = nullptr;
    Mood mood_ = Mood::kNormal;
    bool enabled_ = true;
    bool status_allows_face_ = false;
    bool speaking_ = false;
    int tick_ = 0;

    // The callers below must hold the display lock.
    void Draw();
    void DrawEyes(bool closed);
    void DrawMouth();
    void OnTick();
};

#endif  // FACE_DISPLAY_H
