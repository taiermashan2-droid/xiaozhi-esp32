#ifndef FACE_DISPLAY_H
#define FACE_DISPLAY_H

#include "display/lcd_display.h"
#include "face_view.h"

// Qazrobot: a robot face over the normal text UI. The face is landscape, the text portrait.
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
    FaceView view_;
    lv_timer_t* timer_ = nullptr;
    bool ready_ = false;
    bool enabled_ = true;
    bool visible_ = false;
    bool status_allows_face_ = false;

    void Update();  // The caller must hold the display lock.
};

#endif  // FACE_DISPLAY_H
