#pragma once

// Owns the SOUI engine and resource providers. Kept separate from UI code so
// the window can be tested or reused without re-implementing bootstrap logic.
class WxApp
{
public:
    WxApp();
    ~WxApp();

    BOOL Init(HINSTANCE hInstance);
    BOOL LoadResources();
    SApplication *GetApp() const { return m_pApp; }

private:
    SComMgr m_comMgr;
    SApplication *m_pApp;
    SouiFactory m_factory;
};
