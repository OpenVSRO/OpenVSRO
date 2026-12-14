#include "Render.h"
#include "ThirdParty/zlib-1.1.4/zlib.h"
#include <vector>
#include <string.h>

int __cdecl RenderCaptcha(BYTE* buffer, long capacity, long width, long height,
    wchar_t* text, long, long, long rotation, long, long noise, long, long)
{
    if (!buffer || capacity < 9 || !text || width < 16 || height < 16 ||
        width > 512 || height > 128 || width * height > 65535 * 8 || wcslen(text) > 6)
        return 0;
    BITMAPINFO info; memset(&info, 0, sizeof(info));
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width; info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(NULL);
    if (!dc) return 0;
    DWORD* pixels = NULL;
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, (void**)&pixels, NULL, 0);
    if (!bitmap) { DeleteDC(dc); return 0; }
    HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
    PatBlt(dc, 0, 0, width, height, WHITENESS);
    int count = (int)wcslen(text);
    int fontSize = height * 2 / 3;
    int fit = width / (count + 1);
    if (fontSize > fit * 2) fontSize = fit * 2;
    HFONT font = CreateFontW(-fontSize, 0, rotation * 10, rotation * 10, FW_BOLD,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        NONANTIALIASED_QUALITY, DEFAULT_PITCH, L"Arial");
    if (!font) { SelectObject(dc, oldBitmap); DeleteObject(bitmap); DeleteDC(dc); return 0; }
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetTextColor(dc, RGB(0, 0, 0)); SetBkMode(dc, TRANSPARENT);
    RECT bounds = { 6, 4, width - 6, height - 4 };
    // IBUVStringSize=0 still needs a valid image packet for the confirmation dialog.
    BOOL drawn = count == 0 || DrawTextW(dc, text, count, &bounds, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    // Thin interference lines retain legibility while varying the generated image.
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    if (pen && count)
    {
        HGDIOBJ oldPen = SelectObject(dc, pen);
        for (int i = 0; i < 3; ++i)
        {
            int y = (noise + i * 17) % height;
            MoveToEx(dc, 0, y, NULL); LineTo(dc, width, (y + 13) % height);
        }
        SelectObject(dc, oldPen);
    }
    if (pen) DeleteObject(pen);
    GdiFlush();
    std::vector<BYTE> bits((width * height + 7) / 8, 0);
    for (long i = 0; i < width * height; ++i)
        if ((pixels[i] & 0xFF) >= 128) bits[i / 8] |= BYTE(1u << (i % 8));
    SelectObject(dc, oldFont); SelectObject(dc, oldBitmap);
    DeleteObject(font); DeleteObject(bitmap); DeleteDC(dc);
    if (!drawn) return 0;
    uLongf packed = capacity - 8;
    if (compress2(buffer + 8, &packed, &bits[0], (uLong)bits.size(), Z_BEST_COMPRESSION) != Z_OK ||
        packed > 65535 || bits.size() > 65535) return 0;
    WORD header[4] = { (WORD)packed, (WORD)bits.size(), (WORD)width, (WORD)height };
    memcpy(buffer, header, sizeof(header));
    return (int)packed + sizeof(header);
}
