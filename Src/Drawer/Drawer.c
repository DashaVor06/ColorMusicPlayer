#include "Drawer.h"
#include <stdio.h>
#include <math.h>

void FormatFrequencyRange(char* buffer, size_t bufferSize, int freq1Hz, int freq2Hz) {
    char freq1Str[20], freq2Str[20];

    if (freq1Hz >= 1000) {
        double freqKHz = freq1Hz / 1000.0;
        snprintf(freq1Str, sizeof(freq1Str), "%.1f", freqKHz);
    }
    else {
        snprintf(freq1Str, sizeof(freq1Str), "%d", freq1Hz);
    }

    if (freq2Hz >= 1000) {
        double freqKHz = freq2Hz / 1000.0;
        snprintf(freq2Str, sizeof(freq2Str), "%.1f", freqKHz);
    }
    else {
        snprintf(freq2Str, sizeof(freq2Str), "%d", freq2Hz);
    }

    if (freq1Hz >= 1000 && freq2Hz >= 1000) {
        snprintf(buffer, bufferSize, "%s-%sк", freq1Str, freq2Str);
    }
    else if (freq1Hz < 1000 && freq2Hz < 1000) {
        snprintf(buffer, bufferSize, "%s-%s", freq1Str, freq2Str);
    }
    else {
        snprintf(buffer, bufferSize, "%d-%d", freq1Hz, freq2Hz);
    }
}

void DrawSingleVisualizer(HDC hdc, int x, int y, int width, int height, const char* label, int channel) {
    HBRUSH bgBrush = CreateSolidBrush(RGB(240, 240, 240));
    RECT bgRect = { x, y, x + width, y + height };
    FillRect(hdc, &bgRect, bgBrush);
    DeleteObject(bgBrush);

    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
    HPEN oldPen = SelectObject(hdc, borderPen);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, x, y, x + width, y + height);
    SelectObject(hdc, oldPen);
    DeleteObject(borderPen);

    SetTextColor(hdc, RGB(0, 0, 0));
    SetBkMode(hdc, TRANSPARENT);
    RECT labelRect = { x + 10, y + 5, x + width - 10, y + 25 };
    DrawTextA(hdc, label, -1, &labelRect, DT_LEFT);

    int BAR_WIDTH = (width - WIDTH_OFFSET * 2 - BAR_SPACING * (BANDS - 1)) / BANDS;
    int totalBarsWidth = BANDS * BAR_WIDTH + (BANDS - 1) * BAR_SPACING;
    int startX = x + (width - totalBarsWidth) / 2;
    int baseY = y + height - 30;

    for (int i = 0; i < BANDS; i++) {
        int barX = startX + i * (BAR_WIDTH + BAR_SPACING);

        int barHeight = GetBarHeightForChannel(i, channel);

        if (barHeight > 0) {
            maxBarHeight = height - 60;
            if (barHeight > maxBarHeight) barHeight = maxBarHeight;

            RGB rgb = GetBarColor(i, BANDS, barHeight, maxBarHeight);
            HBRUSH barBrush = CreateSolidBrush(RGB(rgb.r, rgb.g, rgb.b));
            RECT barRect;

            barRect.left = barX;
            barRect.right = barX + BAR_WIDTH;

            if (CENTER && channel == 1) {
                barRect.top = baseY - maxBarHeight;
                barRect.bottom = baseY - maxBarHeight + barHeight;
            }
            else {               
                barRect.top = baseY - barHeight;         
                barRect.bottom = baseY;
            }  

            FillRect(hdc, &barRect, barBrush);
            DeleteObject(barBrush);
        }

        if (!HIDE) {
            char text[50];
            FormatFrequencyRange(text, sizeof(text), bandBoundsHz[i], bandBoundsHz[i + 1]);
            SetTextColor(hdc, RGB(0, 0, 0));
            SetBkMode(hdc, TRANSPARENT);
            RECT textRect = { barX, baseY + 5, barX + BAR_WIDTH, baseY + 25 };
            DrawTextA(hdc, text, -1, &textRect, DT_CENTER);
        }      
    }
}

void DrawVisualizer(HDC hdc) {
    RECT clientRect;
    HWND hwnd = WindowFromDC(hdc);
    GetClientRect(hwnd, &clientRect);

    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP oldBitmap = SelectObject(memDC, memBitmap);

    HBRUSH bgBrush = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(memDC, &clientRect, bgBrush);
    DeleteObject(bgBrush);

    int visHeight = (height - 40) / 2;

    HFONT hOldFontMem = NULL;
    if (hFont) {
        hOldFontMem = SelectObject(memDC, hFont);
    }

    BOOL arraysAreEqual = TRUE;
    for (int i = 0; i < BANDS; i++) {
        if (barHeightsLeft[i] != barHeightsRight[i]) {
            arraysAreEqual = FALSE;
            break;
        }
    }

    if (arraysAreEqual) {
        OutputDebugStringA("ВНИМАНИЕ: barHeightsLeft и barHeightsRight идентичны!\n");
    }

    DrawSingleVisualizer(memDC, 0, 0, width, visHeight, "Левый канал", 0);
    DrawSingleVisualizer(memDC, 0, visHeight + 10, width, visHeight, "Правый канал", 1);

    if (hOldFontMem) {
        SelectObject(memDC, hOldFontMem);
    }

    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}

int GetBarHeightForChannel(int band, int channel) {
    if (channel == 0) {
        return barHeightsLeft[band];
    }
    else {
        return barHeightsRight[band];
    }
}

void CreateMyFont(int size) {
    HDC hdc = GetDC(NULL);
    int logPixels = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(NULL, hdc);

    hFont = CreateFont(
        -MulDiv(size, logPixels, 72),
        0, 0, 0,
        FW_NORMAL,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        L"Segoe UI"
    );
}

RGB HsvToRgb(float h, float s, float v)
{
    float c = v * s;
    float x = c * (1 - fabs(fmod(h / 60.0f, 2) - 1));
    float m = v - c;

    float r1, g1, b1;

    if (h < 60) { r1 = c; g1 = x; b1 = 0; }
    else if (h < 120) { r1 = x; g1 = c; b1 = 0; }
    else if (h < 180) { r1 = 0; g1 = c; b1 = x; }
    else if (h < 240) { r1 = 0; g1 = x; b1 = c; }
    else if (h < 300) { r1 = x; g1 = 0; b1 = c; }
    else { r1 = c; g1 = 0; b1 = x; }

    RGB rgb;
    rgb.r = (unsigned char)((r1 + m) * 255);
    rgb.g = (unsigned char)((g1 + m) * 255);
    rgb.b = (unsigned char)((b1 + m) * 255);

    return rgb;
}

RGB GetBarColor(int bandIndex, int bandCount, float energy, float maxEnergy)
{
    float H = (float)bandIndex / bandCount * 360.0f;

    float S = 1.0f;

    float Vtemp = energy / maxEnergy;
    float V = 0.3f + Vtemp * 0.7f;

    return HsvToRgb(H, S, V);
}
