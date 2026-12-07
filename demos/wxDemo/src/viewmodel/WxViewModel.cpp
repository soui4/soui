#include "stdafx.h"
#include "WxViewModel.h"
#include "WxRepository.h"
#include <string>

WxViewModel::WxViewModel()
    : m_currentSession(0)
    , m_selectedGroup(-1)
    , m_selectedContact(-1)
    , m_selectedFavorite(-1)
    , m_page(PageChat)
{
    WxRepository::LoadSessions(m_sessions);
    WxRepository::LoadContacts(m_contactGroups);
    WxRepository::LoadFavorites(m_favorites);
    RebuildSessions();
    RebuildContacts();
    RebuildFavorites();
}

WxViewModel::~WxViewModel()
{
}

void WxViewModel::AddListener(IWxViewModelListener *listener)
{
    if (!listener)
        return;
    std::vector<IWxViewModelListener *>::iterator it =
        std::find(m_listeners.begin(), m_listeners.end(), listener);
    if (it == m_listeners.end())
        m_listeners.push_back(listener);
}

void WxViewModel::RemoveListener(IWxViewModelListener *listener)
{
    std::vector<IWxViewModelListener *>::iterator it =
        std::find(m_listeners.begin(), m_listeners.end(), listener);
    if (it != m_listeners.end())
        m_listeners.erase(it);
}

void WxViewModel::NotifyPageChanged()
{
    for (size_t i = 0; i < m_listeners.size(); ++i)
        m_listeners[i]->OnPageChanged(m_page);
}

void WxViewModel::SetPage(int page)
{
    if (page < PageChat || page > PageSettings || page == m_page)
        return;
    m_page = page;
    NotifyPageChanged();
}

// --------------------------- sessions ---------------------------------------

static BOOL ContainsText(const SStringW &haystack, const SStringW &needle)
{
    if (needle.IsEmpty())
        return TRUE;
    std::wstring h(haystack.c_str());
    std::wstring n(needle.c_str());
    return h.find(n) != std::wstring::npos;
}

void WxViewModel::RebuildSessions()
{
    int oldIndex = m_currentSession;
    m_sessionIndices.clear();
    for (size_t i = 0; i < m_sessions.size(); ++i)
    {
        const WxSession &s = m_sessions[i];
        if (ContainsText(s.name, m_sessionKeyword) || ContainsText(s.preview, m_sessionKeyword))
            m_sessionIndices.push_back(static_cast<int>(i));
    }

    m_currentSession = 0;
    for (size_t i = 0; i < m_sessionIndices.size(); ++i)
    {
        if (m_sessionIndices[i] == oldIndex)
        {
            m_currentSession = static_cast<int>(i);
            break;
        }
    }
    if (!m_sessionIndices.empty() && m_currentSession >= static_cast<int>(m_sessionIndices.size()))
        m_currentSession = 0;
    if (m_sessionIndices.empty())
        m_currentSession = -1;

    for (size_t i = 0; i < m_listeners.size(); ++i)
    {
        m_listeners[i]->OnSessionListChanged();
        m_listeners[i]->OnCurrentSessionChanged();
        m_listeners[i]->OnMessageListChanged();
    }
}

int WxViewModel::GetSessionCount() const
{
    return static_cast<int>(m_sessionIndices.size());
}

const WxSession *WxViewModel::GetSessionAt(int pos) const
{
    if (pos < 0 || pos >= static_cast<int>(m_sessionIndices.size()))
        return NULL;
    return &m_sessions[m_sessionIndices[pos]];
}

WxSession *WxViewModel::CurrentSession()
{
    if (m_currentSession < 0 || m_currentSession >= static_cast<int>(m_sessionIndices.size()))
        return NULL;
    return &m_sessions[m_sessionIndices[m_currentSession]];
}

const WxSession *WxViewModel::GetCurrentSession() const
{
    return const_cast<WxViewModel *>(this)->CurrentSession();
}

void WxViewModel::SetSessionSearch(const SStringW &keyword)
{
    if (keyword == m_sessionKeyword)
        return;
    m_sessionKeyword = keyword;
    RebuildSessions();
}

void WxViewModel::SelectSession(int pos)
{
    if (pos < 0 || pos >= static_cast<int>(m_sessionIndices.size()) || pos == m_currentSession)
        return;
    m_currentSession = pos;
    WxSession *session = CurrentSession();
    if (session)
        session->unread = 0;

    for (size_t i = 0; i < m_listeners.size(); ++i)
    {
        m_listeners[i]->OnSessionListChanged();
        m_listeners[i]->OnCurrentSessionChanged();
        m_listeners[i]->OnMessageListChanged();
    }
}

int WxViewModel::GetMessageCount() const
{
    const WxSession *session = GetCurrentSession();
    return session ? static_cast<int>(session->messages.size()) : 0;
}

const WxMessage *WxViewModel::GetMessageAt(int pos) const
{
    const WxSession *session = GetCurrentSession();
    if (!session || pos < 0 || pos >= static_cast<int>(session->messages.size()))
        return NULL;
    return &session->messages[pos];
}

void WxViewModel::SendMessage(const SStringW &text)
{
    if (text.IsEmpty())
        return;
    WxSession *session = CurrentSession();
    if (!session)
        return;
    session->messages.push_back(WxMessage(WxMsgOut, text));
    session->preview = text;
    session->time = L"刚刚";

    // Keep the active search filter; just make sure the current session stays visible.
    const SStringW sessionId = session->id;
    m_sessionKeyword = SStringW();
    RebuildSessions();
    for (size_t i = 0; i < m_sessionIndices.size(); ++i)
    {
        if (m_sessions[m_sessionIndices[i]].id == sessionId)
        {
            m_currentSession = static_cast<int>(i);
            break;
        }
    }
    for (size_t i = 0; i < m_listeners.size(); ++i)
        m_listeners[i]->OnMessageListChanged();
}

void WxViewModel::AppendDemoMessage(const SStringW &text)
{
    WxSession *session = CurrentSession();
    if (!session)
        return;
    session->messages.push_back(WxMessage(WxMsgOut, text));
    session->preview = text;
    session->time = L"刚刚";
    for (size_t i = 0; i < m_listeners.size(); ++i)
    {
        m_listeners[i]->OnSessionListChanged();
        m_listeners[i]->OnMessageListChanged();
    }
}

// --------------------------- contacts ---------------------------------------

void WxViewModel::RebuildContacts()
{
    m_visibleGroups.clear();
    for (size_t g = 0; g < m_contactGroups.size(); ++g)
    {
        WxContactGroup group;
        group.title = m_contactGroups[g].title;
        for (size_t i = 0; i < m_contactGroups[g].items.size(); ++i)
        {
            const WxContact &c = m_contactGroups[g].items[i];
            if (ContainsText(c.name, m_contactKeyword) || ContainsText(c.wxid, m_contactKeyword))
                group.items.push_back(c);
        }
        if (!group.items.empty())
            m_visibleGroups.push_back(group);
    }

    if (m_visibleGroups.empty())
    {
        m_selectedGroup = -1;
        m_selectedContact = -1;
    }
    else if (m_selectedGroup < 0 || m_selectedGroup >= static_cast<int>(m_visibleGroups.size()))
    {
        m_selectedGroup = 0;
        m_selectedContact = 0;
    }
    else if (m_selectedContact < 0 ||
             m_selectedContact >= static_cast<int>(m_visibleGroups[m_selectedGroup].items.size()))
    {
        m_selectedContact = 0;
    }

    for (size_t i = 0; i < m_listeners.size(); ++i)
    {
        m_listeners[i]->OnContactListChanged();
        m_listeners[i]->OnContactSelectionChanged();
    }
}

void WxViewModel::SetContactSearch(const SStringW &keyword)
{
    if (keyword == m_contactKeyword)
        return;
    m_contactKeyword = keyword;
    RebuildContacts();
}

int WxViewModel::GetContactGroupCount() const
{
    return static_cast<int>(m_visibleGroups.size());
}

const WxContactGroup *WxViewModel::GetContactGroupAt(int pos) const
{
    if (pos < 0 || pos >= static_cast<int>(m_visibleGroups.size()))
        return NULL;
    return &m_visibleGroups[pos];
}

void WxViewModel::SelectContact(int group, int item)
{
    if (group < 0 || group >= static_cast<int>(m_visibleGroups.size()))
        return;
    if (item < 0 || item >= static_cast<int>(m_visibleGroups[group].items.size()))
        return;
    m_selectedGroup = group;
    m_selectedContact = item;
    for (size_t i = 0; i < m_listeners.size(); ++i)
        m_listeners[i]->OnContactSelectionChanged();
}

const WxContact *WxViewModel::GetSelectedContact() const
{
    if (m_selectedGroup < 0 || m_selectedGroup >= static_cast<int>(m_visibleGroups.size()))
        return NULL;
    if (m_selectedContact < 0 ||
        m_selectedContact >= static_cast<int>(m_visibleGroups[m_selectedGroup].items.size()))
        return NULL;
    return &m_visibleGroups[m_selectedGroup].items[m_selectedContact];
}

// --------------------------- favorites --------------------------------------

void WxViewModel::RebuildFavorites()
{
    m_favoriteIndices.clear();
    for (size_t i = 0; i < m_favorites.size(); ++i)
    {
        const WxFavorite &f = m_favorites[i];
        if (ContainsText(f.title, m_favoriteKeyword) || ContainsText(f.summary, m_favoriteKeyword))
            m_favoriteIndices.push_back(static_cast<int>(i));
    }
    m_selectedFavorite = m_favoriteIndices.empty() ? -1 : 0;

    for (size_t i = 0; i < m_listeners.size(); ++i)
    {
        m_listeners[i]->OnFavoriteListChanged();
        m_listeners[i]->OnFavoriteSelectionChanged();
    }
}

void WxViewModel::SetFavoriteSearch(const SStringW &keyword)
{
    if (keyword == m_favoriteKeyword)
        return;
    m_favoriteKeyword = keyword;
    RebuildFavorites();
}

int WxViewModel::GetFavoriteCount() const
{
    return static_cast<int>(m_favoriteIndices.size());
}

const WxFavorite *WxViewModel::GetFavoriteAt(int pos) const
{
    if (pos < 0 || pos >= static_cast<int>(m_favoriteIndices.size()))
        return NULL;
    return &m_favorites[m_favoriteIndices[pos]];
}

void WxViewModel::SelectFavorite(int pos)
{
    if (pos < 0 || pos >= static_cast<int>(m_favoriteIndices.size()) || pos == m_selectedFavorite)
        return;
    m_selectedFavorite = pos;
    for (size_t i = 0; i < m_listeners.size(); ++i)
        m_listeners[i]->OnFavoriteSelectionChanged();
}

const WxFavorite *WxViewModel::GetSelectedFavorite() const
{
    if (m_selectedFavorite < 0 || m_selectedFavorite >= static_cast<int>(m_favoriteIndices.size()))
        return NULL;
    return &m_favorites[m_favoriteIndices[m_selectedFavorite]];
}
