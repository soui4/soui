#include "souistd.h"
#include "res.mgr/SSkinPool.h"
#include "core/SSkin.h"
#include "SApp.h"
#include "res.mgr/SUiDef.h"
#include "helper/SDpiScale.h"

SNSBEGIN

/**
 * @brief RAII guard for SUiDef's skin-domain lock.
 * @details All SSkinPool public APIs share this one recursive lock, which
 *          guards the skin domain (skin-pool registry, per-thread loading
 *          pool stack, and every pool map) and is separate from SUiDef's
 *          UI-definition lock (m_csUiDef) and font lock (m_csFont). Never
 *          acquire m_csUiDef while holding this lock. Same-thread reentry
 *          (LoadSkins -> PushLoadingSkinPool, GetSkin from within
 *          SUiDef::GetSkin) is legal. It is critical that Scale() does NOT
 *          call back into GETSKIN: SSkinPool::GetSkin holds this lock across
 *          Scale(), so a GETSKIN there would acquire m_csUiDef under the skin
 *          lock (inverted order) and risk an ABBA deadlock. When SUiDef has
 *          already been torn down (late shutdown) the guard degrades to a
 *          no-op: teardown is single-threaded, so there is nothing left to
 *          race with.
 */
class CSkinLock {
    SCriticalSection *m_pCs;

  public:
    CSkinLock()
    {
        SUiDef *pUiDef = GETUIDEF;
        if (pUiDef)
        {
            m_pCs = &pUiDef->GetSkinLock();
            m_pCs->Enter();
        }
        else
        {
            m_pCs = NULL;
        }
    }
    ~CSkinLock()
    {
        if (m_pCs)
            m_pCs->Leave();
    }
};

///////////////////////////////////////////////////////////////////////
/** SSkinPool */

SSkinPool::SSkinPool(BOOL bAutoScale)
    : m_bAutoScale(bAutoScale)
{
    m_pFunOnKeyRemoved = OnKeyRemoved;
}

SSkinPool::~SSkinPool()
{
#ifdef _DEBUG
    // Query which skins were never used during runtime, and output the result to Output
    SSLOGD() << "####Detecting Defined Skin Usage BEGIN";
    SPOSITION pos = m_mapNamedObj->GetStartPosition();
    while (pos)
    {
        SkinKey skinKey = m_mapNamedObj->GetNextKey(pos);
        if (!m_mapSkinUseCount.Lookup(skinKey))
        {
            SSLOGD() << "skin of [" << skinKey.strName.c_str() << "." << skinKey.scale << "] was not used.";
        }
    }
    SSLOGD() << "!!!!Detecting Defined Skin Usage END";
#endif
}

ISkinObj *SSkinPool::_LoadSkin(SXmlNode xmlSkin, int nScale)
{
    SStringW strTypeName = xmlSkin.name();
    SStringW strSkinName = xmlSkin.attribute(L"name").value();

    if (strSkinName.IsEmpty() || strTypeName.IsEmpty())
    {
        return NULL;
    }

    ISkinObj *pSkin = SApplication::getSingleton().CreateSkinByName(strTypeName);
    if (pSkin)
    {
        pSkin->InitFromXml(&xmlSkin);
        if (nScale != -1 && pSkin->GetScale() == 100)
        {
            pSkin->SetScale(nScale);
        }
        SkinKey key = { strSkinName, pSkin->GetScale() };
        {
            CSkinLock lock;
            if (HasKey(key))
            {
                SSLOGW() << "load skin duplicated found,type=" << strTypeName << " name=" << strSkinName;
                pSkin->Release();
                return NULL;
            }
            AddKeyObject(key, pSkin);
        }
    }
    else
    {
        SSLOGW() << "load skin error,type=" << strTypeName << " name=" << strSkinName;
    }
    return pSkin;
}

int SSkinPool::_LoadSkins(SXmlNode xmlNode)
{
    int nLoaded = 0;
    SStringW strSkinName, strTypeName;

    int scale = xmlNode.attribute(L"scale").as_int(-1);
    SXmlNode xmlSkin = xmlNode.first_child();
    while (xmlSkin)
    {
        SStringW strName = xmlSkin.name();
        if (strName.CompareNoCase(L"skin") == 0)
        {
            nLoaded += _LoadSkins(xmlSkin);
        }
        else
        {
            ISkinObj *pSkin = _LoadSkin(xmlSkin, scale);
            if (pSkin)
                nLoaded++;
        }
        xmlSkin = xmlSkin.next_sibling();
    }
    return nLoaded;
}

int SSkinPool::LoadSkins(IXmlNode *xmlNode)
{
    if (!xmlNode)
        return 0;
    // Register on this thread's loading stack (not the global registry) so
    // skins can reference other skins in the same pool while it is built,
    // without exposing a half-built private UiDef pool to other threads.
    GETUIDEF->PushLoadingSkinPool(this);
    int nLoaded = _LoadSkins(SXmlNode(xmlNode));
    GETUIDEF->PopLoadingSkinPool(this);
    return nLoaded;
}

BOOL SSkinPool::AddSkin(ISkinObj *pSkin)
{
    SkinKey key = { pSkin->GetName(), pSkin->GetScale() };
    CSkinLock lock;
    if (HasKey(key))
        return FALSE;
    AddKeyObject(key, pSkin);
    pSkin->AddRef();
    return TRUE;
}

BOOL SSkinPool::RemoveSkin(THIS_ ISkinObj *pSkin)
{
    SkinKey key = { pSkin->GetName(), pSkin->GetScale() };
    CSkinLock lock;
    return !!RemoveKeyObject(key);
}

ISkinObj *SSkinPool::GetSkin(LPCWSTR strSkinName, int nScale)
{
    SkinKey key = { strSkinName, nScale };
    CSkinLock lock;
    if (!HasKey(key))
    {
        if (!m_bAutoScale)
            return NULL;

        nScale = SDpiScale::NormalizeScale(nScale);
        key.scale = nScale;
        if (!HasKey(key))
        {
            const int kMaxBuiltinScales = 20;
            SASSERT(SDpiScale::GetBuiltinScaleCount() <= kMaxBuiltinScales);
            int nScales[kMaxBuiltinScales] = { 0 };
            int findScales = 0;
            int bestScale = 0;
            for (int i = SDpiScale::GetBuiltinScaleCount() - 1; i >= 0; i--)
            {
                key.scale = SDpiScale::GetBuiltinScales()[i];
                if (HasKey(key))
                {
                    nScales[findScales++] = key.scale;
                    if (nScale > key.scale)
                    {
                        if (nScale % key.scale == 0)
                        {
                            bestScale = key.scale;
                            break;
                        }
                    }
                    else
                    {
                        if (key.scale % nScale == 0)
                        {
                            bestScale = key.scale;
                            break;
                        }
                    }
                }
            }
            if (findScales == 0)
                return NULL;
            if (bestScale == 0)
                bestScale = nScales[0];
            key.scale = bestScale;
            ISkinObj *pSkinSrc = GetKeyObject(key);
            SASSERT(pSkinSrc);
            ISkinObj *pSkin = pSkinSrc->Scale(nScale);
            if (pSkin)
            {
                key.scale = nScale;
                AddKeyObject(key, pSkin);
            }
        }
    }
#ifdef _DEBUG
    m_mapSkinUseCount[key]++;
#endif
    return GetKeyObject(key);
}

void SSkinPool::OnKeyRemoved(const SSkinPtr &obj)
{
    obj->Release();
}

void SSkinPool::RemoveAll(THIS)
{
    CSkinLock lock;
    SCmnMap<SSkinPtr, SkinKey>::RemoveAll();
}

SNSEND