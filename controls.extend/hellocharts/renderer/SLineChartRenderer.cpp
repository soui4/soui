#include "stdafx.h"
#include "SLineChartRenderer.h"
#include "../view/SLineChartView.h"
#include <cmath>
#include <vector>

SNSBEGIN

// Static constants
const float SLineChartRenderer::DEFAULT_TOUCH_TOLERANCE_RADIUS = 15.0f;
const int SLineChartRenderer::DEFAULT_SELECTED_POINT_RADIUS_INCREASE = 2;
const COLORREF SLineChartRenderer::DEFAULT_SELECTED_POINT_COLOR = RGBA(255, 100, 100, 255);

namespace
{
struct SCubicPoint
{
    float x;
    float y;
};

static void CollectLinePoints(SChartComputator* pComputator, ISChart* pChart, SLine* pLine,
                              std::vector<SCubicPoint>& points)
{
    points.clear();
    if (!pComputator || !pChart || !pLine)
        return;
    CRect rcClient;
    pChart->GetRect(&rcClient);
    points.reserve(pLine->GetValueCount());
    for (size_t i = 0; i < pLine->GetValueCount(); ++i)
    {
        SPointValue* pValue = pLine->GetValue(i);
        if (!pValue)
            continue;
        SCubicPoint pt;
        pt.x = pComputator->ComputeRawX(pValue->GetX()) + rcClient.left;
        pt.y = pComputator->ComputeRawY(pValue->GetY()) + rcClient.top;
        points.push_back(pt);
    }
}

// Fritsch-Carlson monotone cubic Hermite slopes: smooth Bezier segments
// through every data point without overshooting local peaks/valleys.
static void ComputeCubicTangents(const std::vector<SCubicPoint>& points,
                                 std::vector<float>& tangents)
{
    size_t n = points.size();
    tangents.assign(n, 0.0f);
    if (n < 2)
        return;

    std::vector<float> slopes(n - 1, 0.0f);
    std::vector<float> dxs(n - 1, 0.0f);
    for (size_t i = 0; i + 1 < n; ++i)
    {
        float dx = points[i + 1].x - points[i].x;
        dxs[i] = dx;
        slopes[i] = dx != 0.0f ? (points[i + 1].y - points[i].y) / dx : 0.0f;
    }
    tangents[0] = slopes[0];
    tangents[n - 1] = slopes[n - 2];
    for (size_t i = 1; i + 1 < n; ++i)
    {
        if (slopes[i - 1] * slopes[i] <= 0.0f)
        {
            tangents[i] = 0.0f;
        }
        else
        {
            float h0 = dxs[i - 1];
            float h1 = dxs[i];
            tangents[i] = (h0 > 0.0f && h1 > 0.0f)
                ? (slopes[i - 1] * h1 + slopes[i] * h0) / (h0 + h1)
                : 0.0f;
        }
    }
    for (size_t i = 0; i + 1 < n; ++i)
    {
        float slope = slopes[i];
        if (slope == 0.0f)
        {
            tangents[i] = 0.0f;
            tangents[i + 1] = 0.0f;
            continue;
        }
        float a = tangents[i] / slope;
        float b = tangents[i + 1] / slope;
        if (a < 0.0f)
        {
            a = 0.0f;
            tangents[i] = 0.0f;
        }
        if (b < 0.0f)
        {
            b = 0.0f;
            tangents[i + 1] = 0.0f;
        }
        float sum = a * a + b * b;
        if (sum > 9.0f)
        {
            float tau = 3.0f / sqrtf(sum);
            tangents[i] = tau * a * slope;
            tangents[i + 1] = tau * b * slope;
        }
    }
}

static void AppendCubicPath(IPathS* pPath, const std::vector<SCubicPoint>& points)
{
    if (!pPath || points.size() < 2)
        return;
    std::vector<float> tangents;
    ComputeCubicTangents(points, tangents);
    pPath->moveTo(points[0].x, points[0].y);
    for (size_t i = 0; i + 1 < points.size(); ++i)
    {
        float dx = points[i + 1].x - points[i].x;
        if (dx <= 0.0f)
        {
            pPath->lineTo(points[i + 1].x, points[i + 1].y);
            continue;
        }
        float h = dx / 3.0f;
        pPath->cubicTo(points[i].x + h, points[i].y + tangents[i] * h,
                       points[i + 1].x - h, points[i + 1].y - tangents[i + 1] * h,
                       points[i + 1].x, points[i + 1].y);
    }
}
static float ComputeRevealX(const std::vector<SCubicPoint>& points, float progress)
{
    if (points.empty())
        return 0.0f;
    float minX = points[0].x;
    float maxX = points[0].x;
    for (size_t i = 1; i < points.size(); ++i)
    {
        if (points[i].x < minX)
            minX = points[i].x;
        if (points[i].x > maxX)
            maxX = points[i].x;
    }
    return minX + (maxX - minX) * progress;
}

static float ComputePointRevealScale(float revealX, float pointX)
{
    if (pointX > revealX)
        return 0.0f;
    float t = (revealX - pointX) / 18.0f;
    if (t > 1.0f)
        t = 1.0f;
    float inv = 1.0f - t;
    float eased = 1.0f - inv * inv * inv;
    return 0.25f + 0.75f * eased;
}
} // namespace

//////////////////////////////////////////////////////////////////////////
// SLineChartRenderer implementation

SLineChartRenderer::SLineChartRenderer(ISChart* pChart, SLineChartView* pLineChartView)
    : SChartRenderer(pChart)
    , m_pLineChartView(pLineChartView)
    , m_touchToleranceRadius(DEFAULT_TOUCH_TOLERANCE_RADIUS)
{
}

SLineChartRenderer::~SLineChartRenderer()
{
}

void SLineChartRenderer::Draw(IRenderTarget* pRT)
{
    if (!pRT || !m_pChart)
        return;
    DrawLines(pRT);
}

void SLineChartRenderer::DrawUnclipped(IRenderTarget* pRT)
{
    // Draw any unclipped elements here (like tooltips)
    // For now, this is empty
}

BOOL SLineChartRenderer::IsTouched(float touchX, float touchY)
{
    SLineChartData* pData = GetLineChartData();
    if (!pData || !m_pChart)
        return FALSE;
        
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return FALSE;
    CRect rcClient;
    m_pChart->GetRect(&rcClient);    
    touchX -= rcClient.left;
    touchY -= rcClient.top;    
    // Check each line and point
    for (size_t lineIndex = 0; lineIndex < pData->GetLineCount(); ++lineIndex)
    {
        SLine* pLine = pData->GetLine(lineIndex);
        if (!pLine)
            continue;
            
        for (size_t pointIndex = 0; pointIndex < pLine->GetValueCount(); ++pointIndex)
        {
            SPointValue* pValue = pLine->GetValue(pointIndex);
            if (!pValue)
                continue;
                
            if (IsPointTouched(pValue, touchX, touchY, m_touchToleranceRadius))
            {
                m_selectedValue.Set((int)lineIndex, (int)pointIndex);
                return TRUE;
            }
        }
    }
    
    // No point was touched, clear selection
    m_selectedValue.Clear();
    return FALSE;
}

void SLineChartRenderer::DrawLines(IRenderTarget* pRT)
{
    SLineChartData* pData = GetLineChartData();
    if (!pData)
        return;
        
    for (size_t i = 0; i < pData->GetLineCount(); ++i)
    {
        SLine* pLine = pData->GetLine(i);
        if (pLine)
        {
            DrawLine(pRT, pLine, (int)i);
        }
    }
}

void SLineChartRenderer::DrawLine(IRenderTarget* pRT, SLine* pLine, int lineIndex)
{
    if (!pRT || !pLine || pLine->GetValueCount() < 2 || !m_pChart)
        return;

    SLineChartData* pData = GetLineChartData();
    float fProgress = pData ? pData->GetAnimationProgress() : 1.0f;
    // 进度 clamp 到 [0,1]；进度 0 也走揭示路径（revealX 落在首点，只露出起点
    // 那一小段），不能直接 return：InitializeAnimation 会把进度置 0，直接返回
    // 会让动画首帧整条线消失、闪空一帧。
    if (fProgress < 0.0f)
        fProgress = 0.0f;
    else if (fProgress > 1.0f)
        fProgress = 1.0f;

    // Reveal curve and area from left to right, like modern chart libraries.
    BOOL bAnimating = fProgress < 1.0f;
    if (bAnimating)
    {
        SChartComputator* pComputator = m_pChart->GetChartComputator();
        std::vector<SCubicPoint> points;
        CollectLinePoints(pComputator, m_pChart, pLine, points);
        if (points.empty())
            return;
        float fRevealX = ComputeRevealX(points, fProgress);
        CRect rcClient;
        m_pChart->GetRect(&rcClient);
        // 裁剪矩形是"客户区与 [.., revealX] 的交集"：右边界既要 +1 覆盖抗锯齿
        // 边缘，也要钳在客户区内（数据点/绘图区退化时 revealX 可能落在区外）。
        int nClipRight = (int)fRevealX + 1;
        if (nClipRight > rcClient.right)
            nClipRight = rcClient.right;
        if (nClipRight < rcClient.left)
            nClipRight = rcClient.left;
        CRect rcClip = rcClient;
        rcClip.right = nClipRight;
        pRT->PushClipRect(&rcClip, RGN_AND);
    }

    // Draw line area (fill) first if enabled
    if (pLine->IsFilled())
    {
        DrawLineArea(pRT, pLine);
    }
    
    // Draw line path
    if (pLine->IsCubic())
    {
        DrawCubicLinePath(pRT, pLine);
    }
    else
    {
        DrawLinePath(pRT, pLine);
    }

    if (bAnimating)
        pRT->PopClip();
    
    // Draw points if enabled
    if (pLine->HasPoints())
    {
        DrawLinePoints(pRT, pLine, lineIndex);
    }
    
    // Draw labels if enabled
    if (pLine->HasLabels())
    {
        DrawPointLabels(pRT, pLine);
    }
}

void SLineChartRenderer::DrawLinePath(IRenderTarget* pRT, SLine* pLine)
{
    if (!pRT || !pLine || !m_pChart)
        return;
        
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return;
        
    // Create pen for line
    SAutoRefPtr<IPenS> pen,oldPen;
    pRT->CreatePen(PS_SOLID, pLine->GetColor(), pLine->GetStrokeWidth(), &pen);
    pRT->SelectObject(pen,(IRenderObj**)&oldPen);
    
    // Draw line segments
    BOOL bFirst = TRUE;
    for (size_t i = 0; i < pLine->GetValueCount(); ++i)
    {
        SPointValue* pValue = pLine->GetValue(i);
        if (!pValue)
            continue;
            
        float pixelX = pComputator->ComputeRawX(pValue->GetX());
        float pixelY = pComputator->ComputeRawY(pValue->GetY());

        // Add window client offset for SOUI coordinate system
        CRect rcClient;
        m_pChart->GetRect(&rcClient);
        POINT point = {(int)(pixelX + rcClient.left), (int)(pixelY + rcClient.top)};

        if (bFirst)
        {
            pRT->MoveToEx(point, NULL);
            bFirst = FALSE;
        }
        else
        {
            pRT->LineTo(point);
        }
    }
    
    pRT->SelectObject(oldPen);
}

void SLineChartRenderer::DrawCubicLinePath(IRenderTarget* pRT, SLine* pLine)
{
    if (!pRT || !pLine || !m_pChart)
        return;
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return;

    std::vector<SCubicPoint> points;
    CollectLinePoints(pComputator, m_pChart, pLine, points);
    if (points.size() < 2)
        return;

    SAutoRefPtr<IPathS> path;
    GETRENDERFACTORY->CreatePath(&path);
    if (!path)
        return;
    AppendCubicPath(path, points);

    SAutoRefPtr<IPenS> pen, oldPen;
    pRT->CreatePen(PS_SOLID, pLine->GetColor(), pLine->GetStrokeWidth(), &pen);
    if (!pen)
        return;
    pRT->SelectObject(pen, (IRenderObj**)&oldPen);
    pRT->DrawPath(path, NULL);
    pRT->SelectObject(oldPen);
}

void SLineChartRenderer::DrawLineArea(IRenderTarget* pRT, SLine* pLine)
{
    if (!pRT || !pLine || !m_pChart)
        return;
        
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return;
        
    SLineChartData* pData = GetLineChartData();
    if (!pData)
        return;
        
    // Create brush for area fill
    COLORREF fillColor = pLine->GetColor();
    BYTE alpha = (BYTE)(255 - pLine->GetAreaTransparency());

    // Extract RGBA components and apply area transparency
    BYTE r = GetRValue(fillColor);
    BYTE g = GetGValue(fillColor);
    BYTE b = GetBValue(fillColor);
    BYTE originalAlpha = (fillColor >> 24) & 0xFF;

    // If original alpha is 0, it means RGB was used, set to full opacity
    if (originalAlpha == 0) originalAlpha = 255;

    // Apply area transparency to the alpha
    alpha = (BYTE)((originalAlpha * alpha) / 255);
    fillColor = RGBA(r, g, b, alpha);
    
    SAutoRefPtr<IBrushS> brush,oldBrush;
    pRT->CreateSolidColorBrush(fillColor, &brush);
    pRT->SelectObject(brush,(IRenderObj**)&oldBrush);
    
    // Get window client offset for SOUI coordinate system
    CRect rcClient;
    m_pChart->GetRect(&rcClient);

    if (pLine->IsCubic())
    {
        std::vector<SCubicPoint> cubicPoints;
        CollectLinePoints(pComputator, m_pChart, pLine, cubicPoints);
        if (cubicPoints.size() >= 2)
        {
            SAutoRefPtr<IPathS> path;
            GETRENDERFACTORY->CreatePath(&path);
            if (path)
            {
                AppendCubicPath(path, cubicPoints);
                float basePixelY = pComputator->ComputeRawY(pData->GetBaseValue()) + rcClient.top;
                path->lineTo(cubicPoints.back().x, basePixelY);
                path->lineTo(cubicPoints.front().x, basePixelY);
                path->close();
                pRT->FillPath(path);
            }
        }
        pRT->SelectObject(oldBrush);
        return;
    }

    // Create polygon points for filled area
    std::vector<POINT> points;

    // Add line points
    for (size_t i = 0; i < pLine->GetValueCount(); ++i)
    {
        SPointValue* pValue = pLine->GetValue(i);
        if (!pValue)
            continue;

        float pixelX = pComputator->ComputeRawX(pValue->GetX());
        float pixelY = pComputator->ComputeRawY(pValue->GetY());

        POINT pt1 = { (int)(pixelX + rcClient.left), (int)(pixelY + rcClient.top) };
        points.push_back(pt1);
    }
    
    // Add base line points (in reverse order)
    float basePixelY = pComputator->ComputeRawY(pData->GetBaseValue());
    for (int i = (int)pLine->GetValueCount() - 1; i >= 0; --i)
    {
        SPointValue* pValue = pLine->GetValue(i);
        if (!pValue)
            continue;
            
        float pixelX = pComputator->ComputeRawX(pValue->GetX());
        POINT pt2 = { (int)(pixelX + rcClient.left), (int)(basePixelY + rcClient.top) };
        points.push_back(pt2);
    }
    
    // Draw filled polygon
    if (points.size() >= 3)
    {
        pRT->FillPolygon(&points[0], points.size());
    }
    
    pRT->SelectObject(oldBrush);
}

void SLineChartRenderer::DrawLinePoints(IRenderTarget* pRT, SLine* pLine, int lineIndex)
{
    if (!pRT || !pLine || !m_pChart)
        return;
        
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return;

    SLineChartData* pData = GetLineChartData();
    float fProgress = pData ? pData->GetAnimationProgress() : 1.0f;
    // 进度 0 与 DrawLine 同口径：走揭示路径而不是整段跳过，避免首帧整条线/点/
    // 标签一起消失，也让起点和折线在 revealX 处的节奏保持连续。
    if (fProgress < 0.0f)
        fProgress = 0.0f;
    else if (fProgress > 1.0f)
        fProgress = 1.0f;
    BOOL bAnimating = fProgress < 1.0f;
    float fRevealX = 0.0f;
    CRect rcClient;
    if (bAnimating)
    {
        std::vector<SCubicPoint> points;
        CollectLinePoints(pComputator, m_pChart, pLine, points);
        if (points.empty())
            return;
        fRevealX = ComputeRevealX(points, fProgress);
        m_pChart->GetRect(&rcClient);
    }
        
    for (size_t pointIndex = 0; pointIndex < pLine->GetValueCount(); ++pointIndex)
    {
        SPointValue* pValue = pLine->GetValue(pointIndex);
        if (!pValue)
            continue;
            
        BOOL bSelected = (m_selectedValue.IsSet() && 
                         m_selectedValue.GetFirstIndex() == lineIndex &&
                         m_selectedValue.GetSecondIndex() == (int)pointIndex);
        
        COLORREF pointColor = pValue->HasCustomColor() ? pValue->GetColor() : pLine->GetColor();
        int pointRadius = pLine->GetPointRadius();

        if (bAnimating)
        {
            float pixelX = pComputator->ComputeRawX(pValue->GetX()) + rcClient.left;
            float factor = ComputePointRevealScale(fRevealX, pixelX);
            if (factor <= 0.0f)
                continue;
            pointRadius = (int)(pointRadius * factor + 0.5f);
            if (pointRadius < 1)
                pointRadius = 1;
        }
        
        if (bSelected)
        {
            pointColor = DEFAULT_SELECTED_POINT_COLOR;
            pointRadius += DEFAULT_SELECTED_POINT_RADIUS_INCREASE;
        }
        
        DrawPoint(pRT, pValue, pointRadius, pointColor, bSelected);
    }
}

void SLineChartRenderer::DrawPoint(IRenderTarget* pRT, SPointValue* pValue, int pointRadius, 
                                  COLORREF color, BOOL bSelected)
{
    if (!pRT || !pValue || !m_pChart)
        return;
        
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return;
        
    float pixelX = pComputator->ComputeRawX(pValue->GetX());
    float pixelY = pComputator->ComputeRawY(pValue->GetY());

    // Add window client offset for SOUI coordinate system
    CRect rcClient;
    m_pChart->GetRect(&rcClient);
    pixelX += rcClient.left;
    pixelY += rcClient.top;

    CRect pointRect((int)pixelX - pointRadius, (int)pixelY - pointRadius,
                   (int)pixelX + pointRadius, (int)pixelY + pointRadius);
    
    // Create brush and pen
    SAutoRefPtr<IBrushS> brush,oldBrush;
    pRT->CreateSolidColorBrush(color, &brush);
    pRT->SelectObject(brush,(IRenderObj**)&oldBrush);
    
    SAutoRefPtr<IPenS> pen,oldPen;
    pRT->CreatePen(PS_SOLID, color, 1, &pen);
    pRT->SelectObject(pen,(IRenderObj**)&oldPen);
    
    // Draw circle
    pRT->FillEllipse(&pointRect);
    pRT->DrawEllipse(&pointRect);
    
    pRT->SelectObject(oldBrush);
    pRT->SelectObject(oldPen);
}

void SLineChartRenderer::DrawPointLabels(IRenderTarget* pRT, SLine* pLine)
{
    if (!pRT || !pLine || !m_pChart)
        return;
        
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return;

    SLineChartData* pData = GetLineChartData();
    float fProgress = pData ? pData->GetAnimationProgress() : 1.0f;
    // 进度 0 与 DrawLine 同口径：走揭示路径而不是整段跳过，避免首帧整条线/点/
    // 标签一起消失，也让起点和折线在 revealX 处的节奏保持连续。
    if (fProgress < 0.0f)
        fProgress = 0.0f;
    else if (fProgress > 1.0f)
        fProgress = 1.0f;
    BOOL bAnimating = fProgress < 1.0f;
    float fRevealX = 0.0f;
    CRect rcClient;
    if (bAnimating)
    {
        std::vector<SCubicPoint> points;
        CollectLinePoints(pComputator, m_pChart, pLine, points);
        if (points.empty())
            return;
        fRevealX = ComputeRevealX(points, fProgress);
        m_pChart->GetRect(&rcClient);
    }
        
    for (size_t i = 0; i < pLine->GetValueCount(); ++i)
    {
        SPointValue* pValue = pLine->GetValue(i);
        if (pValue && !pValue->GetLabel().IsEmpty())
        {
            if (bAnimating)
            {
                float pixelX = pComputator->ComputeRawX(pValue->GetX()) + rcClient.left;
                if (ComputePointRevealScale(fRevealX, pixelX) <= 0.0f)
                    continue;
            }
            DrawPointLabel(pRT, pValue);
        }
    }
}

void SLineChartRenderer::DrawPointLabel(IRenderTarget* pRT, SPointValue* pValue)
{
    if (!pRT || !pValue || !m_pChart)
        return;
        
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return;
        
    float pixelX = pComputator->ComputeRawX(pValue->GetX());
    float pixelY = pComputator->ComputeRawY(pValue->GetY());
    
    CRect textRect((int)pixelX - 50, (int)pixelY - 30, 
                  (int)pixelX + 50, (int)pixelY - 10);
    
    pRT->DrawText(pValue->GetLabel(), pValue->GetLabel().GetLength(), 
                 &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

BOOL SLineChartRenderer::IsPointTouched(SPointValue* pValue, float touchX, float touchY, float tolerance)
{
    if (!pValue || !m_pChart)
        return FALSE;
        
    SChartComputator* pComputator = m_pChart->GetChartComputator();
    if (!pComputator)
        return FALSE;
        
    float pixelX = pComputator->ComputeRawX(pValue->GetX());
    float pixelY = pComputator->ComputeRawY(pValue->GetY());
    
    float distance = CalculateDistance(pixelX, pixelY, touchX, touchY);
    return distance <= tolerance;
}

float SLineChartRenderer::CalculateDistance(float x1, float y1, float x2, float y2)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    return sqrtf(dx * dx + dy * dy);
}

SLineChartData* SLineChartRenderer::GetLineChartData() const
{
    if (m_pLineChartView)
    {
        return m_pLineChartView->GetLineChartData();
    }
    else if (m_pChart)
    {
        // For adapter mode (combo chart), get data directly from chart
        return (SLineChartData*)m_pChart->GetChartData();
    }
    return NULL;
}

SNSEND
