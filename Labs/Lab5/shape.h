#pragma once
#include <windows.h>

class Shape {
protected:
    long xs1 = 0, ys1 = 0, xs2 = 0, ys2 = 0;

public:
    virtual ~Shape() = default;

    void Set(long x1, long y1, long x2, long y2) {
        xs1 = x1;
        ys1 = y1;
        xs2 = x2;
        ys2 = y2;
    }

    virtual void Show(HDC hdc) const = 0;

    void Draw(HDC hdc) const {
        Show(hdc);
    }

    virtual void DrawRubber(HDC hdc) const = 0;
};

class PointShape : virtual public Shape {
public:
    void Show(HDC hdc) const override;
    void DrawRubber(HDC hdc) const override;
};

class LineShape : virtual public Shape {
public:
    void Show(HDC hdc) const override;
    void DrawRubber(HDC hdc) const override;
};

class RectShape : virtual public Shape {
public:
    void Show(HDC hdc) const override;
    void DrawRubber(HDC hdc) const override;
};

class EllipseShape : virtual public Shape {
public:
    void Show(HDC hdc) const override;
    void DrawRubber(HDC hdc) const override;
};

class LineWithCirclesShape : public LineShape, public EllipseShape {
public:
    void Show(HDC hdc) const override;
    void DrawRubber(HDC hdc) const override;
};

class CubeWireframeShape : public RectShape, public LineShape {
public:
    void Show(HDC hdc) const override;
    void DrawRubber(HDC hdc) const override;
};

