#include "Shape.h"
#include <cstdlib>

void PointShape::Show(HDC hdc) const {
    SetPixel(hdc, xs1, ys1, RGB(0, 0, 0));
}

void PointShape::DrawRubber(HDC hdc) const {
    SetPixel(hdc, xs2, ys2, RGB(0, 0, 0));
}

void LineShape::Show(HDC hdc) const {
    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    MoveToEx(hdc, xs1, ys1, nullptr);
    LineTo(hdc, xs2, ys2);

    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

void LineShape::DrawRubber(HDC hdc) const {
    MoveToEx(hdc, xs1, ys1, nullptr);
    LineTo(hdc, xs2, ys2);
}

void RectShape::Show(HDC hdc) const {
    long left = 2 * xs1 - xs2;
    long top = 2 * ys1 - ys2;
    long right = xs2;
    long bottom = ys2;

    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HBRUSH hBrush = CreateSolidBrush(RGB(144, 238, 144));

    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);

    Rectangle(hdc, left, top, right, bottom);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hBrush);
    DeleteObject(hPen);
}

void RectShape::DrawRubber(HDC hdc) const {
    long left = 2 * xs1 - xs2;
    long top = 2 * ys1 - ys2;
    Rectangle(hdc, left, top, xs2, ys2);
}

void EllipseShape::Show(HDC hdc) const {
    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HBRUSH hBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);

    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);

    Ellipse(hdc, xs1, ys1, xs2, ys2);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

void EllipseShape::DrawRubber(HDC hdc) const {
    Ellipse(hdc, xs1, ys1, xs2, ys2);
}

void LineWithCirclesShape::Show(HDC hdc) const {
    const long savedX1 = xs1, savedY1 = ys1, savedX2 = xs2, savedY2 = ys2;
    const long r = 6;

    LineShape::Show(hdc);

    const_cast<LineWithCirclesShape*>(this)->Set(savedX1 - r, savedY1 - r, savedX1 + r, savedY1 + r);
    EllipseShape::Show(hdc);

    const_cast<LineWithCirclesShape*>(this)->Set(savedX2 - r, savedY2 - r, savedX2 + r, savedY2 + r);
    EllipseShape::Show(hdc);

    const_cast<LineWithCirclesShape*>(this)->Set(savedX1, savedY1, savedX2, savedY2);
}

void LineWithCirclesShape::DrawRubber(HDC hdc) const {
    const long savedX1 = xs1, savedY1 = ys1, savedX2 = xs2, savedY2 = ys2;
    const long r = 6;

    LineShape::DrawRubber(hdc);

    const_cast<LineWithCirclesShape*>(this)->Set(savedX1 - r, savedY1 - r, savedX1 + r, savedY1 + r);
    EllipseShape::DrawRubber(hdc);

    const_cast<LineWithCirclesShape*>(this)->Set(savedX2 - r, savedY2 - r, savedX2 + r, savedY2 + r);
    EllipseShape::DrawRubber(hdc);

    const_cast<LineWithCirclesShape*>(this)->Set(savedX1, savedY1, savedX2, savedY2);
}

void CubeWireframeShape::Show(HDC hdc) const {
    const long cx = xs1;
    const long cy = ys1;
    const long halfW = (xs2 - xs1);
    const long halfH = (ys2 - ys1);

    const long fLeft = cx - halfW;
    const long fTop = cy - halfH;
    const long fRight = cx + halfW;
    const long fBottom = cy + halfH;

    const long d = 18;
    const long bLeft = fLeft + d;
    const long bTop = fTop - d;
    const long bRight = fRight + d;
    const long bBottom = fBottom - d;

    LineShape edge;

    edge.Set(bLeft, bTop, bRight, bTop);       edge.Show(hdc);
    edge.Set(bRight, bTop, bRight, bBottom);   edge.Show(hdc);
    edge.Set(bRight, bBottom, bLeft, bBottom); edge.Show(hdc);
    edge.Set(bLeft, bBottom, bLeft, bTop);     edge.Show(hdc);

    edge.Set(fLeft, fTop, fRight, fTop);       edge.Show(hdc);
    edge.Set(fRight, fTop, fRight, fBottom);   edge.Show(hdc);
    edge.Set(fRight, fBottom, fLeft, fBottom); edge.Show(hdc);
    edge.Set(fLeft, fBottom, fLeft, fTop);     edge.Show(hdc);

    edge.Set(fLeft, fTop, bLeft, bTop);          edge.Show(hdc);
    edge.Set(fRight, fTop, bRight, bTop);       edge.Show(hdc);
    edge.Set(fRight, fBottom, bRight, bBottom); edge.Show(hdc);
    edge.Set(fLeft, fBottom, bLeft, bBottom);    edge.Show(hdc);
}

void CubeWireframeShape::DrawRubber(HDC hdc) const {
    const long cx = xs1;
    const long cy = ys1;
    const long halfW = (xs2 - xs1);
    const long halfH = (ys2 - ys1);

    const long fLeft = cx - halfW;
    const long fTop = cy - halfH;
    const long fRight = cx + halfW;
    const long fBottom = cy + halfH;

    const long d = 18;
    const long bLeft = fLeft + d;
    const long bTop = fTop - d;
    const long bRight = fRight + d;
    const long bBottom = fBottom - d;

    LineShape edge;

    edge.Set(bLeft, bTop, bRight, bTop);       edge.DrawRubber(hdc);
    edge.Set(bRight, bTop, bRight, bBottom);   edge.DrawRubber(hdc);
    edge.Set(bRight, bBottom, bLeft, bBottom); edge.DrawRubber(hdc);
    edge.Set(bLeft, bBottom, bLeft, bTop);     edge.DrawRubber(hdc);

    edge.Set(fLeft, fTop, fRight, fTop);       edge.DrawRubber(hdc);
    edge.Set(fRight, fTop, fRight, fBottom);   edge.DrawRubber(hdc);
    edge.Set(fRight, fBottom, fLeft, fBottom); edge.DrawRubber(hdc);
    edge.Set(fLeft, fBottom, fLeft, fTop);     edge.DrawRubber(hdc);

    edge.Set(fLeft, fTop, bLeft, bTop);          edge.DrawRubber(hdc);
    edge.Set(fRight, fTop, bRight, bTop);       edge.DrawRubber(hdc);
    edge.Set(fRight, fBottom, bRight, bBottom); edge.DrawRubber(hdc);
    edge.Set(fLeft, fBottom, bLeft, bBottom);    edge.DrawRubber(hdc);
}