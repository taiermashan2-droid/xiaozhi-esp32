#include "face_view.h"

#include <cstring>

namespace {

constexpr uint32_t kCyan = 0x35E0FF;
constexpr uint32_t kBlack = 0x000000;
constexpr uint32_t kRed = 0xFF4D4D;
constexpr uint32_t kPink = 0xFF6FA5;
constexpr uint32_t kBlue = 0x4D9BFF;

enum class Eye { kOpen, kHappy, kArcUp, kArcDown, kLine, kSad, kAngry, kHeart, kWide, kHalf, kShades };
enum class Mouth { kSmile, kBigSmile, kLaugh, kFrown, kWavy, kFlat, kSmall, kRound, kBigRound, kSmirk, kTongue, kKiss };

struct Look {
    const char* name;
    Eye left;
    Eye right;
    Mouth mouth;
};

// Same names as the XiaoZhi emotion list; anything else falls back to neutral.
const Look kLooks[] = {
    {"neutral", Eye::kOpen, Eye::kOpen, Mouth::kSmile},
    {"happy", Eye::kHappy, Eye::kHappy, Mouth::kBigSmile},
    {"laughing", Eye::kArcUp, Eye::kArcUp, Mouth::kLaugh},
    {"funny", Eye::kArcUp, Eye::kOpen, Mouth::kLaugh},
    {"sad", Eye::kSad, Eye::kSad, Mouth::kFrown},
    {"angry", Eye::kAngry, Eye::kAngry, Mouth::kFrown},
    {"crying", Eye::kSad, Eye::kSad, Mouth::kWavy},
    {"loving", Eye::kHeart, Eye::kHeart, Mouth::kBigSmile},
    {"embarrassed", Eye::kHappy, Eye::kHappy, Mouth::kWavy},
    {"surprised", Eye::kWide, Eye::kWide, Mouth::kRound},
    {"shocked", Eye::kWide, Eye::kWide, Mouth::kBigRound},
    {"thinking", Eye::kOpen, Eye::kHalf, Mouth::kFlat},
    {"winking", Eye::kOpen, Eye::kArcUp, Mouth::kSmile},
    {"cool", Eye::kShades, Eye::kShades, Mouth::kSmirk},
    {"relaxed", Eye::kArcDown, Eye::kArcDown, Mouth::kSmile},
    {"delicious", Eye::kArcUp, Eye::kArcUp, Mouth::kTongue},
    {"kissy", Eye::kOpen, Eye::kArcUp, Mouth::kKiss},
    {"confident", Eye::kHalf, Eye::kHalf, Mouth::kSmirk},
    {"sleepy", Eye::kLine, Eye::kLine, Mouth::kSmall},
    {"silly", Eye::kWide, Eye::kOpen, Mouth::kTongue},
    {"confused", Eye::kWide, Eye::kHalf, Mouth::kWavy},
};
constexpr int kLookCount = sizeof(kLooks) / sizeof(kLooks[0]);

// Draws in a 320x240 design space that is scaled and centred on the screen.
struct Pen {
    lv_layer_t* layer;
    int origin_x;
    int origin_y;
    int scale;  // Per mille.

    int S(int v) const { return v * scale / 1000; }
    int X(int x) const { return origin_x + S(x); }
    int Y(int y) const { return origin_y + S(y); }

    void Box(int cx, int cy, int w, int h, int radius, uint32_t color) const {
        lv_draw_rect_dsc_t dsc;
        lv_draw_rect_dsc_init(&dsc);
        dsc.bg_color = lv_color_hex(color);
        dsc.radius = radius < 0 ? LV_RADIUS_CIRCLE : S(radius);
        lv_area_t area = {X(cx - w / 2), Y(cy - h / 2), X(cx + w / 2) - 1, Y(cy + h / 2) - 1};
        lv_draw_rect(layer, &dsc, &area);
    }

    void Line(int x1, int y1, int x2, int y2, int width, uint32_t color) const {
        lv_draw_line_dsc_t dsc;
        lv_draw_line_dsc_init(&dsc);
        dsc.color = lv_color_hex(color);
        dsc.width = S(width);
        dsc.round_start = 1;
        dsc.round_end = 1;
        dsc.p1.x = X(x1);
        dsc.p1.y = Y(y1);
        dsc.p2.x = X(x2);
        dsc.p2.y = Y(y2);
        lv_draw_line(layer, &dsc);
    }

    // Quadratic curve from (x1,y) to (x2,y); `bend` > 0 sags downwards by that many units.
    void Curve(int x1, int x2, int y, int bend, int width, uint32_t color) const {
        constexpr int n = 12;
        int px = x1, py = y;
        for (int i = 1; i <= n; ++i) {
            int x = x1 + (x2 - x1) * i / n;
            int cy = y + 4 * bend * i * (n - i) / (n * n);
            Line(px, py, x, cy, width, color);
            px = x;
            py = cy;
        }
    }

    void Triangle(int x1, int y1, int x2, int y2, int x3, int y3, uint32_t color) const {
        lv_draw_triangle_dsc_t dsc;
        lv_draw_triangle_dsc_init(&dsc);
        dsc.color = lv_color_hex(color);
        dsc.p[0].x = X(x1);
        dsc.p[0].y = Y(y1);
        dsc.p[1].x = X(x2);
        dsc.p[1].y = Y(y2);
        dsc.p[2].x = X(x3);
        dsc.p[2].y = Y(y3);
        lv_draw_triangle(layer, &dsc);
    }
};

void DrawEye(const Pen& pen, Eye eye, int cx, int side, bool blink) {
    const int cy = 82;
    if (blink && eye != Eye::kHeart && eye != Eye::kShades && eye != Eye::kArcUp &&
        eye != Eye::kArcDown) {
        eye = Eye::kLine;
    }
    switch (eye) {
        case Eye::kOpen:
            pen.Box(cx, cy, 72, 92, 26, kCyan);
            break;
        case Eye::kHappy:
            pen.Box(cx, cy, 80, 80, -1, kCyan);
            pen.Box(cx, cy + 40, 96, 72, -1, kBlack);
            break;
        case Eye::kArcUp:
            pen.Curve(cx - 34, cx + 34, cy + 14, -30, 14, kCyan);
            break;
        case Eye::kArcDown:
            pen.Curve(cx - 34, cx + 34, cy, 22, 14, kCyan);
            break;
        case Eye::kLine:
            pen.Line(cx - 34, cy + 14, cx + 34, cy + 14, 12, kCyan);
            break;
        case Eye::kSad:
        case Eye::kAngry: {
            bool angry = eye == Eye::kAngry;
            pen.Box(cx, cy, 72, 84, 26, angry ? kRed : kCyan);
            // A black lid cuts the top: low at the outer corner when sad, inner when angry.
            int low = angry ? cx - side * 44 : cx + side * 44;
            int high = angry ? cx + side * 44 : cx - side * 44;
            pen.Triangle(low, cy - 52, high, cy - 52, low, cy - 4, kBlack);
            break;
        }
        case Eye::kHeart:
            pen.Box(cx - 18, cy - 14, 44, 44, -1, kPink);
            pen.Box(cx + 18, cy - 14, 44, 44, -1, kPink);
            pen.Triangle(cx - 38, cy - 5, cx + 38, cy - 5, cx, cy + 40, kPink);
            break;
        case Eye::kWide:
            pen.Box(cx, cy, 92, 92, -1, kCyan);
            pen.Box(cx, cy, 30, 30, -1, kBlack);
            break;
        case Eye::kHalf:
            pen.Box(cx, cy, 72, 80, 26, kCyan);
            pen.Box(cx, cy - 27, 80, 30, 0, kBlack);
            break;
        case Eye::kShades:
            pen.Box(cx, cy, 94, 52, 12, kCyan);
            pen.Line(cx - 30, cy + 8, cx - 8, cy - 14, 7, kBlack);
            pen.Line(cx - side * 47, cy - 18, 160, cy - 18, 8, kCyan);
            break;
    }
}

// An open mouth with a flat upper lip and a round lower one.
void DrawOpenSmile(const Pen& pen, int cx, int top, int w, int h) {
    // Clip away the upper half, so nothing is painted over the eyes.
    lv_area_t saved = pen.layer->_clip_area;
    pen.layer->_clip_area.y1 = LV_MAX(saved.y1, pen.Y(top));
    if (pen.layer->_clip_area.y1 <= saved.y2) {
        pen.Box(cx, top, w, h * 2, -1, kCyan);
    }
    pen.layer->_clip_area = saved;
}

void DrawMouth(const Pen& pen, Mouth mouth, uint32_t color) {
    const int cx = 160, cy = 182;
    switch (mouth) {
        case Mouth::kSmile:
            pen.Curve(cx - 42, cx + 42, cy - 8, 24, 11, color);
            break;
        case Mouth::kBigSmile:
            DrawOpenSmile(pen, cx, cy - 10, 96, 36);
            break;
        case Mouth::kLaugh:
            DrawOpenSmile(pen, cx, cy - 16, 112, 54);
            pen.Box(cx, cy + 24, 52, 20, -1, kPink);
            break;
        case Mouth::kFrown:
            pen.Curve(cx - 38, cx + 38, cy + 10, -24, 11, color);
            break;
        case Mouth::kWavy:
            pen.Curve(cx - 40, cx - 13, cy, -10, 9, color);
            pen.Curve(cx - 13, cx + 13, cy, 10, 9, color);
            pen.Curve(cx + 13, cx + 40, cy, -10, 9, color);
            break;
        case Mouth::kFlat:
            pen.Line(cx - 6, cy + 2, cx + 40, cy - 4, 11, color);
            break;
        case Mouth::kSmall:
            pen.Box(cx, cy + 2, 24, 24, -1, color);
            pen.Box(cx, cy + 2, 10, 10, -1, kBlack);
            break;
        case Mouth::kRound:
            pen.Box(cx, cy, 40, 40, -1, color);
            pen.Box(cx, cy, 20, 20, -1, kBlack);
            break;
        case Mouth::kBigRound:
            pen.Box(cx, cy + 4, 56, 66, -1, color);
            pen.Box(cx, cy + 4, 34, 44, -1, kBlack);
            break;
        case Mouth::kSmirk:
            pen.Curve(cx - 34, cx + 10, cy, 10, 11, color);
            pen.Line(cx + 10, cy, cx + 38, cy - 14, 11, color);
            break;
        case Mouth::kTongue:
            pen.Box(cx + 14, cy + 14, 34, 36, -1, kPink);
            pen.Curve(cx - 42, cx + 42, cy - 8, 20, 11, color);
            break;
        case Mouth::kKiss:
            // Puckered lips with a small heart flying off.
            pen.Box(cx, cy, 30, 34, -1, color);
            pen.Box(cx, cy, 8, 12, -1, kBlack);
            pen.Box(cx + 46, cy - 12, 18, 18, -1, kPink);
            pen.Box(cx + 60, cy - 12, 18, 18, -1, kPink);
            pen.Triangle(cx + 38, cy - 8, cx + 68, cy - 8, cx + 53, cy + 10, kPink);
            break;
    }
}

}  // namespace

void FaceView::Create(lv_obj_t* parent) {
    obj_ = lv_obj_create(parent);
    lv_obj_remove_style_all(obj_);
    lv_obj_set_size(obj_, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(obj_, lv_color_hex(kBlack), 0);
    lv_obj_set_style_bg_opa(obj_, LV_OPA_COVER, 0);
    lv_obj_remove_flag(obj_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(
        obj_,
        [](lv_event_t* e) {
            static_cast<FaceView*>(lv_event_get_user_data(e))->Draw(lv_event_get_layer(e));
        },
        LV_EVENT_DRAW_MAIN_END, this);
}

void FaceView::SetVisible(bool visible) {
    if (visible) {
        lv_obj_remove_flag(obj_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(obj_);
        lv_obj_invalidate(obj_);
    } else {
        lv_obj_add_flag(obj_, LV_OBJ_FLAG_HIDDEN);
    }
}

void FaceView::SetEmotion(const char* emotion) {
    emotion_ = 0;
    for (int i = 0; i < kLookCount; ++i) {
        if (std::strcmp(emotion, kLooks[i].name) == 0) {
            emotion_ = i;
            break;
        }
    }
    lv_obj_invalidate(obj_);
}

void FaceView::SetSpeaking(bool speaking) {
    if (speaking != speaking_) {
        speaking_ = speaking;
        lv_obj_invalidate(obj_);
    }
}

void FaceView::Tick() {
    ++tick_;
    bool blink = tick_ % 34 == 0;  // About every four seconds.
    if (blink != blink_ || speaking_) {
        blink_ = blink;
        lv_obj_invalidate(obj_);
    }
}

void FaceView::Draw(lv_layer_t* layer) {
    lv_area_t area;
    lv_obj_get_coords(obj_, &area);
    int width = lv_area_get_width(&area);
    int height = lv_area_get_height(&area);
    int scale = LV_MIN(width * 1000 / 320, height * 1000 / 240);
    Pen pen{layer, area.x1 + (width - 320 * scale / 1000) / 2,
            area.y1 + (height - 240 * scale / 1000) / 2, scale};

    const Look& look = kLooks[emotion_];
    const char* name = look.name;
    auto is = [name](const char* other) { return std::strcmp(name, other) == 0; };

    DrawEye(pen, look.left, 92, -1, blink_);
    DrawEye(pen, look.right, 228, 1, blink_);

    if (is("crying")) {
        pen.Box(62, 146, 16, 28, -1, kBlue);
        pen.Box(258, 146, 16, 28, -1, kBlue);
    } else if (is("embarrassed")) {
        pen.Box(52, 138, 48, 18, -1, kPink);
        pen.Box(268, 138, 48, 18, -1, kPink);
    } else if (is("sleepy")) {
        const int z[2][3] = {{266, 40, 22}, {296, 14, 14}};
        for (auto& p : z) {
            pen.Line(p[0], p[1], p[0] + p[2], p[1], 4, kCyan);
            pen.Line(p[0] + p[2], p[1], p[0], p[1] + p[2], 4, kCyan);
            pen.Line(p[0], p[1] + p[2], p[0] + p[2], p[1] + p[2], 4, kCyan);
        }
    }

    uint32_t color = is("angry") ? kRed : kCyan;
    if (!speaking_) {
        DrawMouth(pen, look.mouth, color);
        return;
    }
    // Talking: the open mouth keeps the mood (smiling lip or oval) and changes height.
    static const int kOpen[] = {10, 34, 20, 46, 14, 28};
    int open = kOpen[tick_ % 6];
    bool smiling = look.mouth == Mouth::kBigSmile || look.mouth == Mouth::kLaugh ||
                   look.mouth == Mouth::kSmile || look.mouth == Mouth::kTongue;
    if (smiling) {
        DrawOpenSmile(pen, 160, 170, 84, open);
        if (open > 24) {
            pen.Box(160, 170 + open - 8, 36, 10, -1, kPink);
        }
    } else {
        pen.Box(160, 184, 60, open, -1, color);
        if (open > 24) {
            pen.Box(160, 184, 36, open - 18, -1, kBlack);
        }
    }
}
