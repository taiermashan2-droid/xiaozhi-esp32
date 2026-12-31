#include "face_display.h"

#include "assets/lang_config.h"
#include "settings.h"

#include <cstring>

FaceDisplay::FaceDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                         int width, int height, int offset_x, int offset_y, bool mirror_x,
                         bool mirror_y, bool swap_xy)
    : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y, mirror_x, mirror_y,
                    swap_xy) {
    Settings settings("display", false);
    enabled_ = settings.GetInt("face", 1) != 0;
}

void FaceDisplay::SetupUI() {
    SpiLcdDisplay::SetupUI();
    DisplayLockGuard lock(this);
    view_.Create(lv_screen_active());
    view_.SetVisible(false);
    timer_ = lv_timer_create(
        [](lv_timer_t* timer) {
            auto self = static_cast<FaceDisplay*>(lv_timer_get_user_data(timer));
            if (self->visible_) {
                self->view_.Tick();
            }
        },
        120, this);
    ready_ = true;
    Update();
}

void FaceDisplay::SetStatus(const char* status) {
    SpiLcdDisplay::SetStatus(status);
    DisplayLockGuard lock(this);
    // Setup, activation and error screens keep the text UI so they stay readable.
    bool speaking = std::strcmp(status, Lang::Strings::SPEAKING) == 0;
    status_allows_face_ = speaking || std::strcmp(status, Lang::Strings::STANDBY) == 0 ||
                          std::strcmp(status, Lang::Strings::LISTENING) == 0;
    if (ready_) {
        view_.SetSpeaking(speaking);
        Update();
    }
}

bool FaceDisplay::SetEmotion(const char* emotion) {
    bool result = SpiLcdDisplay::SetEmotion(emotion);
    DisplayLockGuard lock(this);
    if (ready_) {
        view_.SetEmotion(emotion);
    }
    return result;
}

void FaceDisplay::SetFaceEnabled(bool enabled) {
    Settings settings("display", true);
    settings.SetInt("face", enabled ? 1 : 0);
    DisplayLockGuard lock(this);
    enabled_ = enabled;
    if (ready_) {
        Update();
    }
}

void FaceDisplay::Update() {
    bool visible = enabled_ && status_allows_face_;
    if (visible != visible_) {
        visible_ = visible;
        lv_display_set_rotation(lv_display_get_default(),
                                visible ? LV_DISPLAY_ROTATION_90 : LV_DISPLAY_ROTATION_0);
        view_.SetVisible(visible);
    } else if (visible) {
        view_.SetVisible(true);  // Stay above anything the text UI has raised.
    }
}
