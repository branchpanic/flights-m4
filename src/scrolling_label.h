#ifndef FM4_SCROLLING_LABEL_H_
#define FM4_SCROLLING_LABEL_H_

#include <Adafruit_Protomatter.h>
#include <Arduino.h>

class ScrollingLabel {
private:
    int m_spacing;
    int m_x_offset;
    int m_y;
    uint16_t m_color;

public:
    String m_text;

    ScrollingLabel(String text, int y, uint16_t color = 0xFFFF)
        : m_spacing(18)
        , m_x_offset(0)
        , m_y(y)
        , m_color(color)
        , m_text(text)
    {
    }

    void reset()
    {
        m_x_offset = 0;
    }

    void update(Adafruit_Protomatter& dst)
    {
        if (!m_text) {
            return;
        }

        dst.setTextWrap(false);
        dst.setTextColor(m_color);

        int16_t x1 = 0, y1 = 0;
        uint16_t w = 0, h = 0;
        dst.getTextBounds(m_text, 0, 0, &x1, &y1, &w, &h);

        auto need_scroll = w >= dst.width();
        if (!need_scroll) {
            dst.setCursor(0, m_y);
            dst.print(m_text);
            return;
        }

        m_x_offset -= 1;
        m_x_offset %= w + m_spacing;

        dst.setCursor(m_x_offset, m_y);
        dst.print(m_text);

        int wrap_offset = m_x_offset + w + m_spacing;
        if (wrap_offset < dst.width()) {
            dst.setCursor(m_x_offset + w + m_spacing, m_y);
            dst.print(m_text);
        }
    }
};

#endif