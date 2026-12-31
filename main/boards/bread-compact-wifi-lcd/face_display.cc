#include "face_display.h"

#include "assets/lang_config.h"
#include "settings.h"

#include <cstring>

namespace {

constexpr uint32_t kFaceColor = 0x35E0FF;
constexpr int kTickMs = 120;

lv_obj_t* CreateShape(lv_obj_t* parent, uint32_t color) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

void Place(lv_obj_t* obj, int center_x, int center_y, int width, int height, int radius) {
    lv_obj_set_size(obj, width, height);
    lv_obj_set_pos(obj, center_x - width / 2, center_y - height / 2);
    lv_obj_set_style_radius(obj, radius, 0);
}

void Show(lv_obj_t* obj, bool visible) {
    if (visible) {
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

}  // namespace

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

    face_ = CreateShape(lv_screen_active(), 0x000000);
    lv_obj_set_size(face_, width_, height_);
    lv_obj_set_pos(face_, 0, 0);
    for (int i = 0; i < 2; ++i) {
        eyes_[i] = CreateShape(face_, kFaceColor);
        cheeks_[i] = CreateShape(face_, 0x000000);
        lids_[i] = lv_line_create(face_);
        lv_obj_set_style_line_color(lids_[i], lv_color_hex(0x000000), 0);
        lv_obj_set_style_line_width(lids_[i], 30, 0);
    }
    mouth_ = CreateShape(face_, kFaceColor);

    arc_ = lv_arc_create(face_);
    lv_obj_remove_style(arc_, nullptr, LV_PART_KNOB);
    lv_obj_remove_flag(arc_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_arc_opa(arc_, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc_, lv_color_hex(kFaceColor), LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc_, 8, LV_PART_MAIN);
    lv_obj_set_size(arc_, 76, 76);

    timer_ = lv_timer_create(
        [](lv_timer_t* timer) {
            static_cast<FaceDisplay*>(lv_timer_get_user_data(timer))->OnTick();
        },
        kTickMs, this);
    Draw();
}

void FaceDisplay::SetStatus(const char* status) {
    SpiLcdDisplay::SetStatus(status);
    DisplayLockGuard lock(this);
    // Setup, activation and error screens keep the text UI so they stay readable.
    speaking_ = std::strcmp(status, Lang::Strings::SPEAKING) == 0;
    status_allows_face_ = speaking_ || std::strcmp(status, Lang::Strings::STANDBY) == 0 ||
                          std::strcmp(status, Lang::Strings::LISTENING) == 0;
    Draw();
}

bool FaceDisplay::SetEmotion(const char* emotion) {
    bool result = SpiLcdDisplay::SetEmotion(emotion);
    auto is = [emotion](const char* name) { return std::strcmp(emotion, name) == 0; };
    DisplayLockGuard lock(this);
    if (is("happy") || is("laughing") || is("funny") || is("loving") || is("delicious") ||
        is("kissy") || is("winking")) {
        mood_ = Mood::kHappy;
    } else if (is("surprised") || is("shocked")) {
        mood_ = Mood::kSurprised;
    } else if (is("sleepy") || is("relaxed")) {
        mood_ = Mood::kSleep;
    } else if (is("sad") || is("crying") || is("embarrassed")) {
        mood_ = Mood::kSad;
    } else if (is("thinking") || is("confused")) {
        mood_ = Mood::kThink;
    } else {
        mood_ = Mood::kNormal;
    }
    Draw();
    return result;
}

void FaceDisplay::SetFaceEnabled(bool enabled) {
    Settings settings("display", true);
    settings.SetInt("face", enabled ? 1 : 0);
    DisplayLockGuard lock(this);
    enabled_ = enabled;
    Draw();
}

void FaceDisplay::Draw() {
    if (face_ == nullptr) {
        return;
    }
    bool visible = enabled_ && status_allows_face_;
    Show(face_, visible);
    if (visible) {
        lv_obj_move_foreground(face_);
        DrawEyes(false);
        DrawMouth();
    }
}

void FaceDisplay::DrawEyes(bool closed) {
    int width = 72, height = 92, radius = 26, shift_x = 0;
    int center_y = height_ / 2 - 36;
    switch (mood_) {
        case Mood::kHappy: width = 80; height = 80; radius = LV_RADIUS_CIRCLE; break;
        case Mood::kSurprised: width = 88; height = 104; radius = LV_RADIUS_CIRCLE; break;
        case Mood::kSleep: height = 12; radius = 6; center_y += 24; break;
        case Mood::kThink: width = 68; height = 76; shift_x = 14; center_y -= 14; break;
        default: break;
    }
    if (closed) {
        height = 10;
        radius = 5;
    }
    for (int i = 0; i < 2; ++i) {
        int side = i == 0 ? -1 : 1;
        int center_x = width_ / 2 + side * 56 + shift_x;
        Place(eyes_[i], center_x, center_y, width, height, radius);

        Show(cheeks_[i], mood_ == Mood::kHappy && !closed);
        Place(cheeks_[i], center_x, center_y + 40, 96, 80, LV_RADIUS_CIRCLE);

        // Sad eyes: a slanted black lid that droops towards the outer corner.
        Show(lids_[i], mood_ == Mood::kSad && !closed);
        int top = center_y - height / 2;
        lid_points_[i][0].x = center_x + side * (width / 2 + 8);
        lid_points_[i][0].y = top + 28;
        lid_points_[i][1].x = center_x - side * (width / 2 + 8);
        lid_points_[i][1].y = top;
        lv_line_set_points(lids_[i], lid_points_[i], 2);
    }
}

void FaceDisplay::DrawMouth() {
    int center_x = width_ / 2 + (mood_ == Mood::kThink ? 14 : 0);
    int center_y = height_ / 2 + 64;
    bool use_arc = !speaking_ && (mood_ == Mood::kNormal || mood_ == Mood::kSad);
    Show(arc_, use_arc);
    Show(mouth_, !use_arc);
    if (use_arc) {
        bool sad = mood_ == Mood::kSad;
        lv_arc_set_bg_angles(arc_, sad ? 220 : 40, sad ? 320 : 140);
        // The visible part of the circle is its bottom (smile) or its top (frown).
        lv_obj_set_pos(arc_, center_x - 38, center_y + (sad ? -8 : -62));
        return;
    }
    if (speaking_) {
        static const int kHeights[] = {10, 34, 20, 40, 14, 28};
        int height = kHeights[tick_ % 6];
        Place(mouth_, center_x, center_y, 60, height, height / 2);
    } else if (mood_ == Mood::kHappy) {
        Place(mouth_, center_x, center_y, 80, 30, 15);
    } else if (mood_ == Mood::kSurprised) {
        Place(mouth_, center_x, center_y, 32, 40, LV_RADIUS_CIRCLE);
    } else {
        Place(mouth_, center_x, center_y, 36, 8, 4);
    }
}

void FaceDisplay::OnTick() {
    if (face_ == nullptr || !enabled_ || !status_allows_face_) {
        return;
    }
    ++tick_;
    // Blink for one tick roughly every four seconds.
    int phase = tick_ % 34;
    if (mood_ != Mood::kSleep && phase <= 1) {
        DrawEyes(phase == 0);
    }
    if (speaking_) {
        DrawMouth();
    }
}
