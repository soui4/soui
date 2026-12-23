#include "gdialpha.h"
#ifdef _WIN32
#include <malloc.h>
SNSBEGIN

#define  MAX_ALPHABUF    1<<16

BYTE CGdiAlpha::s_byAlphaBack[MAX_ALPHABUF];

LPBYTE CGdiAlpha::ALPHABACKUP(BITMAP *pBitmap,int x,int y,int cx,int cy)
{
    LPBYTE lpAlpha=s_byAlphaBack;
    if(x+cx>=pBitmap->bmWidth) cx=pBitmap->bmWidth-x;
    if(y+cy>=pBitmap->bmHeight) cy=pBitmap->bmHeight-y;
    if(cx<0 || cy<0 ||pBitmap->bmBits==NULL) return NULL;

    if(cx*cy>MAX_ALPHABUF) lpAlpha=(LPBYTE)malloc(cx*cy);
    LPBYTE lpBits=NULL;
    for(int iRow=0; iRow<cy; iRow++)
    {
        lpBits=(LPBYTE)pBitmap->bmBits+(y+iRow)*pBitmap->bmWidth*4+x*4;
        lpBits+=3;
        for(int iCol=0; iCol<cx; iCol++)
        {
            lpAlpha[iRow*cx+iCol]=*lpBits;
            lpBits+=4;
        }
    }
    return lpAlpha;
}

//恢复位图的Alpha通道，并按恢复后的Alpha重新预乘RGB。
//GDI绘制直接写入直通色（且会把alpha字节清0），若该像素表面原本是半透明(alpha<255)，
//只恢复alpha会留下“alpha<255 但RGB未按alpha缩放”的非法预乘值，
//后续AlphaBlend按预乘解释时会溢出成黑色/乱色，因此这里同步修正RGB。
void CGdiAlpha::ALPHARESTORE(BITMAP *pBitmap,int x,int y,int cx,int cy,LPBYTE lpAlpha)
{
    if(x+cx>=pBitmap->bmWidth) cx=pBitmap->bmWidth-x;
    if(y+cy>=pBitmap->bmHeight) cy=pBitmap->bmHeight-y;
    if(cx<0 || cy<0) return;
    LPBYTE lpBits=NULL;
    for(int iRow=0; iRow<cy; iRow++)
    {
        lpBits=(LPBYTE)pBitmap->bmBits+(y+iRow)*pBitmap->bmWidth*4+x*4;
        LPBYTE lpAlphaRow=lpAlpha+iRow*cx;
        for(int iCol=0; iCol<cx; iCol++)
        {
            const BYTE a=lpAlphaRow[iCol];
            lpBits[3]=a;
            if(a!=255)
            {
                if(a==0)
                {
                    lpBits[0]=0;
                    lpBits[1]=0;
                    lpBits[2]=0;
                }else
                {
                    lpBits[0]=(BYTE)((lpBits[0]*a+127)/255);
                    lpBits[1]=(BYTE)((lpBits[1]*a+127)/255);
                    lpBits[2]=(BYTE)((lpBits[2]*a+127)/255);
                }
            }
            lpBits+=4;
        }
    }
    if(lpAlpha!=s_byAlphaBack)    free(lpAlpha);
}

BOOL CGdiAlpha::AlphaBackup(HDC hdc,LPCRECT pRect,ALPHAINFO &alphaInfo)
{
    alphaInfo.lpBuf=NULL;
    HBITMAP hBmp=(HBITMAP)GetCurrentObject(hdc,OBJ_BITMAP);
    SASSERT(hBmp);
    GetObject(hBmp,sizeof(BITMAP),&alphaInfo.bm);

    if(alphaInfo.bm.bmBitsPixel!=32) return FALSE;
    alphaInfo.rc=*pRect;
    //draw rectangle need extend the right and bottom 1 px;
    alphaInfo.rc.right ++;
    alphaInfo.rc.bottom ++;
    POINT pt;
    GetViewportOrgEx(hdc,&pt);
    RECT rcImg= {0,0,alphaInfo.bm.bmWidth,alphaInfo.bm.bmHeight};
    OffsetRect(&alphaInfo.rc,pt.x,pt.y);
    IntersectRect(&alphaInfo.rc,&alphaInfo.rc,&rcImg);
    alphaInfo.lpBuf=ALPHABACKUP(&alphaInfo.bm,alphaInfo.rc.left,alphaInfo.rc.top,alphaInfo.rc.right - alphaInfo.rc.left, alphaInfo.rc.bottom - alphaInfo.rc.top);
    return TRUE;
}

void CGdiAlpha::AlphaRestore(ALPHAINFO &alphaInfo)
{
    if(!alphaInfo.lpBuf) return;
    ALPHARESTORE(&alphaInfo.bm,alphaInfo.rc.left,alphaInfo.rc.top,alphaInfo.rc.right - alphaInfo.rc.left, alphaInfo.rc.bottom - alphaInfo.rc.top,alphaInfo.lpBuf);
}

SNSEND

#endif //_WIN32